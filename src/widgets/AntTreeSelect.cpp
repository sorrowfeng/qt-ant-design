#include "AntTreeSelect.h"
#include "styles/AntPickerStyle_p.h"

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QInputMethodEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QLineEdit>

#include <algorithm>

#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "core/AntLocale.h"
#include "styles/AntPopupShadow_p.h"
#include "AntEmpty.h"
#include "AntScrollArea.h"
#include <QSignalBlocker>
#include "core/AntThemeRefresh_p.h"
#include "../styles/AntTreeSelectStyle.h"

namespace
{
constexpr int kPopupShadowMargin = 32;
constexpr int kPopupInnerPadding = 4;
constexpr int kTreeRowHeight = 28;

int visibleTreeRows(const QVector<AntTreeNode>& nodes)
{
    int rows = 0;
    for (const auto& node : nodes)
    {
        ++rows;
        if (node.expanded)
        {
            rows += visibleTreeRows(node.children);
        }
    }
    return rows;
}

QVector<AntTreeNode> filteredTree(const QVector<AntTreeNode>& source, const QString& query)
{
    QVector<AntTreeNode> result;
    for (const auto& node : source)
    {
        auto children = filteredTree(node.children, query);
        if (children.isEmpty() && !node.title.contains(query, Qt::CaseInsensitive))
            continue;
        AntTreeNode copy = node;
        copy.children = std::move(children);
        copy.expanded = !copy.children.isEmpty();
        copy.highlighted = node.title.contains(query, Qt::CaseInsensitive);
        result.append(std::move(copy));
    }
    return result;
}
} // namespace

class AntTreeSelect::TreeSelectPopup : public QFrame
{
public:
    TreeSelectPopup(AntTreeSelect* owner)
        : QFrame(owner, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
        , m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_ShowWithoutActivating);

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(kPopupShadowMargin + kPopupInnerPadding,
                                   kPopupShadowMargin + kPopupInnerPadding,
                                   kPopupShadowMargin + kPopupInnerPadding,
                                   kPopupShadowMargin + kPopupInnerPadding);
        layout->setSpacing(kPopupInnerPadding);
        m_scroll = new AntScrollArea(this);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setWidgetResizable(true);
        m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scroll->setFocusPolicy(Qt::NoFocus);
        m_treeWidget = new AntTree(m_scroll);
        m_treeWidget->setFocusPolicy(Qt::NoFocus);
        m_treeWidget->setShowLine(false);
        m_treeWidget->setShowIcon(false);
        m_treeWidget->setBlockNode(true);
        m_scroll->setWidget(m_treeWidget);
        layout->addWidget(m_scroll);

        m_empty = new AntEmpty(this);
        m_empty->setSimple(true);
        m_empty->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        m_empty->setObjectName(QStringLiteral("antTreeSelectEmpty"));
        layout->addWidget(m_empty);
        connect(antLocale, &AntLocale::languageChanged, this, [this]() { refreshLabels(); });
        refreshLabels();

