#include "AntItemAccessibility_p.h"

#include <QWidget>

#if QT_CONFIG(accessibility)

#include <QAccessible>
#include <QAccessibleWidget>
#include <QHash>
#include <QPointer>

#include <limits>

#include "widgets/AntTable.h"
#include "widgets/AntTree.h"

namespace
{
// Virtual items have no QObject of their own. Cache only their Qt accessibility
// IDs, and resolve the current row and column on each query so a sort, a tree
// expansion or a model reset cannot leave references into a discarded vector.
class ItemHost : public QAccessibleWidget
{
public:
    ItemHost(QWidget* widget, QAccessible::Role role) : QAccessibleWidget(widget, role) {}
    ~ItemHost() override
    {
        for (QAccessible::Id id : m_items)
        {
            if (QAccessible::accessibleInterface(id))
                QAccessible::deleteAccessibleInterface(id);
        }
    }

    QAccessibleInterface* child(int index) const override;
    int indexOfChild(const QAccessibleInterface* child) const override;
    QAccessibleInterface* childAt(int x, int y) const override
    {
        return isValid() && rect().contains(x, y) ? child(indexAt(widget()->mapFromGlobal(QPoint(x, y)))) : nullptr;
    }

    virtual int indexAt(const QPoint& point) const = 0;
    virtual QRect itemRect(int index) const = 0;
    virtual QString itemText(int index, QAccessible::Text type) const = 0;
    virtual QAccessible::State itemState(int index) const = 0;
    virtual void perform(int index, const QString& action) = 0;
    virtual int columns() const { return 1; }

private:
    mutable QHash<int, QAccessible::Id> m_items;
};

class Item final : public QAccessibleInterface, public QAccessibleActionInterface, public QAccessibleTableCellInterface
{
public:
    Item(ItemHost* host, int index) : m_host(host), m_index(index) {}

    QObject* object() const override { return nullptr; }
    QWindow* window() const override { return m_host->window(); }
    bool isValid() const override { return m_host->isValid() && m_index >= 0 && m_index < m_host->childCount(); }
    QAccessibleInterface* parent() const override { return m_host; }
    QAccessibleInterface* child(int) const override { return nullptr; }
    QAccessibleInterface* childAt(int, int) const override { return nullptr; }
    int childCount() const override { return 0; }
    int indexOfChild(const QAccessibleInterface*) const override { return -1; }
    QAccessible::Role role() const override
    {
        return m_host->role() == QAccessible::Tree ? QAccessible::TreeItem : QAccessible::Cell;
    }
    QString text(QAccessible::Text type) const override
    {
        return isValid() ? m_host->itemText(m_index, type) : QString();
    }
    void setText(QAccessible::Text, const QString&) override {}
    QRect rect() const override
    {
        if (!isValid())
            return {};
        const QRect owner = m_host->rect();
        return m_host->itemRect(m_index).translated(owner.topLeft()).intersected(owner);
    }
    QAccessible::State state() const override
    {
        QAccessible::State result;
        if (!isValid())
        {
            result.invalid = true;
            return result;
        }
        result = m_host->itemState(m_index);
        const auto hostState = m_host->state();
        result.invisible = hostState.invisible;
        result.offscreen = rect().isEmpty();
        result.disabled = result.disabled || hostState.disabled;
        result.focusable = !result.disabled;
        return result;
    }

    void* interface_cast(QAccessible::InterfaceType type) override
    {
        if (type == QAccessible::ActionInterface)
            return static_cast<QAccessibleActionInterface*>(this);
        if (type == QAccessible::TableCellInterface && role() == QAccessible::Cell)
            return static_cast<QAccessibleTableCellInterface*>(this);
        return nullptr;
    }
    QStringList actionNames() const override
    {
        const auto item = state();
        if (item.invalid || item.disabled)
            return {};
        QStringList actions{setFocusAction()};
        if (item.selectable)
            actions.append(pressAction());
        if (item.checkable)
            actions.append(toggleAction());
        if (item.expandable)
            actions.append(item.expanded ? decreaseAction() : increaseAction());
        return actions;
    }
    void doAction(const QString& action) override
    {
        if (actionNames().contains(action))
            m_host->perform(m_index, action);
    }
    QStringList keyBindingsForAction(const QString& action) const override
    {
        if (action == pressAction()) return {QStringLiteral("Enter")};
        if (action == toggleAction()) return {QStringLiteral("Space")};
        if (action == increaseAction()) return {QStringLiteral("Right")};
        if (action == decreaseAction()) return {QStringLiteral("Left")};
        return {};
    }

