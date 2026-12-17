#include "AntListy.h"

#include "core/AntTheme.h"
#include "AntScrollBar.h"

#include <QAbstractListModel>
#include <QEvent>
#include <QHash>
#include <QListView>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QVBoxLayout>
#include <QVector>

#include <functional>

namespace
{
constexpr int kRowHeight = 40;
constexpr int kGroupHeaderHeight = 32;

enum ListyRole
{
    TitleRole = Qt::UserRole,
    DescriptionRole,
    KeyRole,
    GroupRole,
    RowKindRole, // 0 = item, 1 = group header, 2 = loading footer
};

struct ListyRow
{
    int itemIndex;
    int headerRow;
};
} // namespace

// 内部模型：持有扁平行（条目 + 分组头 + 加载行），对外不可见。
class AntListyModel : public QAbstractListModel
{
public:
    explicit AntListyModel(QObject* parent = nullptr)
        : QAbstractListModel(parent)
    {
    }

    int rowCount(const QModelIndex& parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : contentRowCount() + int(m_loading);
    }

    QVariant data(const QModelIndex& index, int role) const override
    {
        const int kind = rowKind(index.row());
        if (kind < 0)
        {
            return {};
        }
        if (role == RowKindRole)
        {
            return kind;
        }
        if (kind == 2)
        {
            return role == TitleRole ? QVariant(QStringLiteral("Loading...")) : QVariant();
        }
        const AntListyItem& item = m_items.at(m_grouping ? m_groupRows.at(index.row()).itemIndex : index.row());
        if (kind == 1)
        {
            return role == TitleRole || role == GroupRole ? QVariant(item.group) : QVariant();
        }
        switch (role)
        {
        case TitleRole: return item.title;
        case DescriptionRole: return item.description;
        case KeyRole: return item.key;
        case GroupRole: return item.group;
        default: return {};
        }
    }

    Qt::ItemFlags flags(const QModelIndex& index) const override
    {
        const int kind = rowKind(index.row());
        if (kind < 0 || kind == 2)
        {
            // 加载行不可交互
            return Qt::NoItemFlags;
        }
        if (kind == 1)
        {
            // 分组头不可选中、不可拖动，但可作为放置目标
            return Qt::ItemIsEnabled | Qt::ItemIsDropEnabled;
        }
        Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
        if (m_dragSorting)
        {
            f |= Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled;
        }
        return f;
    }

    Qt::DropActions supportedDropActions() const override { return Qt::MoveAction; }