        connect(m_treeWidget, &AntTree::nodeSelected, this, [this](const QString& key) {
            chooseKey(key);
        });
        connect(m_treeWidget, &AntTree::nodeChecked, this, [this](QStringList keys) {
            if (!m_owner->m_multiple && !m_owner->m_treeCheckable)
                return;
            // A filtered projection cannot report selections outside its tree.
            if (!m_query.isEmpty())
            {
                for (const QString& key : m_owner->m_value)
                    if (!m_treeWidget->containsNode(key))
                        keys.append(key);
            }
            m_owner->setValue(keys);
        });
        connect(m_treeWidget, &AntTree::nodeExpanded, this, [this]() {
            refreshSizeFromTree();
        });
        refreshFromOwner();
    }

    ~TreeSelectPopup() override
    {
        if (qApp)
            qApp->removeEventFilter(this);
    }

    void watchOutsideClicks(bool enable)
    {
        if (!qApp)
            return;
        if (enable)
            qApp->installEventFilter(this);
        else
            qApp->removeEventFilter(this);
    }

    void syncSelection()
    {
        const QSignalBlocker blocker(m_treeWidget);
        m_treeWidget->setMultiple(m_owner->m_multiple);
        m_treeWidget->setCheckable(m_owner->m_treeCheckable);
        m_treeWidget->setSelectedKeys(m_owner->m_value);
        if (m_owner->m_treeCheckable)
            m_treeWidget->setCheckedKeys(m_owner->m_value);
    }

    void refreshFromOwner()
    {
        const QString query = m_owner->m_showSearch && m_owner->m_searchEdit
            ? m_owner->m_searchEdit->text().trimmed() : QString();
        const bool changed = m_appliedTreeDataRevision != m_owner->treeDataRevision();
        if (changed || query != m_query)
        {
            // Keep a copy-on-write snapshot of the user's expansion state. The
            // filtered view may expand every ancestor without mutating it.
            if (changed)
                m_source = m_owner->m_treeData;
            else if (m_query.isEmpty())
                m_source = m_treeWidget->treeData();
            m_query = query;
            const QSignalBlocker blocker(m_treeWidget);
            m_treeWidget->setTreeData(query.isEmpty() ? m_source : filteredTree(m_source, query));
            m_treeWidget->setCheckStrictly(!query.isEmpty());
            m_appliedTreeDataRevision = m_owner->treeDataRevision();
            ++m_treeRebuildCount;
            m_activeKey.clear();
        }
        syncSelection();
        const int ownerRows = m_owner->visibleTreeRowCount();
        const int rows = changed && query.isEmpty() && !m_source.isEmpty()
            ? ownerRows : visibleTreeRows(m_treeWidget->treeData());
        applyPopupMetrics(rows);
        if (!query.isEmpty() && m_activeKey.isEmpty() && rows > 0)
            handleKey(Qt::Key_Down);
        syncOwnerPerfCounters();
    }

    bool handleKey(int key)
    {
        if (key == Qt::Key_Escape)
        {
            m_owner->setOpen(false);
            return true;
        }
        const bool confirm = key == Qt::Key_Enter || key == Qt::Key_Return;
        if (!confirm && key != Qt::Key_Up && key != Qt::Key_Down)
            return false;
        QVector<QPair<QString, int>> targets;
        int row = 0;
        const auto collect = [&](auto& self, const QVector<AntTreeNode>& nodes) -> void {
            for (const auto& node : nodes)
            {
                if (!node.disabled && node.selectable && node.title.contains(m_query, Qt::CaseInsensitive))
                    targets.append(qMakePair(node.key, row));
                ++row;
                if (node.expanded)
                    self(self, node.children);
            }
        };
        collect(collect, m_treeWidget->treeData());
        if (targets.isEmpty())
            return true;
        int index = -1;
        for (int i = 0; i < targets.size(); ++i)
            if (targets.at(i).first == m_activeKey)
                index = i;
        if (confirm)
        {
            chooseKey(targets.at(qMax(0, index)).first);
            return true;
        }
        const int count = static_cast<int>(targets.size());
        index = key == Qt::Key_Down ? (index + 1) % count : (index <= 0 ? count - 1 : index - 1);
        m_activeKey = targets.at(index).first;
        const QSignalBlocker blocker(m_treeWidget);
        m_treeWidget->setCurrentNodeKey(m_activeKey);
        m_scroll->ensureVisible(0, targets.at(index).second * kTreeRowHeight + kTreeRowHeight / 2, 0, kTreeRowHeight / 2);
        return true;
    }

    void refreshSizeFromTree()
    {
        const int rows = std::max(1, visibleTreeRows(m_treeWidget ? m_treeWidget->treeData() : QVector<AntTreeNode>{}));
        applyPopupMetrics(rows);
        if (m_owner)
        {
            m_owner->setProperty("antTreeSelectLastPopupUpdateMode", QStringLiteral("expand"));
            m_owner->setProperty("antTreeSelectVisibleRowCount", rows);
        }
        syncOwnerPerfCounters();
    }

    void invalidateOwnerData()
    {
        m_appliedTreeDataRevision = -1;
    }

