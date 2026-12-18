#include "AntTree.h"

#include <algorithm>
#include <utility>

#include <QMouseEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QSet>
#include <QSizePolicy>
#include <QWheelEvent>

#include "../styles/AntTreeStyle.h"
#include "core/AntTheme.h"
#include "core/AntItemAccessibility_p.h"

namespace
{
constexpr int RowHeight = 28;
constexpr int IndentWidth = 24;
constexpr int ArrowZoneWidth = 24;
constexpr int CheckboxZoneWidth = 24;
constexpr int ScrollStep = 40;
} // namespace

AntTree::AntTree(QWidget* parent)
    : QWidget(parent)
{
    AntItemAccessibility::install();
    installAntStyle<AntTreeStyle>(this);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumWidth(120);
    connect(this, &AntTree::nodeSelected, this, [this]() { AntItemAccessibility::selectionChanged(this); });
    connect(this, &AntTree::nodeChecked, this, [this]() { AntItemAccessibility::selectionChanged(this); });
}

bool AntTree::isSelectable() const { return m_selectable; }

void AntTree::setSelectable(bool selectable)
{
    if (m_selectable == selectable)
    {
        return;
    }
    m_selectable = selectable;
    update();
    Q_EMIT selectableChanged(m_selectable);
}

bool AntTree::isCheckable() const { return m_checkable; }

void AntTree::setCheckable(bool checkable)
{
    if (m_checkable == checkable)
    {
        return;
    }
    m_checkable = checkable;
    update();
    Q_EMIT checkableChanged(m_checkable);
}

bool AntTree::checkStrictly() const { return m_checkStrictly; }

void AntTree::setCheckStrictly(bool strict)
{
    if (m_checkStrictly == strict)
        return;

    const QStringList previous = checkedKeys();
    m_checkStrictly = strict;
    // Reinterpret the same checked keys under the new conduction policy.
    applyCheckedKeys(previous);
    const QStringList current = checkedKeys();
    Q_EMIT checkStrictlyChanged(strict);
    if (current != previous)
        Q_EMIT nodeChecked(current);
}

bool AntTree::isShowLine() const { return m_showLine; }

void AntTree::setShowLine(bool showLine)
{
    if (m_showLine == showLine)
    {
        return;
    }
    m_showLine = showLine;
    update();
    Q_EMIT showLineChanged(m_showLine);
}

bool AntTree::isShowIcon() const { return m_showIcon; }

void AntTree::setShowIcon(bool showIcon)
{
    if (m_showIcon == showIcon)
    {
        return;
    }
    m_showIcon = showIcon;
    update();
    Q_EMIT showIconChanged(m_showIcon);
}

bool AntTree::isBlockNode() const { return m_blockNode; }

void AntTree::setBlockNode(bool block)
{
    if (m_blockNode == block)
        return;
    m_blockNode = block;
    update();
    Q_EMIT blockNodeChanged(block);
}

bool AntTree::isMultiple() const { return m_multiple; }

void AntTree::setMultiple(bool multiple)
{
    if (m_multiple == multiple)
    {
        return;
    }
    m_multiple = multiple;
    if (!m_multiple && m_selectedKeys.size() > 1)
    {
        m_selectedKeys = QStringList{m_selectedKeys.first()};
    }
    update();
    Q_EMIT multipleChanged(m_multiple);
}

void AntTree::setTreeData(const QVector<AntTreeNode>& data)
{
    m_currentKey.clear();
    m_data = data;
    m_scrollY = 0;
    m_hoveredRow = -1;
    m_selectedKeys.clear();
    invalidateFlatCache();
    // Build once for the first paint. Mutable lookups invalidate the cache before detaching.
    flattenVisible();
    updateGeometry();
    update();
}

QVector<AntTreeNode> AntTree::treeData() const
{
    return m_data;
}

void AntTree::addNode(const QString& parentKey, const AntTreeNode& node)
{
    if (parentKey.isEmpty())
    {
        m_data.append(node);
    }
    else
    {
        AntTreeNode* parent = findNode(parentKey);
        if (!parent)
            return;
        parent->children.append(node);
    }
    if (!m_checkStrictly && !parentKey.isEmpty())
        refreshCheckStateUp(m_data);
    invalidateFlatCache();
    clampScrollY();
    updateGeometry();
    update();
}