    bool isSelected() const override { return state().selected; }
    QList<QAccessibleInterface*> columnHeaderCells() const override { return {}; }
    QList<QAccessibleInterface*> rowHeaderCells() const override { return {}; }
    int columnIndex() const override { return isValid() ? m_index % m_host->columns() : -1; }
    int rowIndex() const override { return isValid() ? m_index / m_host->columns() : -1; }
    int columnExtent() const override { return 1; }
    int rowExtent() const override { return 1; }
    QAccessibleInterface* table() const override { return m_host; }

    int index() const { return m_index; }

private:
    ItemHost* const m_host;
    const int m_index;
};

QAccessibleInterface* ItemHost::child(int index) const
{
    if (!isValid() || index < 0 || index >= childCount())
        return nullptr;
    if (auto* existing = QAccessible::accessibleInterface(m_items.value(index)))
        return existing;
    auto* item = new Item(const_cast<ItemHost*>(this), index);
    m_items.insert(index, QAccessible::registerAccessibleInterface(item));
    return item;
}

int ItemHost::indexOfChild(const QAccessibleInterface* child) const
{
    const auto* item = dynamic_cast<const Item*>(child);
    return item && item->parent() == this && item->isValid() ? item->index() : -1;
}
}

class AntAccessibleTree final : public ItemHost
{
public:
    explicit AntAccessibleTree(AntTree* tree) : ItemHost(tree, QAccessible::Tree), m_tree(tree) {}

    int childCount() const override { return m_tree ? int(m_tree->flattenVisible().size()) : 0; }
    int indexAt(const QPoint& point) const override { return m_tree->rowAtPoint(point); }
    QRect itemRect(int index) const override { return m_tree->rowRect(index); }
    QAccessibleInterface* focusChild() const override
    {
        if (!m_tree || !m_tree->hasFocus() || m_tree->currentNodeKey().isEmpty())
            return nullptr;
        const auto flat = m_tree->flattenVisible();
        for (int i = 0; i < flat.size(); ++i)
            if (flat.at(i).node->key == m_tree->currentNodeKey())
                return child(i);
        return nullptr;
    }

    QString itemText(int index, QAccessible::Text type) const override
    {
        const auto row = m_tree->flattenVisible().at(index);
        if (type == QAccessible::Name)
            return row.node->title.isEmpty() ? row.node->key : row.node->title;
        if (type == QAccessible::Description)
            return AntTree::tr("Level %1").arg(row.depth + 1);
        return {};
    }
    QAccessible::State itemState(int index) const override
    {
        QAccessible::State result;
        const auto* node = m_tree->flattenVisible().at(index).node;
        result.disabled = node->disabled;
        result.selectable = m_tree->isSelectable() && node->selectable;
        result.selected = m_tree->selectedKeys().contains(node->key);
        result.focused = m_tree->hasFocus() && m_tree->currentNodeKey() == node->key;
        result.checkable = m_tree->isCheckable() && node->checkable;
        result.checked = result.checkable && node->checked;
        result.checkStateMixed = result.checkable && node->halfChecked;
        result.expandable = !node->isLeaf && !node->children.isEmpty();
        result.expanded = result.expandable && node->expanded;
        result.collapsed = result.expandable && !node->expanded;
        return result;
    }

    void perform(int index, const QString& action) override
    {
        QPointer<AntTree> tree = m_tree;
        const QString key = tree->flattenVisible().at(index).node->key;
        tree->setFocus(Qt::OtherFocusReason);
        if (!tree)
            return;
        tree->setCurrentNodeKey(key);
        if (!tree || !tree->containsNode(key))
            return;
        if (action == pressAction())
        {
            QStringList keys = tree->isMultiple() ? tree->selectedKeys() : QStringList();
            if (!keys.removeAll(key))
                keys.append(key);
            tree->setSelectedKeys(keys);
        }
        else if (action == toggleAction())
            tree->setNodeChecked(key, !tree->findNode(key)->checked);
        else if (action == increaseAction() || action == decreaseAction())
            tree->setNodeExpanded(key, action == increaseAction());
    }

private:
    QPointer<AntTree> m_tree;
};