private:
    void chooseKey(const QString& key)
    {
        if (m_owner->m_treeCheckable)
        {
            if (const auto* node = m_treeWidget->findNode(key))
                if (node->checkable && !node->disabled)
                    m_treeWidget->setNodeChecked(key, !node->checked);
            return;
        }
        if (m_owner->m_multiple)
        {
            auto keys = m_owner->m_value;
            if (!keys.removeAll(key))
                keys.append(key);
            m_owner->setValue(keys);
            return;
        }
        QPointer<AntTreeSelect> owner(m_owner);
        owner->setValue({key});
        if (owner)
            owner->hidePopup();
    }

    void refreshLabels()
    {
        m_empty->setDescription(antLocale->text(QStringLiteral("Select.emptyText")));
    }

    void applyPopupMetrics(int rows)
    {
        const int panelWidth = std::max(120, m_owner->width());
        const bool empty = rows == 0;
        m_empty->setVisible(empty);
        m_scroll->setVisible(!empty);
        const auto& t = antTheme->tokens();
        const int imageHeight = qRound(t.fontSize * 2.5);
        m_empty->setImageSize(QSize(qRound(imageHeight * 64.0 / 41.0), imageHeight));
        const int emptyHeight = 2 * t.padding + imageHeight + t.marginXS + qRound(t.fontSize * t.lineHeight);
        const int contentHeight = empty ? emptyHeight : qMin(rows, 9) * kTreeRowHeight;
        m_scroll->setFixedHeight(contentHeight);
        const int verticalPadding = empty ? t.lineWidth : t.paddingXS;
        const int panelHeight = contentHeight + verticalPadding * 2;
        QSize targetSize(panelWidth + kPopupShadowMargin * 2, panelHeight + kPopupShadowMargin * 2);
        QPoint targetPos = AntPickerStyle::popupPosition(m_owner, targetSize, kPopupShadowMargin, kPopupInnerPadding);
        // Transparent margins must not steal clicks on the inline editor.
        const bool above = targetPos.y() + kPopupShadowMargin < m_owner->mapToGlobal(QPoint()).y();
        m_topMargin = above ? kPopupShadowMargin : kPopupInnerPadding;
        m_bottomMargin = above ? kPopupInnerPadding : kPopupShadowMargin;
        targetPos.ry() += kPopupShadowMargin - m_topMargin;
        targetSize.setHeight(panelHeight + m_topMargin + m_bottomMargin);
        layout()->setContentsMargins(kPopupShadowMargin + kPopupInnerPadding, m_topMargin + verticalPadding,
                                     kPopupShadowMargin + kPopupInnerPadding, m_bottomMargin + verticalPadding);
        if (QWidget::size() == targetSize)
        {
            ++m_sizeSkipCount;
        }
        else
        {
            setFixedSize(targetSize);
        }

        if (m_treeWidget)
        {
            const int treeHeight = rows * kTreeRowHeight;
            if (m_treeWidget->height() == treeHeight)
            {
                ++m_treeHeightSkipCount;
            }
            else
            {
                m_treeWidget->setFixedHeight(treeHeight);
            }
        }

        if (m_hasTargetPos && m_lastTargetPos == targetPos)
        {
            ++m_geometrySkipCount;
        }
        else
        {
            if (isVisible() && !AntPopupMotion::isClosing(this))
                AntPopupMotion::stop(this);
            m_lastTargetPos = targetPos;
            m_hasTargetPos = true;
        }
        if (pos() != targetPos)
        {
            move(targetPos);
        }

        if (m_owner)
        {
            m_owner->setProperty("antTreeSelectVisibleRowCount", rows);
            m_owner->setProperty("antTreeSelectLastPopupUpdateMode", QStringLiteral("refresh"));
        }
    }

    void syncOwnerPerfCounters() const
    {
        if (!m_owner)
        {
            return;
        }
        m_owner->setProperty("antTreeSelectPopupTreeRebuildCount", m_treeRebuildCount);
        m_owner->setProperty("antTreeSelectPopupGeometrySkipCount", m_geometrySkipCount);
        m_owner->setProperty("antTreeSelectPopupSizeSkipCount", m_sizeSkipCount);
        m_owner->setProperty("antTreeSelectPopupTreeHeightSkipCount", m_treeHeightSkipCount);
    }