void AntTree::removeNode(const QString& key)
{
    if (!removeNodeRecursive(m_data, key))
    {
        m_flatCacheDirty = true;
        m_cachedFlatNodes.clear();
        return;
    }
    if (!containsNode(m_currentKey))
        m_currentKey.clear();
    for (int i = m_selectedKeys.size() - 1; i >= 0; --i)
        if (!containsNode(m_selectedKeys.at(i)))
            m_selectedKeys.removeAt(i);
    if (!m_checkStrictly)
        refreshCheckStateUp(m_data);
    updateGeometry();
    invalidateFlatCache();
    clampScrollY();
    update();
}

AntTreeNode* AntTree::findNode(const QString& key)
{
    // A writable traversal may detach any shared QVector in the path.
    // A writable lookup is not a model reset. Avoid notifying assistive
    // technology while a shared node vector is about to detach.
    m_flatCacheDirty = true;
    m_cachedFlatNodes.clear();
    return findNodeRecursive(m_data, key);
}

bool AntTree::containsNode(const QString& key) const
{
    return findNodeRecursive(m_data, key) != nullptr;
}

int AntTree::topLevelNodeCount() const
{
    return m_data.size();
}

int AntTree::nodeCount() const
{
    return countNodesRecursive(m_data);
}

void AntTree::clear()
{
    if (m_data.isEmpty() && m_selectedKeys.isEmpty() && m_scrollY == 0 && m_hoveredRow == -1)
    {
        return;
    }

    m_currentKey.clear();
    m_data.clear();
    m_selectedKeys.clear();
    m_scrollY = 0;
    m_hoveredRow = -1;
    invalidateFlatCache();
    updateGeometry();
    update();
}

QStringList AntTree::expandedKeys() const
{
    QStringList keys;
    collectExpandedKeys(m_data, keys);
    return keys;
}

QStringList AntTree::selectedKeys() const
{
    return m_selectedKeys;
}

QStringList AntTree::checkedKeys() const
{
    QStringList keys;
    collectCheckedKeys(m_data, keys, false);
    return keys;
}

QStringList AntTree::halfCheckedKeys() const
{
    QStringList keys;
    collectCheckedKeys(m_data, keys, true);
    return keys;
}

void AntTree::setExpandedKeys(const QStringList& keys)
{
    const QSet<QString> expanded(keys.cbegin(), keys.cend());
    const auto apply = [&](auto& self, QVector<AntTreeNode>& nodes) -> void {
        for (auto& node : nodes)
        {
            node.expanded = !node.isLeaf && expanded.contains(node.key);
            self(self, node.children);
        }
    };
    apply(apply, m_data);
    invalidateFlatCache();
    clampScrollY();
    updateGeometry();
    update();
}

void AntTree::setSelectedKeys(const QStringList& keys)
{
    m_selectedKeys = m_multiple ? keys : (keys.isEmpty() ? QStringList{} : QStringList{keys.first()});
    update();
    if (!m_selectedKeys.isEmpty())
    {
        Q_EMIT nodeSelected(m_selectedKeys.first());
    }
    else
        AntItemAccessibility::selectionChanged(this);
}

void AntTree::setCheckedKeys(const QStringList& keys)
{
    applyCheckedKeys(keys);
    Q_EMIT nodeChecked(checkedKeys());
}

void AntTree::applyCheckedKeys(const QStringList& keys)
{
    const QSet<QString> checked(keys.cbegin(), keys.cend());
    const auto apply = [&](auto& self, QVector<AntTreeNode>& nodes, bool inherited) -> void {
        for (auto& node : nodes)
        {
            // Disabled nodes can be provided explicitly but never carry a check across the boundary.
            const bool linked = !m_checkStrictly && node.checkable && !node.disabled;
            node.checked = checked.contains(node.key) || (linked && inherited);
            node.halfChecked = false;
            self(self, node.children, linked && node.checked);
            if (linked)
                updateCheckState(node);
        }
    };
    apply(apply, m_data, false);
    invalidateFlatCache();
    update();
}