    bool moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
                  const QModelIndex& destinationParent, int destinationChild) override
    {
        if (m_grouping)
        {
            // 分组模式下拖动会打乱分组头位置，直接拒绝
            return false;
        }
        const int lastSource = sourceRow + count - 1;
        if (sourceRow < 0 || lastSource >= m_items.size() || destinationChild < 0 ||
            destinationChild > m_items.size() || count <= 0)
        {
            return false;
        }
        if (!beginMoveRows(sourceParent, sourceRow, lastSource, destinationParent, destinationChild))
        {
            return false;
        }
        QList<AntListyItem> moved = m_items.mid(sourceRow, count);
        m_items.erase(m_items.begin() + sourceRow, m_items.begin() + sourceRow + count);
        const int adjusted = destinationChild > sourceRow ? destinationChild - count : destinationChild;
        for (int i = 0; i < moved.size(); ++i)
        {
            m_items.insert(adjusted + i, moved.at(i));
        }
        rebuildRows();
        endMoveRows();
        if (onOrderChanged)
        {
            onOrderChanged();
        }
        return true;
    }

    void setItems(const QList<AntListyItem>& items)
    {
        beginResetModel();
        m_items = items;
        rebuildRows();
        endResetModel();
    }

    void append(const QList<AntListyItem>& items)
    {
        if (items.isEmpty())
        {
            return;
        }
        // 保持旧行和选中项有效，新数据插在加载行之前。
        const int first = contentRowCount();
        int added = items.size();
        if (m_grouping)
        {
            const AntListyItem* previous = m_items.isEmpty() ? nullptr : &m_items.constLast();
            for (const auto& item : items)
            {
                if (!previous || previous->group != item.group)
                {
                    ++added;
                }
                previous = &item;
            }
        }
        beginInsertRows({}, first, first + added - 1);
        const int start = m_items.size();
        m_items.append(items);
        appendRows(start);
        endInsertRows();
    }

    void clearItems()
    {
        beginResetModel();
        m_items.clear();
        rebuildRows();
        endResetModel();
    }

    void setGrouping(bool grouping)
    {
        if (m_grouping == grouping)
        {
            return;
        }
        beginResetModel();
        m_grouping = grouping;
        rebuildRows();
        endResetModel();
    }

    void setLoading(bool loading)
    {
        if (m_loading == loading)
        {
            return;
        }
        const int footer = contentRowCount();
        if (loading)
        {
            beginInsertRows({}, footer, footer);
            m_loading = true;
            endInsertRows();
        }
        else
        {
            beginRemoveRows({}, footer, footer);
            m_loading = false;
            endRemoveRows();
        }
    }

    void setDragSorting(bool sorting)
    {
        m_dragSorting = sorting;
    }

    const QList<AntListyItem>& items() const { return m_items; }

    // 内部模型不用 Q_OBJECT，通过回调通知拖拽排序完成。
    std::function<void()> onOrderChanged;

    // 数据行号 -> items 下标（跳过分组头和加载行）
    int itemIndexForRow(int row) const
    {
        if (rowKind(row) != 0)
        {
            return -1;
        }
        return m_grouping ? m_groupRows.at(row).itemIndex : row;
    }

    int rowForItemIndex(int itemIndex) const
    {
        if (itemIndex < 0 || itemIndex >= m_items.size())
        {
            return -1;
        }
        return m_grouping ? m_itemRows.at(itemIndex) : itemIndex;
    }

    int rowForKey(const QString& key) const
    {
        return rowForItemIndex(m_keyIndices.value(key, -1));
    }

    int rowForGroup(const QString& group) const
    {
        return m_groupHeaders.value(group, -1);
    }

    int groupHeaderRow(int row) const
    {
        if (!m_grouping || m_groupRows.isEmpty() || row < 0)
        {
            return -1;
        }
        return m_groupRows.at(qMin(row, contentRowCount() - 1)).headerRow;
    }

    int rowKind(int row) const
    {
        if (row < 0 || row >= rowCount())
        {
            return -1;
        }
        if (row == contentRowCount())
        {
            return 2;
        }
        return m_grouping && m_groupRows.at(row).headerRow == row ? 1 : 0;
    }

private:
    int contentRowCount() const
    {
        return m_grouping ? m_groupRows.size() : m_items.size();
    }

    void rebuildRows()
    {
        m_groupHeaders.clear();
        m_keyIndices.clear();
        m_groupRows.clear();
        m_itemRows.clear();
        appendRows(0);
    }

    // 仅分组时需要双向映射。组头指向本组第一个条目，避免复制文本。
    void appendRows(int start)
    {
        int headerRow = m_groupRows.isEmpty() ? -1 : m_groupRows.constLast().headerRow;
        for (int i = start; i < m_items.size(); ++i)
        {
            const auto& item = m_items.at(i);
            if (!m_keyIndices.contains(item.key))
                m_keyIndices.insert(item.key, i);
            if (!m_grouping)
                continue;
            if (i == 0 || m_items.at(i - 1).group != item.group)
            {
                headerRow = m_groupRows.size();
                if (!m_groupHeaders.contains(item.group))
                    m_groupHeaders.insert(item.group, headerRow);
                m_groupRows.append(ListyRow{i, headerRow});
            }
            m_itemRows.append(m_groupRows.size());
            m_groupRows.append(ListyRow{i, headerRow});
        }
    }

    QList<AntListyItem> m_items;
    QHash<QString, int> m_keyIndices;
    QHash<QString, int> m_groupHeaders;
    QVector<ListyRow> m_groupRows;
    QVector<int> m_itemRows;
    bool m_grouping = false;
    bool m_loading = false;
    bool m_dragSorting = false;
};