protected:
    bool eventFilter(QObject* object, QEvent* event) override
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto* widget = qobject_cast<QWidget*>(object);
            if (widget && widget != this && widget != m_owner && !isAncestorOf(widget)
                && !m_owner->isAncestorOf(widget))
                m_owner->hidePopup();
        }
        else if ((event->type() == QEvent::Hide && object == m_owner)
            || (event->type() == QEvent::WindowDeactivate && object == m_owner->window()))
            m_owner->hidePopup();
        return false;
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        if (handleKey(event->key()))
            event->accept();
        else
            QFrame::keyPressEvent(event);
    }

    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const auto& token = antTheme->tokens();

        QPainterPath path;
        const QRect panelRect = rect().adjusted(kPopupShadowMargin, m_topMargin,
                                                -kPopupShadowMargin, -m_bottomMargin);
        AntPopupShadow::draw(painter, rect().adjusted(0, m_topMargin - kPopupShadowMargin,
            0, kPopupShadowMargin - m_bottomMargin), kPopupShadowMargin);
        path.addRoundedRect(QRectF(panelRect).adjusted(0.5, 0.5, -0.5, -0.5),
                            token.borderRadiusLG, token.borderRadiusLG);

        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorBgElevated);
        painter.drawPath(path);
    }

    void hideEvent(QHideEvent* event) override
    {
        QFrame::hideEvent(event);
        m_activeKey.clear();
        if (m_owner && m_owner->m_open)
            m_owner->hidePopup();
    }

private:
    AntTreeSelect* m_owner;
    AntTree* m_treeWidget = nullptr;
    int m_topMargin = kPopupShadowMargin;
    int m_bottomMargin = kPopupShadowMargin;
    AntEmpty* m_empty = nullptr;
    AntScrollArea* m_scroll = nullptr;
    QVector<AntTreeNode> m_source;
    QString m_query;
    QString m_activeKey;
    int m_appliedTreeDataRevision = -1;
    int m_treeRebuildCount = 0;
    int m_geometrySkipCount = 0;
    int m_sizeSkipCount = 0;
    int m_treeHeightSkipCount = 0;
    QPoint m_lastTargetPos;
    bool m_hasTargetPos = false;
};

AntTreeSelect::AntTreeSelect(QWidget* parent)
    : QWidget(parent)
{
    AntFieldStyle::initialize(m_frameTransition, this, 300);
    connect(antTheme, &AntTheme::themeChanged, this, &AntTreeSelect::updateFrame);
    connect(this, &AntTreeSelect::sizeChanged, this, &AntTreeSelect::updateFrame);
    connect(this, &AntTreeSelect::variantChanged, this, &AntTreeSelect::updateFrame);
    connect(this, &AntTreeSelect::statusChanged, this, &AntTreeSelect::updateFrame);
    connect(this, &AntTreeSelect::openChanged, this, &AntTreeSelect::updateFrame);

    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
    auto* s = new AntTreeSelectStyle(style());
    s->setParent(this);
    setStyle(s);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    syncTreeSelectPerfCounters();

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateTriggerLayout();
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        updateTriggerRegion(rect(), QStringLiteral("theme"));
        if (m_popup && m_popup->isVisible())
        {
            m_popup->refreshFromOwner();
            m_popup->update();
        }
    });
}

AntTreeSelect::~AntTreeSelect()
{
    if (m_searchEdit)
        m_searchEdit->removeEventFilter(this);
    if (m_popup)
    {
        m_open = false;
        AntPopupMotion::stop(m_popup);
        delete m_popup;
        m_popup = nullptr;
    }
}

QVector<AntTreeNode> AntTreeSelect::treeData() const
{
    return m_treeData;
}

void AntTreeSelect::setTreeData(const QVector<AntTreeNode>& data)
{
    m_treeData = data;
    ++m_treeDataRevision;
    if (m_treeDataRevision <= 0)
    {
        m_treeDataRevision = 1;
    }
    invalidateTreeCaches();
    invalidateTitleCache();
    updateDisplayText();
    if (m_popup)
    {
        m_popup->invalidateOwnerData();
        m_popup->refreshFromOwner();
    }
    updateTriggerRegion(rect(), QStringLiteral("treeData"));
}

QStringList AntTreeSelect::value() const
{
    return m_value;
}

void AntTreeSelect::setValue(const QStringList& keys)
{
    if (m_value == keys)
    {
        return;
    }
    m_value = keys;
    if (m_popup)
        m_popup->syncSelection();
    if (!updateDisplayText())
    {
        updateTriggerRegion(rect(), QStringLiteral("value"));
    }
    Q_EMIT valueChanged(m_value);
}

QString AntTreeSelect::placeholder() const
{
    return m_placeholder;
}

void AntTreeSelect::setPlaceholder(const QString& text)
{
    if (m_placeholder != text)
    {
        m_placeholder = text;
        updateTriggerRegion(rect(), QStringLiteral("placeholder"));
        Q_EMIT placeholderChanged(text);
    }
}