class AntAccessibleTable final : public ItemHost, public QAccessibleTableInterface
{
public:
    explicit AntAccessibleTable(AntTable* table) : ItemHost(table, QAccessible::Table), m_table(table) {}

    void* interface_cast(QAccessible::InterfaceType type) override
    {
        if (type == QAccessible::TableInterface)
            return static_cast<QAccessibleTableInterface*>(this);
        return ItemHost::interface_cast(type);
    }
    int columns() const override { return columnCount(); }
    int columnCount() const override { return m_table ? m_table->visibleColumnCount() : 0; }
    int rowCount() const override { return m_table ? m_table->rowCount() : 0; }
    int childCount() const override { return countCells(rowCount()); }

    int indexAt(const QPoint& point) const override
    {
        const int row = m_table->rowAtPos(point);
        if (row < 0)
            return -1;
        const auto layout = m_table->columnLayout();
        for (int c = 0; c < layout.size(); ++c)
            if (m_table->cellRect(row, layout.at(c).index).contains(point))
                return itemIndex(row, c);
        return -1;
    }
    QRect itemRect(int index) const override
    {
        const int count = columnCount();
        return m_table->cellRect(index / count, sourceColumn(index % count));
    }
    QAccessibleInterface* focusChild() const override
    {
        if (!m_table || !m_table->hasFocus())
            return nullptr;
        const auto layout = m_table->columnLayout();
        for (int c = 0; c < layout.size(); ++c)
            if (layout.at(c).index == m_table->currentColumnIndex())
                return cellAt(m_table->currentRowIndex(), c);
        return nullptr;
    }

    QString itemText(int index, QAccessible::Text type) const override
    {
        const int row = index / columnCount();
        const int column = index % columnCount();
        if (type == QAccessible::Name || type == QAccessible::Value)
            return m_table->cellData(row, m_table->columnAt(sourceColumn(column)).dataIndex).toString();
        if (type == QAccessible::Description)
            return columnDescription(column);
        if (type == QAccessible::Help)
            return rowDescription(row);
        return {};
    }
    QAccessible::State itemState(int index) const override
    {
        const int row = index / columnCount();
        const auto data = m_table->rowAt(row);
        QAccessible::State result;
        result.disabled = data.disabled || m_table->isLoading();
        result.focused = m_table->hasFocus() && row == m_table->currentRowIndex()
            && sourceColumn(index % columnCount()) == m_table->currentColumnIndex();
        result.selectable = true;
        result.selected = data.selected;
        result.checkable = m_table->rowSelection() != Ant::TableSelectionMode::None;
        result.checked = result.checkable && result.selected;
        result.expandable = !data.expandedText.isEmpty();
        result.expanded = result.expandable && data.expanded;
        result.collapsed = result.expandable && !result.expanded;
        result.readOnly = true;
        return result;
    }
    void perform(int index, const QString& action) override
    {
        const int row = index / columnCount();
        const int column = sourceColumn(index % columnCount());
        QPointer<AntTable> table = m_table;
        const quint64 revision = table->m_orderRevision;
        table->setFocus(Qt::OtherFocusReason);
        if (!table || revision != table->m_orderRevision)
            return;
        table->setCurrentCell(row, column);
        if (!table || revision != table->m_orderRevision)
            return;
        if (action == pressAction())
            table->selectRow(row);
        else if (action == toggleAction())
            table->toggleRowSelection(row);
        else if (action == increaseAction() || action == decreaseAction())
            table->setRowExpanded(row, action == increaseAction());
    }