// 吸顶分组指示 chip，悬浮在列表顶部。
class AntListyGroupChip : public QWidget
{
public:
    explicit AntListyGroupChip(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        hide();
    }

    void setText(const QString& text)
    {
        if (m_text == text)
        {
            return;
        }
        m_text = text;
        updateGeometry();
        update();
    }

    QSize sizeHint() const override
    {
        const QFontMetrics fm(font());
        return QSize(fm.horizontalAdvance(m_text) + 20, 24);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        const auto& tokens = AntTheme::instance()->tokens();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        QColor bg = tokens.colorBgElevated;
        painter.setPen(QPen(tokens.colorBorderSecondary, 1));
        painter.setBrush(bg);
        painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 6, 6);

        painter.setPen(tokens.colorTextSecondary);
        painter.drawText(rect(), Qt::AlignCenter, m_text);
    }

private:
    QString m_text;
};

// 行绘制：Ant token 驱动的 item delegate。
class AntListyItemDelegate : public QStyledItemDelegate
{
public:
    explicit AntListyItemDelegate(QObject* parent = nullptr)
        : QStyledItemDelegate(parent)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        Q_UNUSED(option)
        const int kind = index.data(RowKindRole).toInt();
        return QSize(100, kind == 1 ? kGroupHeaderHeight : kRowHeight);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        const auto& tokens = AntTheme::instance()->tokens();
        const int kind = index.data(RowKindRole).toInt();
        const QRect r = option.rect;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setRenderHint(QPainter::TextAntialiasing, true);

        if (kind == 1)
        {
            // 分组头：小字标题 + 底部分隔
            QFont f = option.font;
            f.setBold(true);
            painter->setFont(f);
            painter->setPen(tokens.colorTextSecondary);
            painter->drawText(r.adjusted(12, 0, -8, 0), Qt::AlignVCenter | Qt::AlignLeft, index.data(TitleRole).toString());
            painter->setPen(QPen(tokens.colorSplit, 1));
            painter->drawLine(r.left() + 12, r.bottom(), r.right(), r.bottom());
        }
        else if (kind == 2)
        {
            painter->setPen(tokens.colorTextTertiary);
            painter->drawText(r, Qt::AlignCenter, index.data(TitleRole).toString());
        }
        else
        {
            const bool selected = option.state & QStyle::State_Selected;
            const bool hovered = option.state & QStyle::State_MouseOver;
            if (selected)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(tokens.colorPrimaryBg);
                painter->drawRoundedRect(r.adjusted(4, 2, -4, -2), 6, 6);
            }
            else if (hovered)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(tokens.colorFillTertiary);
                painter->drawRoundedRect(r.adjusted(4, 2, -4, -2), 6, 6);
            }

            const QString title = index.data(TitleRole).toString();
            const QString description = index.data(DescriptionRole).toString();
            QRect textRect = r.adjusted(16, 0, -12, 0);
            if (description.isEmpty())
            {
                painter->setPen(selected ? tokens.colorPrimary : tokens.colorText);
                painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, title);
            }
            else
            {
                painter->setPen(selected ? tokens.colorPrimary : tokens.colorText);
                painter->drawText(textRect.adjusted(0, 5, 0, 0), Qt::AlignTop | Qt::AlignLeft, title);
                painter->setPen(tokens.colorTextSecondary);
                QFont f = option.font;
                f.setPointSizeF(f.pointSizeF() - 1.0);
                painter->setFont(f);
                painter->drawText(textRect.adjusted(0, 21, 0, 0), Qt::AlignTop | Qt::AlignLeft, description);
            }
        }
        painter->restore();
    }
};