bool AntTreeSelect::allowClear() const
{
    return m_allowClear;
}

void AntTreeSelect::setAllowClear(bool enable)
{
    if (m_allowClear != enable)
    {
        m_allowClear = enable;
        updateTriggerRegion(arrowRect().united(clearButtonRect()), QStringLiteral("allowClear"), true);
        Q_EMIT allowClearChanged(enable);
    }
}

bool AntTreeSelect::isMultiple() const
{
    return m_multiple;
}

void AntTreeSelect::setMultiple(bool enable)
{
    if (m_multiple != enable)
    {
        m_multiple = enable;
        if (m_popup)
            m_popup->syncSelection();
        updateDisplayText();
        updateTriggerRegion(rect(), QStringLiteral("multiple"));
        Q_EMIT multipleChanged(enable);
    }
}

bool AntTreeSelect::isTreeCheckable() const
{
    return m_treeCheckable;
}

void AntTreeSelect::setTreeCheckable(bool enable)
{
    if (m_treeCheckable != enable)
    {
        m_treeCheckable = enable;
        if (m_popup)
        {
            m_popup->refreshFromOwner();
        }
        updateTriggerRegion(rect(), QStringLiteral("treeCheckable"));
        Q_EMIT treeCheckableChanged(enable);
    }
}

bool AntTreeSelect::isShowSearch() const
{
    return m_showSearch;
}

void AntTreeSelect::setShowSearch(bool enable)
{
    if (m_showSearch != enable)
    {
        const bool keepFocus = hasFocus() || m_open;
        m_showSearch = enable;
        if (enable && !m_searchEdit)
        {
            m_searchEdit = new QLineEdit(this);
            m_searchEdit->setObjectName(QStringLiteral("antTreeSelectSearch"));
            m_searchEdit->setFrame(false);
            m_searchEdit->setAttribute(Qt::WA_TranslucentBackground);
            m_searchEdit->installEventFilter(this);
            auto translate = [this]() {
                m_searchEdit->setAccessibleName(antLocale->text(QStringLiteral("Select.searchOptions")));
            };
            translate();
            connect(antLocale, &AntLocale::languageChanged, m_searchEdit, translate);
            connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
                if (!m_showSearch || !isEnabled())
                    return;
                layoutSearch();
                update();
                if (m_open)
                    m_popup->refreshFromOwner();
                else
                    showPopup();
            });
        }
        setFocusProxy(enable ? m_searchEdit : nullptr);
        if (!enable)
        {
            m_composing = false;
            m_searchEdit->clear();
        }
        layoutSearch();
        m_searchEdit->setVisible(enable);
        if (keepFocus)
            setFocus(Qt::OtherFocusReason);
        updateFrame();
        if (m_popup)
        {
            m_popup->refreshFromOwner();
        }
        Q_EMIT showSearchChanged(enable);
    }
}

Ant::Size AntTreeSelect::size() const
{
    return m_size;
}

void AntTreeSelect::setSize(Ant::Size size)
{
    if (m_size != size)
    {
        m_size = size;
        invalidateTriggerLayout();
        updateGeometry();
        updateTriggerRegion(rect(), QStringLiteral("size"));
        Q_EMIT sizeChanged(m_size);
        Q_EMIT selectSizeChanged(m_size);
    }
}

Ant::Status AntTreeSelect::status() const
{
    return m_status;
}

void AntTreeSelect::setStatus(Ant::Status status)
{
    if (m_status != status)
    {
        m_status = status;
        updateTriggerRegion(rect(), QStringLiteral("status"));
        Q_EMIT statusChanged(status);
    }
}

Ant::Variant AntTreeSelect::variant() const
{
    return m_variant;
}

void AntTreeSelect::setVariant(Ant::Variant variant)
{
    if (m_variant != variant)
    {
        m_variant = variant;
        updateTriggerRegion(rect(), QStringLiteral("variant"));
        Q_EMIT variantChanged(variant);
    }
}

bool AntTreeSelect::isOpen() const
{
    return m_open;
}

void AntTreeSelect::setOpen(bool open)
{
    if (open)
    {
        showPopup();
    }
    else
    {
        hidePopup();
    }
}

QString AntTreeSelect::displayText() const
{
    return m_displayText;
}