void AntTree::setNodeExpanded(const QString& key, bool expanded)
{
    AntTreeNode* node = findNode(key);
    if (!node || node->isLeaf || node->children.isEmpty() || node->expanded == expanded)
    {
        return;
    }

    if (!expanded && !m_currentKey.isEmpty() && findNodeRecursive(std::as_const(node->children), m_currentKey))
        m_currentKey = key;
    node->expanded = expanded;
    invalidateFlatCache();
    clampScrollY();
    updateGeometry();
    update();
    Q_EMIT nodeExpanded(node->key, node->expanded);
}

void AntTree::setNodeChecked(const QString& key, bool checked)
{
    AntTreeNode* node = findNode(key);
    if (!node || node->disabled || !node->checkable || (node->checked == checked && !node->halfChecked))
    {
        return;
    }

    node->checked = checked;
    node->halfChecked = false;
    if (!m_checkStrictly)
    {
        refreshCheckStateDown(*node, checked);
        refreshCheckStateUp(m_data);
    }
    invalidateFlatCache();
    update();
    Q_EMIT nodeChecked(checkedKeys());
}

QSize AntTree::sizeHint() const
{
    return QSize(240, std::max(RowHeight * 5, totalVisibleHeight()));
}

QSize AntTree::minimumSizeHint() const
{
    return QSize(120, RowHeight);
}