AntListy::AntListy(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_model = new AntListyModel(this);
    m_view = new QListView(this);
    m_view->setModel(m_model);
    m_view->setItemDelegate(new AntListyItemDelegate(m_view));
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_view->setVerticalScrollBar(new AntScrollBar(Qt::Vertical, m_view));
    m_view->setUniformItemSizes(false);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_view);

    m_stickyChip = new AntListyGroupChip(m_view->viewport());

    connect(m_view, &QListView::clicked, this, &AntListy::onViewClicked);
    m_model->onOrderChanged = [this]() { Q_EMIT orderChanged(); };
    connect(m_view->verticalScrollBar(), &QScrollBar::valueChanged, this, &AntListy::onScrolled);
    connect(m_view->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, [this](const QModelIndex& current, const QModelIndex&) {
        const int itemIndex = current.isValid() ? m_model->itemIndexForRow(current.row()) : -1;
        Q_EMIT currentRowChanged(itemIndex);
    });

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(160, 120);
}

AntListy::~AntListy() = default;

void AntListy::setItems(const QList<AntListyItem>& items)
{
    m_model->setItems(items);
    m_loadMoreArmed = true;
    syncStickyChip();
}

void AntListy::addItem(const AntListyItem& item)
{
    addItems({item});
}

void AntListy::addItem(const QString& title, const QString& group)
{
    AntListyItem item;
    item.title = title;
    item.group = group;
    addItem(item);
}

void AntListy::addItems(const QList<AntListyItem>& items)
{
    if (items.isEmpty())
    {
        return;
    }
    m_model->append(items);
    m_loadMoreArmed = true;
    syncStickyChip();
}

void AntListy::clear()
{
    m_model->clearItems();
    syncStickyChip();
}

int AntListy::count() const
{
    return m_model->items().size();
}

AntListyItem AntListy::itemAt(int row) const
{
    const auto& items = m_model->items();
    if (row < 0 || row >= items.size())
    {
        return {};
    }
    return items.at(row);
}

QString AntListy::itemKey(int row) const
{
    return itemAt(row).key;
}

bool AntListy::isGroupingEnabled() const { return m_groupingEnabled; }

void AntListy::setGroupingEnabled(bool enabled)
{
    if (m_groupingEnabled == enabled)
    {
        return;
    }
    m_groupingEnabled = enabled;
    m_model->setGrouping(enabled);
    if (enabled)
    {
        setDragSortingEnabled(false);
    }
    syncStickyChip();
    Q_EMIT groupingEnabledChanged(m_groupingEnabled);
}

bool AntListy::hasStickyGroupHeader() const { return m_stickyGroupHeader; }

void AntListy::setStickyGroupHeader(bool sticky)
{
    if (m_stickyGroupHeader == sticky)
    {
        return;
    }
    m_stickyGroupHeader = sticky;
    syncStickyChip();
    Q_EMIT stickyGroupHeaderChanged(m_stickyGroupHeader);
}

bool AntListy::isDragSortingEnabled() const
{
    return m_view->dragDropMode() == QAbstractItemView::InternalMove;
}

void AntListy::setDragSortingEnabled(bool enabled)
{
    const bool current = isDragSortingEnabled();
    if (current == enabled)
    {
        return;
    }
    if (enabled && m_groupingEnabled)
    {
        setGroupingEnabled(false);
    }
    m_model->setDragSorting(enabled);
    m_view->setDragDropMode(enabled ? QAbstractItemView::InternalMove : QAbstractItemView::NoDragDrop);
    m_view->setDefaultDropAction(Qt::MoveAction);
    Q_EMIT dragSortingEnabledChanged(enabled);
}

bool AntListy::isLoading() const { return m_loading; }

void AntListy::setLoading(bool loading)
{
    if (m_loading == loading)
    {
        return;
    }
    m_loading = loading;
    m_model->setLoading(loading);
    Q_EMIT loadingChanged(m_loading);
}

void AntListy::scrollToKey(const QString& key)
{
    scrollToKey(key, QAbstractItemView::PositionAtCenter);
}

void AntListy::scrollToRow(int row)
{
    scrollToRow(row, QAbstractItemView::PositionAtCenter);
}

void AntListy::scrollToKey(const QString& key, QAbstractItemView::ScrollHint align, int offset)
{
    scrollToModelRow(m_model->rowForKey(key), align, offset);
}

void AntListy::scrollToRow(int row, QAbstractItemView::ScrollHint align, int offset)
{
    scrollToModelRow(m_model->rowForItemIndex(row), align, offset);
}