bool AntTreeSelect::isHovered() const
{
    return m_hovered;
}

QSize AntTreeSelect::sizeHint() const
{
    return triggerLayout().sizeHint;
}

QSize AntTreeSelect::minimumSizeHint() const
{
    return triggerLayout().minimumSizeHint;
}

void AntTreeSelect::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntTreeSelect::mousePressEvent(QMouseEvent* event)
{
    if (!isEnabled() || event->button() != Qt::LeftButton)
        return;

    if (m_allowClear && !m_value.isEmpty() && isOverClear(event->pos()))
    {
        setValue({});
        return;
    }

    setFocus(Qt::MouseFocusReason);
    if (m_open)
    {
        hidePopup();
    }
    else
    {
        showPopup();
    }
}

void AntTreeSelect::enterEvent(AntEnterEvent* event)
{
    m_hovered = true;
    updateFrame();
    QWidget::enterEvent(event);
}

void AntTreeSelect::leaveEvent(QEvent* event)
{
    m_hovered = false;
    updateFrame();
    QWidget::leaveEvent(event);
}

void AntTreeSelect::focusInEvent(QFocusEvent* event)
{
    updateFrame();
    QWidget::focusInEvent(event);
}

void AntTreeSelect::focusOutEvent(QFocusEvent* event)
{
    if (m_open && !m_showSearch)
        hidePopup();
    updateFrame();
    QWidget::focusOutEvent(event);
}

void AntTreeSelect::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        if (!isEnabled())
            hidePopup();
        setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
        updateFrame();
    }
    QWidget::changeEvent(event);
}

void AntTreeSelect::resizeEvent(QResizeEvent* event)
{
    invalidateTriggerLayout();
    layoutSearch();
    if (m_open)
        m_popup->refreshFromOwner();
    QWidget::resizeEvent(event);
}

void AntTreeSelect::wheelEvent(QWheelEvent* event)
{
    Q_UNUSED(event)
}