    QAccessibleInterface* caption() const override { return nullptr; }
    QAccessibleInterface* summary() const override { return nullptr; }
    QAccessibleInterface* cellAt(int row, int column) const override { return child(itemIndex(row, column)); }
    int selectedCellCount() const override { return countCells(selectedRowCount()); }
    QList<QAccessibleInterface*> selectedCells() const override
    {
        QList<QAccessibleInterface*> cells;
        for (int row : selectedRows())
            for (int c = 0; c < columnCount(); ++c)
                cells.append(cellAt(row, c));
        return cells;
    }
    QString columnDescription(int column) const override
    {
        return column >= 0 && column < columnCount() ? m_table->columnAt(sourceColumn(column)).title : QString();
    }
    QString rowDescription(int row) const override
    {
        return row >= 0 && row < rowCount() ? m_table->rowAt(row).tooltip : QString();
    }
    int selectedColumnCount() const override { return 0; }
    int selectedRowCount() const override { return int(selectedRows().size()); }
    QList<int> selectedColumns() const override { return {}; }
    QList<int> selectedRows() const override
    {
        QList<int> rows;
        for (int row = 0; row < rowCount(); ++row)
            if (isRowSelected(row))
                rows.append(row);
        return rows;
    }
    bool isColumnSelected(int) const override { return false; }
    bool isRowSelected(int row) const override
    {
        return row >= 0 && row < rowCount() && m_table->rowAt(row).selected;
    }
    bool selectRow(int row) override
    {
        if (!enabledRow(row))
            return false;
        m_table->selectRow(row);
        return true;
    }
    bool selectColumn(int) override { return false; }
    bool unselectRow(int row) override
    {
        if (!enabledRow(row))
            return false;
        if (isRowSelected(row))
        {
            if (m_table->rowSelection() == Ant::TableSelectionMode::Checkbox)
                m_table->toggleRowSelection(row);
            else
                m_table->setSelectedRowKeys({});
        }
        return true;
    }
    bool unselectColumn(int) override { return false; }
    void modelChange(QAccessibleTableModelChangeEvent*) override {}

private:
    int sourceColumn(int column) const { return m_table->columnLayout().at(column).index; }
    bool enabledRow(int row) const
    {
        return row >= 0 && row < rowCount() && m_table->isEnabled() && !m_table->isLoading()
            && !m_table->rowAt(row).disabled;
    }
    int countCells(int rows) const
    {
        return int(qMin(qint64(rows) * columnCount(), qint64(std::numeric_limits<int>::max())));
    }
    int itemIndex(int row, int column) const
    {
        const int count = columnCount();
        const qint64 index = qint64(row) * count + column;
        return row >= 0 && row < rowCount() && column >= 0 && column < count && index < childCount()
            ? int(index) : -1;
    }
    QPointer<AntTable> m_table;
};

namespace
{
QAccessibleInterface* itemFactory(const QString& className, QObject* object)
{
    if (className == QStringLiteral("AntTree"))
        return new AntAccessibleTree(static_cast<AntTree*>(object));
    if (className == QStringLiteral("AntTable"))
        return new AntAccessibleTable(static_cast<AntTable*>(object));
    return nullptr;
}
}

namespace AntItemAccessibility
{
void install()
{
    static const bool installed = [] {
        QAccessible::installFactory(itemFactory);
        return true;
    }();
    Q_UNUSED(installed)
}

void reset(QWidget* widget)
{
    if (!QAccessible::isActive())
        return;
    if (qobject_cast<AntTable*>(widget))
    {
        QAccessibleTableModelChangeEvent changed(widget, QAccessibleTableModelChangeEvent::ModelReset);
        QAccessible::updateAccessibility(&changed);
    }
    else
    {
        QAccessibleEvent changed(widget, QAccessible::ObjectReorder);
        QAccessible::updateAccessibility(&changed);
    }
}

void focusChanged(QWidget* widget)
{
    if (!QAccessible::isActive() || !widget->hasFocus())
        return;
    QAccessibleInterface* root = QAccessible::queryAccessibleInterface(widget);
    if (root)
    {
        QAccessibleInterface* child = root->focusChild();
        QAccessibleEvent changed(child ? child : root, QAccessible::Focus);
        QAccessible::updateAccessibility(&changed);
    }
}

void selectionChanged(QWidget* widget)
{
    if (!QAccessible::isActive())
        return;
    QAccessibleEvent changed(widget, QAccessible::SelectionWithin);
    QAccessible::updateAccessibility(&changed);
}
}

#else
namespace AntItemAccessibility
{
void install() {}
void reset(QWidget*) {}
void focusChanged(QWidget*) {}
void selectionChanged(QWidget*) {}
}
#endif