void AntListy::scrollToGroup(const QString& group, QAbstractItemView::ScrollHint align, int offset)
{
    scrollToModelRow(m_model->rowForGroup(group), align, offset);
}

void AntListy::scrollToModelRow(int row, QAbstractItemView::ScrollHint align, int offset)
{
    const QModelIndex index = m_model->index(row);
    if (!index.isValid())
        return;
    const QRect item = m_view->visualRect(index);
    const int height = m_view->viewport()->height();
    if (item.isEmpty() || height <= 0)
        return;

    qint64 topMargin = offset;
    if (m_stickyGroupHeader && m_groupingEnabled && m_model->rowKind(row) == 0)
    {
        const QModelIndex header = m_model->index(m_model->groupHeaderRow(row));
        topMargin += m_view->visualRect(header).height();
    }
    qint64 targetTop = topMargin;
    const qint64 bottomTarget = qint64(height) - item.height() - offset;
    switch (align)
    {
    case QAbstractItemView::EnsureVisible:
        if (item.top() >= topMargin && item.top() <= bottomTarget)
            return;
        targetTop = item.top() < topMargin ? topMargin : bottomTarget;
        break;
    case QAbstractItemView::PositionAtBottom:
        targetTop = bottomTarget;
        break;
    case QAbstractItemView::PositionAtCenter:
        targetTop = qint64(height - item.height()) / 2 + offset;
        break;
    case QAbstractItemView::PositionAtTop:
        break;
    }
    // One scroll update avoids a transient loadMoreRequested at the bottom.
    auto* bar = m_view->verticalScrollBar();
    const qint64 value = qint64(bar->value()) + item.top() - targetTop;
    bar->setValue(int(qBound(qint64(bar->minimum()), value, qint64(bar->maximum()))));
}

int AntListy::currentRow() const
{
    const QModelIndex current = m_view->currentIndex();
    return current.isValid() ? m_model->itemIndexForRow(current.row()) : -1;
}

void AntListy::setCurrentRow(int row)
{
    const int modelRow = m_model->rowForItemIndex(row);
    if (modelRow >= 0)
    {
        m_view->setCurrentIndex(m_model->index(modelRow));
    }
}

QSize AntListy::sizeHint() const
{
    return QSize(280, 240);
}

void AntListy::onViewClicked(const QModelIndex& index)
{
    const int itemIndex = m_model->itemIndexForRow(index.row());
    if (itemIndex >= 0)
    {
        Q_EMIT itemClicked(itemIndex, m_model->items().at(itemIndex).key);
    }
}

void AntListy::onScrolled(int value)
{
    Q_UNUSED(value)
    syncStickyChip();

    // 无限加载：接近底部且不在加载中时触发一次，setItems/addItems 后重新武装
    if (m_loading || !m_loadMoreArmed)
    {
        return;
    }
    auto* bar = m_view->verticalScrollBar();
    if (bar->maximum() > 0 && bar->value() >= bar->maximum() - 40)
    {
        m_loadMoreArmed = false;
        Q_EMIT loadMoreRequested();
    }
}

void AntListy::syncStickyChip()
{
    if (!m_stickyChip)
    {
        return;
    }
    const bool show = m_stickyGroupHeader && m_groupingEnabled && count() > 0;
    if (!show)
    {
        m_stickyChip->hide();
        return;
    }
    const QModelIndex topIndex = m_view->indexAt(QPoint(0, 0));
    const QModelIndex header = m_model->index(m_model->groupHeaderRow(topIndex.row()));
    // 当前分组头仍在视口内时不显示吸顶 chip，避免遮盖同一分组头。
    if (!header.isValid() || m_view->visualRect(header).bottom() >= 0)
    {
        m_stickyChip->hide();
        return;
    }
    const QString group = header.data(GroupRole).toString();
    if (group.isEmpty())
    {
        m_stickyChip->hide();
        return;
    }
    m_stickyChip->setText(group);
    m_stickyChip->adjustSize();
    m_stickyChip->move(8, 6);
    m_stickyChip->show();
    m_stickyChip->raise();
}