void AntTreeSelect::keyPressEvent(QKeyEvent* event)
{
    if (m_open && m_popup && m_popup->handleKey(event->key()))
        return;
    if (!m_open && (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return
        || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Down || event->key() == Qt::Key_Up))
    {
        showPopup();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntTreeSelect::showPopup()
{
    if (!isEnabled() || (m_open && m_popup && m_popup->isVisible()))
        return;

    if (!m_popup)
    {
        m_popup = new TreeSelectPopup(this);
    }

    m_popup->refreshFromOwner();
    AntPopupMotion::show(m_popup, AntPickerStyle::popupPlacement(this, m_popup));
    m_popup->watchOutsideClicks(true);
    setFocus(Qt::PopupFocusReason);
    const bool wasOpen = m_open;
    m_open = true;
    if (!wasOpen)
    {
        Q_EMIT openChanged(true);
    }
    updateTriggerRegion(arrowRect(), QStringLiteral("open"));
}

void AntTreeSelect::hidePopup()
{
    if (!m_open && (!m_popup || !m_popup->isVisible()))
    {
        return;
    }

    if (m_popup && m_popup->isVisible())
    {
        AntPopupMotion::hide(m_popup, AntPickerStyle::popupPlacement(this, m_popup));
    }
    m_popup->watchOutsideClicks(false);
    const bool wasOpen = m_open;
    m_open = false;
    m_composing = false;
    if (m_searchEdit)
    {
        const QSignalBlocker blocker(m_searchEdit);
        m_searchEdit->clear();
    }
    if (wasOpen)
    {
        Q_EMIT openChanged(false);
    }
    updateTriggerRegion(arrowRect(), QStringLiteral("open"));
}

bool AntTreeSelect::updateDisplayText()
{
    const QString oldDisplayText = m_displayText;
    if (m_value.isEmpty())
    {
        m_displayText.clear();
    }
    else
    {
        QStringList titles = findNodeTitles(m_treeData, m_value);
        m_displayText = titles.join(QStringLiteral(", "));
    }
    layoutSearch();
    if (m_displayText == oldDisplayText)
    {
        return false;
    }
    updateTriggerRegion(rect(), QStringLiteral("display"));
    return true;
}

QString AntTreeSelect::findNodeTitle(const QVector<AntTreeNode>& nodes, const QString& key) const
{
    Q_UNUSED(nodes)
    ensureTitleCache();
    return m_titleCache.value(key);
}

QStringList AntTreeSelect::findNodeTitles(const QVector<AntTreeNode>& nodes, const QStringList& keys) const
{
    Q_UNUSED(nodes)
    ensureTitleCache();
    QStringList titles;
    titles.reserve(keys.size());
    for (const auto& key : keys)
    {
        titles.append(m_titleCache.value(key));
    }
    return titles;
}

const AntTreeSelect::TriggerLayout& AntTreeSelect::triggerLayout() const
{
    if (m_triggerLayout.valid
        && m_triggerLayout.widgetSize == QWidget::size()
        && m_triggerLayout.selectSize == m_size)
    {
        ++m_triggerLayoutCacheHitCount;
        syncTreeSelectPerfCounters();
        return m_triggerLayout;
    }

    const auto& token = antTheme->tokens();
    m_triggerLayout = TriggerLayout{};
    m_triggerLayout.widgetSize = QWidget::size();
    m_triggerLayout.selectSize = m_size;
    switch (m_size)
    {
    case Ant::Size::Large:
        m_triggerLayout.height = token.controlHeightLG;
        m_triggerLayout.fontSize = token.fontSizeLG;
        break;
    case Ant::Size::Small:
        m_triggerLayout.height = token.controlHeightSM;
        m_triggerLayout.fontSize = token.fontSize;
        break;
    default:
        m_triggerLayout.height = token.controlHeight;
        m_triggerLayout.fontSize = token.fontSize;
        break;
    }
    m_triggerLayout.paddingX = m_size == Ant::Size::Small ? token.paddingXS : token.paddingSM;
    m_triggerLayout.arrowWidth = token.fontSizeSM + token.paddingXXS;
    m_triggerLayout.radius = AntPickerStyle::radius(m_size);
    m_triggerLayout.triggerRect = rect();
    const int extent = token.fontSizeSM;
    m_triggerLayout.arrowRect = QRect(width() - m_triggerLayout.paddingX - extent,
                                      (height() - extent) / 2, extent, extent);
    m_triggerLayout.clearButtonRect = m_triggerLayout.arrowRect.adjusted(-2, -2, 2, 2);
    m_triggerLayout.sizeHint = QSize(220, m_triggerLayout.height);
    m_triggerLayout.minimumSizeHint = QSize(80, m_triggerLayout.height);
    m_triggerLayout.valid = true;
    ++m_triggerLayoutBuildCount;
    syncTreeSelectPerfCounters();
    return m_triggerLayout;
}

int AntTreeSelect::treeDataRevision() const
{
    return m_treeDataRevision;
}

int AntTreeSelect::visibleTreeRowCount() const
{
    if (m_cachedVisibleRowRevision == m_treeDataRevision)
    {
        ++m_visibleRowsCacheHitCount;
        syncTreeSelectPerfCounters();
        return m_cachedVisibleRows;
    }

    m_cachedVisibleRows = std::max(1, visibleTreeRows(m_treeData));
    m_cachedVisibleRowRevision = m_treeDataRevision;
    ++m_visibleRowsBuildCount;
    syncTreeSelectPerfCounters();
    return m_cachedVisibleRows;
}

void AntTreeSelect::invalidateTriggerLayout() const
{
    m_triggerLayout.valid = false;
    syncTreeSelectPerfCounters();
}

void AntTreeSelect::invalidateTreeCaches() const
{
    m_cachedVisibleRowRevision = -1;
    syncTreeSelectPerfCounters();
}

void AntTreeSelect::invalidateTitleCache() const
{
    m_titleCacheRevision = -1;
    m_titleCache.clear();
    syncTreeSelectPerfCounters();
}

void AntTreeSelect::ensureTitleCache() const
{
    if (m_titleCacheRevision == m_treeDataRevision)
    {
        return;
    }

    m_titleCache.clear();
    collectNodeTitles(m_treeData);
    m_titleCacheRevision = m_treeDataRevision;
    ++m_titleCacheBuildCount;
    syncTreeSelectPerfCounters();
}

void AntTreeSelect::collectNodeTitles(const QVector<AntTreeNode>& nodes) const
{
    for (const auto& node : nodes)
    {
        m_titleCache.insert(node.key, node.title);
        if (!node.children.isEmpty())
        {
            collectNodeTitles(node.children);
        }
    }
}

void AntTreeSelect::updateTriggerRegion(const QRect& dirty, const QString& mode, bool clearScoped)
{
    QRect updateRect = dirty;
    if (!updateRect.isValid() || updateRect.isEmpty())
    {
        updateRect = rect();
    }
    ++m_triggerUpdateCount;
    if (clearScoped)
    {
        ++m_clearRegionUpdateCount;
    }
    setProperty("antTreeSelectLastUpdateMode", mode);
    syncTreeSelectPerfCounters();
    update(updateRect);
}

void AntTreeSelect::syncTreeSelectPerfCounters() const
{
    auto* self = const_cast<AntTreeSelect*>(this);
    self->setProperty("antTreeSelectTriggerLayoutBuildCount", m_triggerLayoutBuildCount);
    self->setProperty("antTreeSelectTriggerLayoutCacheHitCount", m_triggerLayoutCacheHitCount);
    self->setProperty("antTreeSelectVisibleRowsBuildCount", m_visibleRowsBuildCount);
    self->setProperty("antTreeSelectVisibleRowsCacheHitCount", m_visibleRowsCacheHitCount);
    if (!m_popup)
        self->setProperty("antTreeSelectVisibleRowCount", m_cachedVisibleRows);
    self->setProperty("antTreeSelectTitleCacheBuildCount", m_titleCacheBuildCount);
    self->setProperty("antTreeSelectTriggerUpdateCount", m_triggerUpdateCount);
    self->setProperty("antTreeSelectClearRegionUpdateCount", m_clearRegionUpdateCount);
}

QRect AntTreeSelect::triggerRect() const
{
    return triggerLayout().triggerRect;
}

QRect AntTreeSelect::clearButtonRect() const
{
    return triggerLayout().clearButtonRect;
}

QRect AntTreeSelect::arrowRect() const
{
    return triggerLayout().arrowRect;
}

bool AntTreeSelect::isOverClear(const QPoint& pos) const
{
    return clearButtonRect().contains(pos);
}

bool AntTreeSelect::searching() const
{
    return m_showSearch && m_searchEdit && (m_composing || !m_searchEdit->text().isEmpty());
}

void AntTreeSelect::layoutSearch()
{
    if (!m_searchEdit || !m_showSearch)
        return;
    const auto& t = antTheme->tokens();
    const auto& m = triggerLayout();
    auto colors = m_searchEdit->palette();
    colors.setColor(QPalette::Base, Qt::transparent);
    colors.setColor(QPalette::Window, Qt::transparent);
    colors.setColor(QPalette::Text, t.colorText);
    colors.setColor(QPalette::Highlight, AntFieldStyle::selectionBackground());
    colors.setColor(QPalette::HighlightedText, t.colorText);
    m_searchEdit->setPalette(colors);
    m_searchEdit->setFont(AntStyleBase::withPixelSize(font(), m.fontSize));
    const int x = m.paddingX - 2;
    m_searchEdit->setGeometry(x, 1, qMax(1, m.arrowRect.left() - t.paddingXXS - x), height() - 2);
}

bool AntTreeSelect::eventFilter(QObject* object, QEvent* event)
{
    if (m_showSearch && object == m_searchEdit)
    {
        if (event->type() == QEvent::InputMethod)
        {
            m_composing = !static_cast<QInputMethodEvent*>(event)->preeditString().isEmpty();
            update();
        }
        else if (event->type() == QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
            showPopup();
        else if (event->type() == QEvent::FocusIn)
            updateFrame();
        else if (event->type() == QEvent::FocusOut)
        {
            if (static_cast<QFocusEvent*>(event)->reason() != Qt::PopupFocusReason)
                hidePopup();
            updateFrame();
        }
        else if (event->type() == QEvent::KeyPress)
        {
            auto* key = static_cast<QKeyEvent*>(event);
            if (key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab)
                hidePopup();
            if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter || key->key() == Qt::Key_Escape
                || key->key() == Qt::Key_Up || key->key() == Qt::Key_Down)
            {
                if (!m_composing)
                    keyPressEvent(key);
                return true;
            }
        }
    }
    return QWidget::eventFilter(object, event);
}

void AntTreeSelect::updateFrame()
{
    layoutSearch();
    AntPickerStyle::sync(this, m_frameTransition, m_focusRing, m_size, m_status, m_variant,
                         m_hovered, hasFocus() || m_open);
    update();
}