void AntTree::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntTree::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    const int row = rowAtPoint(event->pos());
    const QVector<FlatNode> flat = flattenVisible();
    if (row < 0 || row >= flat.size())
    {
        QWidget::mousePressEvent(event);
        return;
    }

    const FlatNode& fn = flat.at(row);
    const AntTreeNode* node = fn.node;
    if (!node || node->disabled)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    m_currentKey = node->key;
    update();
    AntItemAccessibility::focusChanged(this);
    const int indent = fn.depth * IndentWidth;
    const int x = event->pos().x();

    // Arrow zone: leftmost ArrowZoneWidth pixels after indent
    if (x >= indent && x < indent + ArrowZoneWidth && !node->isLeaf && !node->children.isEmpty())
    {
        setNodeExpanded(node->key, !node->expanded);
        event->accept();
        return;
    }

    // Checkbox zone: after indent + arrow zone
    if (m_checkable && node->checkable)
    {
        const int checkboxLeft = indent + ArrowZoneWidth;
        if (x >= checkboxLeft && x < checkboxLeft + CheckboxZoneWidth)
        {
            setNodeChecked(node->key, !node->checked);
            event->accept();
            return;
        }
    }

    // Selection zone: the rest of the row
    if (m_selectable && node->selectable)
    {
        if (m_multiple)
        {
            if (m_selectedKeys.contains(node->key))
            {
                m_selectedKeys.removeAll(node->key);
            }
            else
            {
                m_selectedKeys.append(node->key);
            }
        }
        else
        {
            m_selectedKeys = QStringList{node->key};
        }
        update();
        Q_EMIT nodeSelected(node->key);
        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

void AntTree::mouseMoveEvent(QMouseEvent* event)
{
    const int row = rowAtPoint(event->pos());
    if (m_hoveredRow != row)
    {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = row;
        updateRows(previousRow, m_hoveredRow);
    }
    QWidget::mouseMoveEvent(event);
}

void AntTree::leaveEvent(QEvent* event)
{
    if (m_hoveredRow != -1)
    {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = -1;
        updateRows(previousRow, m_hoveredRow);
    }
    QWidget::leaveEvent(event);
}

void AntTree::wheelEvent(QWheelEvent* event)
{
    const int delta = event->angleDelta().y();
    if (delta != 0)
    {
        m_scrollY -= (delta > 0) ? ScrollStep : -ScrollStep;
        clampScrollY();
        update();
        event->accept();
        return;
    }
    QWidget::wheelEvent(event);
}

QVector<FlatNode> AntTree::flattenVisible() const
{
    const bool hit = !m_flatCacheDirty;
    if (!hit)
    {
        m_cachedFlatNodes.clear();
        flattenRecursive(m_data, 0, m_cachedFlatNodes);
        m_flatCacheDirty = false;
        ++m_flatCacheBuildCount;
    }
    auto* mutableTree = const_cast<AntTree*>(this);
    mutableTree->setProperty("antTreeFlatCacheHit", hit);
    mutableTree->setProperty("antTreeFlatNodeCount", m_cachedFlatNodes.size());
    mutableTree->setProperty("antTreeFlatCacheBuildCount", m_flatCacheBuildCount);
    return m_cachedFlatNodes;
}

int AntTree::rowAtPoint(const QPoint& pos) const
{
    if (pos.y() < 0 || pos.y() >= height())
    {
        return -1;
    }
    const int row = (pos.y() + m_scrollY) / RowHeight;
    const QVector<FlatNode> flat = flattenVisible();
    if (row < 0 || row >= flat.size())
    {
        return -1;
    }
    return row;
}

QRect AntTree::rowRect(int row) const
{
    if (row < 0)
    {
        return QRect();
    }
    return QRect(0, row * RowHeight - m_scrollY, width(), RowHeight);
}

void AntTree::updateRows(int previousRow, int currentRow)
{
    int dirtyCount = 0;
    if (previousRow >= 0)
    {
        update(rowRect(previousRow));
        ++dirtyCount;
    }
    if (currentRow >= 0 && currentRow != previousRow)
    {
        update(rowRect(currentRow));
        ++dirtyCount;
    }
    setProperty("antTreeLastUpdateMode", dirtyCount > 0 ? QStringLiteral("row") : QStringLiteral("none"));
    setProperty("antTreeLastRowUpdateCount", dirtyCount);
}

void AntTree::invalidateFlatCache()
{
    m_flatCacheDirty = true;
    m_cachedFlatNodes.clear();
    AntItemAccessibility::reset(this);
}

void AntTree::flattenRecursive(const QVector<AntTreeNode>& nodes, int depth, QVector<FlatNode>& result) const
{
    for (int i = 0; i < nodes.size(); ++i)
    {
        const AntTreeNode& node = nodes.at(i);
        FlatNode fn;
        fn.node = const_cast<AntTreeNode*>(&node);
        fn.depth = depth;
        fn.isLastChild = (i == nodes.size() - 1);
        result.append(fn);

        if (!node.isLeaf && node.expanded && !node.children.isEmpty())
        {
            flattenRecursive(node.children, depth + 1, result);
        }
    }
}

void AntTree::updateCheckState(AntTreeNode& node)
{
    int eligible = 0;
    int checked = 0;
    bool partial = false;
    for (const auto& child : std::as_const(node.children))
    {
        if (child.disabled || !child.checkable)
            continue;
        ++eligible;
        if (child.checked)
            ++checked;
        partial |= child.halfChecked;
    }
    if (eligible > 0)
    {
        node.checked = checked == eligible;
        node.halfChecked = !node.checked && (checked > 0 || partial);
    }
    else
        node.halfChecked = false;
}

void AntTree::collectCheckedKeys(const QVector<AntTreeNode>& nodes, QStringList& keys, bool half) const
{
    for (const auto& node : nodes)
    {
        if (half ? node.halfChecked : (node.checked && !node.halfChecked))
        {
            keys.append(node.key);
        }
        collectCheckedKeys(node.children, keys, half);
    }
}

void AntTree::collectExpandedKeys(const QVector<AntTreeNode>& nodes, QStringList& keys) const
{
    for (const auto& node : nodes)
    {
        if (node.expanded)
        {
            keys.append(node.key);
        }
        collectExpandedKeys(node.children, keys);
    }
}

AntTreeNode* AntTree::findNodeRecursive(QVector<AntTreeNode>& nodes, const QString& key)
{
    for (auto& node : nodes)
    {
        if (node.key == key)
        {
            return &node;
        }
        AntTreeNode* found = findNodeRecursive(node.children, key);
        if (found)
        {
            return found;
        }
    }
    return nullptr;
}

const AntTreeNode* AntTree::findNodeRecursive(const QVector<AntTreeNode>& nodes, const QString& key) const
{
    for (const auto& node : nodes)
    {
        if (node.key == key)
        {
            return &node;
        }
        const AntTreeNode* found = findNodeRecursive(node.children, key);
        if (found)
        {
            return found;
        }
    }
    return nullptr;
}

int AntTree::countNodesRecursive(const QVector<AntTreeNode>& nodes) const
{
    int count = nodes.size();
    for (const auto& node : nodes)
    {
        count += countNodesRecursive(node.children);
    }
    return count;
}

bool AntTree::removeNodeRecursive(QVector<AntTreeNode>& nodes, const QString& key)
{
    for (int i = 0; i < nodes.size(); ++i)
    {
        if (nodes.at(i).key == key)
        {
            nodes.removeAt(i);
            return true;
        }
        if (removeNodeRecursive(nodes[i].children, key))
        {
            return true;
        }
    }
    return false;
}

void AntTree::refreshCheckStateDown(AntTreeNode& node, bool checked)
{
    for (auto& child : node.children)
    {
        if (child.checkable && !child.disabled)
        {
            child.checked = checked;
            child.halfChecked = false;
            refreshCheckStateDown(child, checked);
        }
    }
}

void AntTree::refreshCheckStateUp(QVector<AntTreeNode>& nodes)
{
    for (auto& node : nodes)
    {
        if (!node.children.isEmpty())
            refreshCheckStateUp(node.children);
        if (node.checkable && !node.disabled)
            updateCheckState(node);
    }
}

int AntTree::totalVisibleHeight() const
{
    return flattenVisible().size() * RowHeight;
}

void AntTree::clampScrollY()
{
    const int maxScroll = std::max(0, totalVisibleHeight() - height());
    m_scrollY = std::clamp(m_scrollY, 0, maxScroll);
}

QString AntTree::currentNodeKey() const { return m_currentKey; }

void AntTree::setCurrentNodeKey(const QString& key)
{
    const auto flat = flattenVisible();
    for (int row = 0; row < flat.size(); ++row)
    {
        const auto* node = flat.at(row).node;
        if (node->key != key || node->disabled)
            continue;
        m_currentKey = key;
        AntItemAccessibility::focusChanged(this);
        const int y = row * RowHeight;
        m_scrollY = qBound(qMax(0, y + qMin(RowHeight, height()) - height()), m_scrollY, y);
        update();
        return;
    }
}

void AntTree::keyPressEvent(QKeyEvent* event)
{
    const auto flat = flattenVisible();
    int row = -1;
    for (int i = 0; i < flat.size(); ++i)
        if (flat.at(i).node->key == m_currentKey && !flat.at(i).node->disabled)
        {
            row = i;
            break;
        }
    const auto* node = row >= 0 ? flat.at(row).node : nullptr;
    int step = 1;
    switch (event->key())
    {
    case Qt::Key_Home: row = 0; break;
    case Qt::Key_End: row = flat.size() - 1; step = -1; break;
    case Qt::Key_Down: ++row; break;
    case Qt::Key_Up: row = node ? row - 1 : int(flat.size()) - 1; step = -1; break;
    case Qt::Key_Left:
        if (!node)
            return;
        if (node->expanded && !node->children.isEmpty())
            return setNodeExpanded(node->key, false);
        {
            int depth = flat.at(row).depth;
            while (--row >= 0)
            {
                if (flat.at(row).depth >= depth)
                    continue;
                depth = flat.at(row).depth;
                if (!flat.at(row).node->disabled)
                    break;
            }
        }
        break;
    case Qt::Key_Right:
        if (!node || node->isLeaf || node->children.isEmpty())
            return;
        if (!node->expanded)
            return setNodeExpanded(node->key, true);
        {
            const int depth = flat.at(row).depth;
            while (++row < flat.size())
            {
                if (flat.at(row).depth <= depth)
                    return;
                if (!flat.at(row).node->disabled)
                    break;
            }
        }
        break;
    case Qt::Key_Space:
        if (node && m_checkable && node->checkable)
            return setNodeChecked(node->key, !node->checked);
        [[fallthrough]];
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (node && node->selectable && m_selectable)
        {
            QStringList next = m_multiple ? m_selectedKeys : QStringList{};
            if (!next.removeAll(node->key))
                next.append(node->key);
            m_selectedKeys = next;
            update();
            Q_EMIT nodeSelected(node->key);
        }
        return;
    default: return QWidget::keyPressEvent(event);
    }
    while (row >= 0 && row < flat.size() && flat.at(row).node->disabled)
        row += step;
    if (row >= 0 && row < flat.size())
        setCurrentNodeKey(flat.at(row).node->key);
}
