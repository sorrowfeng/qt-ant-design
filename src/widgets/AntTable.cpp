#include "AntTable.h"

#include <QHash>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QScreen>
#include <QShortcut>
#include <QVBoxLayout>
#include "widgets/AntButton.h"
#include "widgets/AntCheckBox.h"
#include "widgets/AntScrollBar.h"
#include "widgets/AntScrollArea.h"
#include "widgets/AntWidget.h"
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QSizePolicy>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "../styles/AntTableStyle.h"
#include "core/AntLocale.h"
#include "styles/AntPopupShadow_p.h"
#include "core/AntTheme.h"
#include "core/AntItemAccessibility_p.h"
#include "widgets/AntToolTip.h"

namespace
{
class FilterPopup final : public AntWidget
{
public:
    explicit FilterPopup(QWidget* parent) : AntWidget(parent)
    {
        setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_DeleteOnClose);
    }

    static constexpr int Margin = 20;

protected:
    void paintEvent(QPaintEvent*) override
    {
        const auto& token = antTheme->tokens();
        QPainter painter(this);
        AntPopupShadow::draw(painter, rect(), Margin);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorBgElevated);
        painter.drawRoundedRect(rect().adjusted(Margin, Margin, -Margin, -Margin),
                                token.borderRadiusLG, token.borderRadiusLG);
    }
};

} // namespace

// ─── AntTable ───

AntTable::AntTable(QWidget* parent)
    : QWidget(parent)
{
    AntItemAccessibility::install();
    installAntStyle<AntTableStyle>(this);
    connect(antLocale, &AntLocale::languageChanged, this, [this]() {
        if (m_filterPopup)
            m_filterPopup->close();
        update();
    });
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);

    connect(this, &AntTable::selectionChanged, this, [this]() { AntItemAccessibility::selectionChanged(this); });
    connect(this, &AntTable::currentCellChanged, this, [this]() { AntItemAccessibility::focusChanged(this); });
    connect(this, &AntTable::rowExpanded, this, [this]() { AntItemAccessibility::reset(this); });
    connect(this, &AntTable::pageChanged, this, [this]() { AntItemAccessibility::reset(this); });
    connect(this, &AntTable::pageSizeChanged, this, [this]() { AntItemAccessibility::reset(this); });
    m_horizontal = new AntScrollBar(Qt::Horizontal, this);
    m_horizontal->setAutoHide(false);
    m_horizontal->setFocusPolicy(Qt::NoFocus);
    m_horizontal->hide();
    connect(m_horizontal, &QScrollBar::valueChanged, this, [this]() {
        hideRowToolTip();
        update();
    });
    m_spinner.setPrecise(true);
    m_spinner.setInterval(16);
    m_spinner.setStep(5);
    connect(&m_spinner, &AntSpinner::ticked, this, [this]() { update(); });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        updateGeometry();
        updateScrollRange();
    });
    m_rowToolTipTarget = new QWidget(this);
    m_rowToolTipTarget->setObjectName(QStringLiteral("AntTableRowToolTipTarget"));
    m_rowToolTipTarget->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_rowToolTipTarget->setAttribute(Qt::WA_NoSystemBackground, true);
    m_rowToolTipTarget->setAutoFillBackground(false);
    m_rowToolTipTarget->hide();

    m_rowToolTip = new AntToolTip(this);
    m_rowToolTip->setObjectName(QStringLiteral("AntTableRowToolTip"));
    m_rowToolTip->setPlacement(Ant::Placement::Top);
    m_rowToolTip->setTarget(m_rowToolTipTarget);
}

// ─── Column management ───

void AntTable::addColumn(const AntTableColumn& column)
{
    m_columns.append(column);
    if (!rebuildDisplayOrder())
        return;
    updateGeometry();
    update();
    Q_EMIT columnsChanged();
}

void AntTable::removeColumn(const QString& key)
{
    if (m_filterPopup)
        m_filterPopup->close();
    for (int i = m_columns.size() - 1; i >= 0; --i)
    {
        const auto& col = m_columns.at(i);
        if ((col.key.isEmpty() ? col.dataIndex : col.key) == key)
        {
            m_columns.remove(i);
            if (i == m_currentColumn)
                m_currentColumn = -1;
            else if (i < m_currentColumn)
                --m_currentColumn;
        }
    }
    const bool filtered = m_filters.remove(key) > 0;
    if (m_sortColumn == key)
    {
        m_sortColumn.clear();
        m_sortOrder = Ant::TableSortOrder::None;
    }
    if (!rebuildDisplayOrder())
        return;
    updateGeometry();
    update();
    QPointer<AntTable> guard(this);
    Q_EMIT columnsChanged();
    if (guard && filtered)
        Q_EMIT filtersChanged();
}

void AntTable::setColumns(const QVector<AntTableColumn>& columns)
{
    if (m_filterPopup)
        m_filterPopup->close();
    const bool filtered = !m_filters.isEmpty();
    m_filters.clear();
    m_currentColumn = -1;
    m_columns = columns;
    m_sortColumn.clear();
    m_sortOrder = Ant::TableSortOrder::None;
    if (!rebuildDisplayOrder())
        return;
    updateGeometry();
    update();
    QPointer<AntTable> guard(this);
    Q_EMIT columnsChanged();
    if (guard && filtered)
        Q_EMIT filtersChanged();
}

QVector<AntTableColumn> AntTable::columns() const
{
    return m_columns;
}

int AntTable::columnCount() const
{
    return m_columns.size();
}

AntTableColumn AntTable::columnAt(int index) const
{
    if (index < 0 || index >= m_columns.size())
    {
        return {};
    }
    return m_columns.at(index);
}

QStringList AntTable::headerLabels() const
{
    QStringList labels;
    labels.reserve(m_columns.size());
    for (const auto& column : m_columns)
    {
        labels.append(column.title);
    }
    return labels;
}

// ─── Row management ───

void AntTable::addRow(const AntTableRow& row)
{
    m_rows.append(row);
    if (row.selected)
    {
        normalizeRadioSelection();
    }
    if (m_sortOrder == Ant::TableSortOrder::None && m_filters.isEmpty())
    {
        ++m_orderRevision;
        m_displayOrder.append(m_rows.size() - 1);
        if (!row.expandedText.isEmpty())
        {
            m_hasDetails = true;
            if (row.expanded)
                m_expandedRows.append(rowCount() - 1);
        }
        updateScrollRange();
        AntItemAccessibility::reset(this);
    }
    else
    {
        if (!rebuildDisplayOrder())
            return;
    }
    const bool addedSelection = m_rows.constLast().selected;
    if (rowCount() - 1 <= m_pageSize || row.expanded)
        updateGeometry();
    update();
    QPointer<AntTable> guard(this);
    Q_EMIT rowsChanged();
    if (guard && addedSelection)
    {
        Q_EMIT selectionChanged(selectedRowKeys());
    }
}

void AntTable::removeRow(int index)
{
    const int sourceIndex = sourceRowIndex(index);
    if (sourceIndex < 0 || sourceIndex >= m_rows.size())
    {
        return;
    }
    if (sourceIndex == m_currentSourceRowIndex)
    {
        m_currentSourceRowIndex = -1;
        m_currentColumn = -1;
    }
    else if (sourceIndex < m_currentSourceRowIndex)
    {
        --m_currentSourceRowIndex;
    }
    const bool indexKeys = m_rowKey.isEmpty() && m_columns.isEmpty();
    const bool selectionAffected = m_rows.at(sourceIndex).selected
        || (indexKeys && std::any_of(m_rows.cbegin() + sourceIndex + 1, m_rows.cend(),
                                     [](const AntTableRow& row) { return row.selected; }));
    m_rows.remove(sourceIndex);
    updateGeometry();
    if (!rebuildDisplayOrder())
        return;
    if (m_hoveredRow >= m_rows.size())
    {
        m_hoveredRow = -1;
    }
    update();
    QPointer<AntTable> guard(this);
    Q_EMIT rowsChanged();
    if (guard && selectionAffected)
    {
        Q_EMIT selectionChanged(selectedRowKeys());
    }
}

void AntTable::setRows(const QVector<AntTableRow>& rows)
{
    const QStringList previousKeys = selectedRowKeys();
    m_rows = rows;
    updateGeometry();
    normalizeRadioSelection();
    m_scrollY = 0;
    m_hoveredRow = -1;
    m_currentSourceRowIndex = -1;
    m_currentColumn = -1;
    if (!rebuildDisplayOrder())
        return;
    update();
    QPointer<AntTable> guard(this);
    Q_EMIT rowsChanged();
    if (!guard)
        return;
    const QStringList keys = selectedRowKeys();
    if (previousKeys != keys)
    {
        Q_EMIT selectionChanged(keys);
    }
}

void AntTable::clearRows()
{
    setRows({});
}

int AntTable::rowCount() const
{
    return m_displayOrder.size();
}

AntTableRow AntTable::rowAt(int index) const
{
    const int sourceIndex = sourceRowIndex(index);
    if (sourceIndex < 0 || sourceIndex >= m_rows.size())
    {
        return {};
    }
    return m_rows.at(sourceIndex);
}

QVector<AntTableRow> AntTable::rows() const
{
    QVector<AntTableRow> orderedRows;
    orderedRows.reserve(rowCount());
    for (int displayIndex = 0; displayIndex < rowCount(); ++displayIndex)
    {
        const int sourceIndex = sourceRowIndex(displayIndex);
        if (sourceIndex >= 0 && sourceIndex < m_rows.size())
        {
            orderedRows.append(m_rows.at(sourceIndex));
        }
    }
    return orderedRows;
}

QVariant AntTable::cellData(int row, const QString& dataIndex) const
{
    const int sourceIndex = sourceRowIndex(row);
    if (sourceIndex < 0 || sourceIndex >= m_rows.size())
    {
        return {};
    }
    return m_rows.at(sourceIndex).data.value(dataIndex);
}

void AntTable::setData(int row, const QString& dataIndex, const QVariant& value)
{
    const int sourceIndex = sourceRowIndex(row);
    if (sourceIndex < 0 || sourceIndex >= m_rows.size())
    {
        return;
    }
    if (m_rows.at(sourceIndex).data.value(dataIndex) == value)
    {
        return;
    }

    const bool selected = m_rows.at(sourceIndex).selected;
    const QString oldKey = selected ? keyForRow(sourceIndex) : QString();
    m_rows[sourceIndex].data[dataIndex] = value;
    const bool keyChanged = selected && keyForRow(sourceIndex) != oldKey;
    if (!m_filters.isEmpty() || sortDataIndex() == dataIndex)
    {
        if (!rebuildDisplayOrder())
            return;
        updateGeometry();
    }
    update();
    QPointer<AntTable> guard(this);
    const quint64 revision = m_orderRevision;
    Q_EMIT cellDataChanged(row, dataIndex, value);
    if (!guard || revision != m_orderRevision)
        return;
    Q_EMIT rowsChanged();
    if (guard && keyChanged && revision == m_orderRevision)
    {
        Q_EMIT selectionChanged(selectedRowKeys());
    }
}

// ─── Properties ───

bool AntTable::isBordered() const { return m_bordered; }

void AntTable::setBordered(bool bordered)
{
    if (m_bordered == bordered)
    {
        return;
    }
    m_bordered = bordered;
    update();
    Q_EMIT borderedChanged(m_bordered);
}

Ant::Size AntTable::size() const { return m_size; }

void AntTable::setSize(Ant::Size size)
{
    if (m_size == size)
    {
        return;
    }
    m_size = size;
    m_scrollY = 0;
    updateScrollRange();
    updateGeometry();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT tableSizeChanged(m_size);
}

bool AntTable::isLoading() const { return m_loading; }

void AntTable::setLoading(bool loading)
{
    if (m_loading == loading)
    {
        return;
    }
    m_loading = loading;
    m_horizontal->setEnabled(!loading);
    m_spinner.setRunning(m_loading && isVisible());
    if (loading && m_filterPopup)
        m_filterPopup->close();
    update();
    Q_EMIT loadingChanged(m_loading);
}

Ant::TableSelectionMode AntTable::rowSelection() const { return m_rowSelection; }

void AntTable::setRowSelection(Ant::TableSelectionMode mode)
{
    if (m_rowSelection == mode)
    {
        return;
    }
    m_rowSelection = mode;
    updateScrollRange();
    updateGeometry();
    // Clear selections when mode changes
    bool hadSelection = false;
    for (auto& row : m_rows)
    {
        hadSelection |= row.selected;
        row.selected = false;
    }
    m_currentSourceRowIndex = -1;
    update();
    Q_EMIT rowSelectionChanged(m_rowSelection);
    if (hadSelection)
    {
        Q_EMIT selectionChanged({});
    }
}

// ─── Sorting ───

QString AntTable::currentSortColumn() const { return m_sortColumn; }

Ant::TableSortOrder AntTable::sortOrder() const { return m_sortOrder; }

void AntTable::setSortOrder(const QString& columnKey, Ant::TableSortOrder order)
{
    const QString nextColumn = order == Ant::TableSortOrder::None ? QString() : columnKey;
    if (m_sortColumn == nextColumn && m_sortOrder == order)
    {
        return;
    }
    m_sortColumn = nextColumn;
    m_sortOrder = order;
    m_scrollY = 0;
    if (!rebuildDisplayOrder())
        return;
    update();
    Q_EMIT sortChanged(m_sortColumn, m_sortOrder);
}

// ─── Pagination ───

int AntTable::currentPage() const { return m_currentPage; }

void AntTable::setCurrentPage(int page)
{
    const int total = totalPages();
    page = qBound(1, page, qMax(1, total));
    if (m_currentPage == page)
    {
        return;
    }
    m_currentPage = page;
    if (m_hasDetails)
        updateGeometry();
    m_scrollY = 0;
    m_hoveredRow = -1;
    hideRowToolTip();
    update();
    Q_EMIT pageChanged(m_currentPage);
}

int AntTable::pageSize() const { return m_pageSize; }

void AntTable::setPageSize(int size)
{
    size = qMax(1, size);
    if (m_pageSize == size)
    {
        return;
    }
    m_pageSize = size;
    updateGeometry();
    m_scrollY = 0;
    QPointer<AntTable> guard(this);
    setCurrentPage(m_currentPage);
    if (!guard)
        return;
    updateScrollRange();
    update();
    Q_EMIT pageSizeChanged(m_pageSize);
}

int AntTable::totalPages() const
{
    return rowCount() == 0 ? 1 : 1 + (rowCount() - 1) / m_pageSize;
}

QSize AntTable::sizeHint() const
{
    const TableMetrics m = metrics();
    const int tableWidth = qMax(520, prefixWidth() + totalColumnsWidth());
    const qint64 unusedSlots = qMin(rowCount(), m_pageSize) - visibleRowCount();
    const qint64 bodyH = !rowCount() ? 180 : rowOffset(pageEndIndex()) + unusedSlots * m.rowHeight;
    const int paginationH = totalPages() > 1 ? 48 : 0;
    return QSize(tableWidth, int(qMin<qint64>(QWIDGETSIZE_MAX, m.headerHeight + bodyH + paginationH)));
}

int AntTable::heightForWidth(int width) const
{
    const int scroll = width < prefixWidth() + totalColumnsWidth() ? antTheme->tokens().paddingXS : 0;
    return qMin(QWIDGETSIZE_MAX, sizeHint().height() + scroll);
}

QSize AntTable::minimumSizeHint() const
{
    const TableMetrics m = metrics();
    return QSize(320, m.headerHeight + m.rowHeight + (totalPages() > 1 ? 48 : 0));
}

// ─── Layout accessors ───

int AntTable::scrollY() const { return m_scrollY; }

int AntTable::hoveredRow() const { return m_hoveredRow; }

// ─── Selection helpers ───

QString AntTable::rowKey() const { return m_rowKey; }

void AntTable::setRowKey(const QString& dataIndex)
{
    if (m_rowKey == dataIndex)
    {
        return;
    }
    const QStringList previousKeys = selectedRowKeys();
    m_rowKey = dataIndex;
    Q_EMIT rowKeyChanged(m_rowKey);
    const QStringList keys = selectedRowKeys();
    if (previousKeys != keys)
    {
        Q_EMIT selectionChanged(keys);
    }
}

QString AntTable::keyForRow(int sourceIndex) const
{
    if (m_rowKey.isEmpty() && m_columns.isEmpty())
    {
        return QString::number(sourceIndex);
    }
    const auto& field = m_rowKey.isEmpty() ? m_columns.first().dataIndex : m_rowKey;
    return m_rows.at(sourceIndex).data.value(field).toString();
}

void AntTable::normalizeRadioSelection()
{
    if (m_rowSelection != Ant::TableSelectionMode::Radio)
    {
        return;
    }
    bool found = false;
    for (int i = 0; i < m_rows.size(); ++i)
    {
        if (!m_rows.at(i).selected)
        {
            continue;
        }
        if (found)
        {
            m_rows[i].selected = false;
        }
        found = true;
    }
}

void AntTable::selectRow(int index)
{
    const int sourceIndex = sourceRowIndex(index);
    if (sourceIndex < 0 || sourceIndex >= m_rows.size() || m_rows.at(sourceIndex).disabled)
    {
        return;
    }

    // Rows whose visuals may change: the clicked row plus the previously
    // selected/current rows, so the repaint can stay limited to those bands.
    int previousSelectedSource = -1;
    for (int i = 0; i < m_rows.size(); ++i)
    {
        if (m_rows.at(i).selected)
        {
            previousSelectedSource = i;
            break;
        }
    }
    const int previousCurrentSource = m_currentSourceRowIndex;

    bool changed = false;
    m_currentSourceRowIndex = sourceIndex;
    if (m_rowSelection != Ant::TableSelectionMode::Checkbox)
    {
        for (int i = 0; i < m_rows.size(); ++i)
        {
            const bool selected = (i == sourceIndex);
            if (m_rows.at(i).selected != selected)
            {
                m_rows[i].selected = selected;
                changed = true;
            }
        }
    }
    else if (!m_rows.at(sourceIndex).selected)
    {
        m_rows[sourceIndex].selected = true;
        changed = true;
    }

    if (previousSelectedSource >= 0 && previousSelectedSource != previousCurrentSource)
    {
        updateRow(displayRowIndex(previousSelectedSource));
    }
    updateRows(displayRowIndex(previousCurrentSource), index);
    if (changed)
    {
        if (m_rowSelection == Ant::TableSelectionMode::Checkbox)
        {
            const auto m = metrics();
            update(0, 0, m.selectionColWidth, m.headerHeight);
        }
        Q_EMIT selectionChanged(selectedRowKeys());
    }
}

int AntTable::currentRowIndex() const
{
    return displayRowIndex(m_currentSourceRowIndex);
}

QStringList AntTable::selectedRowKeys() const
{
    QStringList keys;
    // Preserve hidden selections in source order while any filter is active.
    if (!m_filters.isEmpty())
    {
        for (int i = 0; i < m_rows.size(); ++i)
            if (m_rows.at(i).selected)
                keys.append(keyForRow(i));
        return keys;
    }
    for (int displayIndex = 0; displayIndex < rowCount(); ++displayIndex)
    {
        const int sourceIndex = sourceRowIndex(displayIndex);
        if (sourceIndex >= 0 && sourceIndex < m_rows.size() && m_rows.at(sourceIndex).selected)
        {
            keys.append(keyForRow(sourceIndex));
        }
    }
    return keys;
}

void AntTable::setSelectedRowKeys(const QStringList& keys)
{
    // Record only requested keys. The first matching source row wins even if
    // a legacy first column contains duplicates and the table is sorted.
    QHash<QString, int> requested;
    for (const QString& key : keys)
    {
        requested.insert(key, -1);
    }
    for (int i = 0; i < m_rows.size() && !requested.isEmpty(); ++i)
    {
        auto it = requested.find(keyForRow(i));
        if (it != requested.end() && it.value() < 0)
        {
            it.value() = i;
        }
    }

    int first = -1;
    for (const QString& key : keys)
    {
        first = requested.value(key);
        if (first >= 0)
        {
            break;
        }
    }

    bool changed = false;
    for (int i = 0; i < m_rows.size(); ++i)
    {
        const bool selected = m_rowSelection == Ant::TableSelectionMode::Checkbox
            ? first >= 0 && requested.value(keyForRow(i), -1) == i : first == i;
        if (m_rows.at(i).selected != selected)
        {
            m_rows[i].selected = selected;
            changed = true;
        }
    }
    if (changed)
    {
        m_currentSourceRowIndex = first;
        update();
        Q_EMIT selectionChanged(selectedRowKeys());
    }
}

// ─── Events ───

bool AntTable::event(QEvent* event)
{
    if (event->type() == QEvent::Show || event->type() == QEvent::Hide)
        m_spinner.setRunning(m_loading && event->type() == QEvent::Show);
    if (event->type() == QEvent::ToolTip)
    {
        auto* helpEvent = static_cast<QHelpEvent*>(event);
        const int rowIndex = rowAtPos(helpEvent->pos());
        if (rowIndex >= 0)
        {
            const AntTableRow row = rowAt(rowIndex);
            if (!row.tooltip.isEmpty())
            {
                showRowToolTip(rowIndex, row.tooltip);
                event->accept();
                return true;
            }
        }

        hideRowToolTip();
        event->ignore();
        return true;
    }
    if (event->type() == QEvent::Hide || event->type() == QEvent::Resize)
    {
        hideRowToolTip();
    }
    return QWidget::event(event);
}

void AntTable::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntTable::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || m_loading)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    const QPoint pos = event->pos();

    // Pagination area
    if (isInPagination(pos))
    {
        const auto buttons = pageButtons();
        for (const auto& button : buttons)
        {
            if (button.rect.contains(pos))
            {
                setCurrentPage(button.page);
                break;
            }
        }
        event->accept();
        return;
    }

    // Header area
    if (isInHeader(pos))
    {
        // Select-all checkbox
        if (m_rowSelection == Ant::TableSelectionMode::Checkbox && isInSelectionColumn(pos))
        {
            toggleSelectAll();
            event->accept();
            return;
        }

        for (const auto& layout : columnLayout())
        {
            if (!layout.clip.contains(pos))
                continue;
            const auto col = m_columns.at(layout.index);
            if (layout.filter.contains(pos))
                showFilter(layout);
            else if (col.sorter)
            {
                const QString key = col.key.isEmpty() ? col.dataIndex : col.key;
                const auto next = m_sortColumn != key ? Ant::TableSortOrder::Ascending
                    : m_sortOrder == Ant::TableSortOrder::Ascending ? Ant::TableSortOrder::Descending
                                                                    : Ant::TableSortOrder::None;
                setSortOrder(key, next);
            }
            break;
        }
        event->accept();
        return;
    }

    // Body area
    const int rowIdx = rowAtPos(pos);
    if (rowIdx >= 0 && rowIdx < m_rows.size())
    {
        const AntTableRow clickedRow = rowAt(rowIdx);
        if (clickedRow.disabled)
        {
            event->accept();
            return;
        }

        // Selection column click
        if (m_rowSelection != Ant::TableSelectionMode::None && isInSelectionColumn(pos))
        {
            toggleRowSelection(rowIdx);
            event->accept();
            return;
        }

        if (m_hasDetails && pos.x() < prefixWidth())
        {
            setRowExpanded(rowIdx, !clickedRow.expanded);
            event->accept();
            return;
        }
        QPointer<AntTable> guard(this);
        const quint64 revision = m_orderRevision;
        for (const auto& layout : columnLayout())
        {
            if (layout.clip.contains(pos.x(), 0))
            {
                setCurrentCell(rowIdx, layout.index);
                if (!guard || revision != m_orderRevision)
                    return;
                break;
            }
        }

        // Row click
        if (m_rowSelection == Ant::TableSelectionMode::Checkbox)
        {
            const int previousCurrentDisplay = displayRowIndex(m_currentSourceRowIndex);
            m_currentSourceRowIndex = sourceRowIndex(rowIdx);
            updateRows(previousCurrentDisplay, rowIdx);
        }
        else
        {
            selectRow(rowIdx);
        }
        if (guard && revision == m_orderRevision)
            Q_EMIT rowClicked(rowIdx);
    }
    event->accept();
}

void AntTable::mouseMoveEvent(QMouseEvent* event)
{
    const int row = rowAtPos(event->pos());
    int header = -1;
    bool filter = false;
    if (!m_loading && isInHeader(event->pos()))
    {
        for (const auto& entry : columnLayout())
        {
            if (!entry.clip.contains(event->pos()))
                continue;
            filter = entry.filter.contains(event->pos());
            if (filter || m_columns.at(entry.index).sorter)
                header = entry.index;
            break;
        }
    }
    if (header != m_hoveredHeader || filter != m_hoveredFilter)
    {
        m_hoveredHeader = header;
        m_hoveredFilter = filter;
        setCursor(header < 0 ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update(0, 0, width(), metrics().headerHeight);
    }
    if (m_hoveredRow != row)
    {
        const int previousHoveredRow = m_hoveredRow;
        m_hoveredRow = row;
        updateRows(previousHoveredRow, m_hoveredRow);
        if (m_toolTipDisplayRow >= 0 && m_toolTipDisplayRow != row)
        {
            hideRowToolTip();
        }
    }
    QWidget::mouseMoveEvent(event);
}

void AntTable::leaveEvent(QEvent* event)
{
    if (m_hoveredHeader >= 0)
    {
        m_hoveredHeader = -1;
        m_hoveredFilter = false;
        unsetCursor();
        update(0, 0, width(), metrics().headerHeight);
    }
    if (m_hoveredRow != -1)
    {
        const int previousHoveredRow = m_hoveredRow;
        m_hoveredRow = -1;
        updateRow(previousHoveredRow);
    }
    hideRowToolTip();
    QWidget::leaveEvent(event);
}

void AntTable::wheelEvent(QWheelEvent* event)
{
    const auto pixels = event->pixelDelta();
    const auto angle = event->angleDelta();
    const bool shift = event->modifiers().testFlag(Qt::ShiftModifier);
    if (shift || qAbs(pixels.x()) > qAbs(pixels.y()) || (pixels.isNull() && qAbs(angle.x()) > qAbs(angle.y())))
    {
        const int px = shift && !pixels.x() ? pixels.y() : pixels.x();
        const int ticks = shift && !angle.x() ? angle.y() : angle.x();
        const int old = scrollX();
        setScrollX(int(std::clamp<qint64>(qint64(old) - (px ? px : ticks), 0, m_horizontal->maximum())));
        event->setAccepted(old != scrollX());
        return;
    }
    const TableMetrics m = metrics();
    const int maxScroll = maxScrollY();

    if (maxScroll <= 0)
    {
        // Let a parent scroll area handle the wheel when all rows fit.
        event->ignore();
        return;
    }

    const int delta = event->angleDelta().y();
    const int scrollStep = m.rowHeight * 3;
    const int previousScrollY = m_scrollY;
    const int pixelDelta = event->pixelDelta().y();
    if (delta == 0 && pixelDelta == 0)
    {
        event->ignore();
        return;
    }
    const int step = pixelDelta != 0 ? pixelDelta : (delta > 0 ? scrollStep : -scrollStep);
    m_scrollY = int(std::clamp<qint64>(qint64(m_scrollY) - step, 0, maxScroll));
    hideRowToolTip();

    // Bit-blit the still-valid body pixels and repaint only the exposed band
    // instead of repainting the whole table on every wheel tick.
    const int dy = m_scrollY - previousScrollY;
    const QRect body = tableBodyRect();
    if (dy == 0)
    {
        setProperty("antTableLastUpdateMode", QStringLiteral("none"));
        setProperty("antTableLastRowUpdateCount", 0);
    }
    else if (isVisible() && qAbs(dy) < body.height())
    {
        scroll(0, -dy, body);
        setProperty("antTableLastUpdateMode", QStringLiteral("scroll"));
        setProperty("antTableLastRowUpdateCount", 1);
    }
    else
    {
        update(body);
        setProperty("antTableLastUpdateMode", QStringLiteral("body"));
        setProperty("antTableLastRowUpdateCount", 1);
    }
    event->accept();
}

// ─── Private helpers ───

AntTable::TableMetrics AntTable::metrics() const
{
    TableMetrics m;
    const auto& token = antTheme->tokens();
    m.cellVPadding = m_size == Ant::Size::Large ? token.padding
        : m_size == Ant::Size::Small ? token.paddingXS : token.paddingSM;
    m.cellHPadding = m_size == Ant::Size::Large ? token.padding : token.paddingXS;
    m.fontSize = token.fontSize;
    m.fontSizeSM = token.fontSizeSM;
    m.rowHeight = qRound(token.fontSize * token.lineHeight) + 2 * m.cellVPadding + token.lineWidth;
    m.headerHeight = m.rowHeight;
    m.selectionColWidth = token.controlHeight;
    return m;
}

int AntTable::visibleColumnCount() const
{
    int count = 0;
    for (const auto& col : m_columns)
    {
        if (!col.hidden)
        {
            ++count;
        }
    }
    return count;
}

int AntTable::totalColumnsWidth() const
{
    int w = 0;
    for (const auto& col : m_columns)
    {
        if (!col.hidden)
        {
            w = qMin(QWIDGETSIZE_MAX, w + qBound(1, qMax(col.minWidth, col.width), QWIDGETSIZE_MAX));
        }
    }
    return w;
}

int AntTable::bodyHeight() const
{
    const bool hasPagination = totalPages() > 1;
    const int paginationH = hasPagination ? 48 : 0;
    return qMax(0, height() - metrics().headerHeight - paginationH
                    - (m_horizontal->maximum() ? m_horizontal->height() : 0));
}

int AntTable::visibleRowCount() const
{
    const int start = pageStartIndex();
    const int end = pageEndIndex();
    return qMax(0, end - start);
}

int AntTable::rowAtPos(const QPoint& pos) const
{
    const TableMetrics m = metrics();
    const int bodyTop = m.headerHeight;
    const int bodyBottom = bodyTop + bodyHeight();

    if (pos.y() < bodyTop || pos.y() >= bodyBottom)
    {
        return -1;
    }

    const qint64 relY = qint64(pos.y()) - bodyTop + m_scrollY;
    const int index = rowForOffset(relY);
    return index < pageEndIndex() && relY < rowOffset(index) + m.rowHeight ? index : -1;
}

QRect AntTable::tableBodyRect() const
{
    const TableMetrics m = metrics();
    return QRect(0, m.headerHeight, width(), qMax(0, bodyHeight()));
}

QRect AntTable::rowUpdateRect(int displayIndex) const
{
    const int start = pageStartIndex();
    const int end = pageEndIndex();
    if (displayIndex < start || displayIndex >= end)
    {
        return QRect();
    }

    const TableMetrics m = metrics();
    const qint64 rowTop = m.headerHeight + rowOffset(displayIndex) - m_scrollY;
    if (rowTop >= height() || rowTop + m.rowHeight <= m.headerHeight)
        return {};
    const QRect rowRect(0, int(rowTop), width(), m.rowHeight);
    return rowRect.intersected(tableBodyRect());
}

void AntTable::showRowToolTip(int displayIndex, const QString& text)
{
    if (!m_rowToolTip || !m_rowToolTipTarget)
    {
        return;
    }

    QRect targetRect = rowUpdateRect(displayIndex);
    if (!targetRect.isValid() || targetRect.isEmpty())
    {
        hideRowToolTip();
        return;
    }

    targetRect = targetRect.adjusted(8, 0, -8, 0);
    m_rowToolTipTarget->setGeometry(targetRect);
    m_rowToolTipTarget->show();
    m_rowToolTipTarget->raise();
    m_rowToolTip->setTitle(text);
    m_rowToolTip->showTooltip();
    m_toolTipDisplayRow = displayIndex;
}

void AntTable::hideRowToolTip()
{
    if (m_rowToolTip)
    {
        m_rowToolTip->hideTooltip();
    }
    if (m_rowToolTipTarget)
    {
        m_rowToolTipTarget->hide();
    }
    m_toolTipDisplayRow = -1;
}

void AntTable::updateRow(int displayIndex)
{
    const QRect dirtyRect = rowUpdateRect(displayIndex);
    const int dirtyCount = dirtyRect.isValid() ? 1 : 0;
    setProperty("antTableLastUpdateMode", dirtyCount > 0 ? QStringLiteral("row") : QStringLiteral("none"));
    setProperty("antTableLastRowUpdateCount", dirtyCount);
    if (dirtyRect.isValid())
    {
        update(dirtyRect);
    }
}

void AntTable::updateRows(int firstDisplayIndex, int secondDisplayIndex)
{
    int dirtyCount = 0;
    const QRect firstRect = rowUpdateRect(firstDisplayIndex);
    if (firstRect.isValid())
    {
        update(firstRect);
        ++dirtyCount;
    }

    if (secondDisplayIndex != firstDisplayIndex)
    {
        const QRect secondRect = rowUpdateRect(secondDisplayIndex);
        if (secondRect.isValid())
        {
            update(secondRect);
            ++dirtyCount;
        }
    }

    setProperty("antTableLastUpdateMode", dirtyCount > 0 ? QStringLiteral("row") : QStringLiteral("none"));
    setProperty("antTableLastRowUpdateCount", dirtyCount);
}

bool AntTable::isInSelectionColumn(const QPoint& pos) const
{
    if (m_rowSelection == Ant::TableSelectionMode::None)
    {
        return false;
    }
    return pos.x() >= 0 && pos.x() < metrics().selectionColWidth;
}

bool AntTable::isInHeader(const QPoint& pos) const
{
    return pos.y() >= 0 && pos.y() < metrics().headerHeight;
}

bool AntTable::isInPagination(const QPoint& pos) const
{
    const bool hasPagination = totalPages() > 1;
    if (!hasPagination)
    {
        return false;
    }
    const int paginationTop = height() - 48;
    return pos.y() >= paginationTop && pos.y() < height();
}

QVector<AntTable::PageButton> AntTable::pageButtons() const
{
    const int pages = totalPages();
    if (pages <= 1)
        return {};

    // Keep the first/last page and a moving window. Ellipses jump five pages.
    QVector<PageButton> buttons;
    const auto append = [&buttons](int page, bool jump = false) {
        buttons.append(PageButton{QRect(), page, jump});
    };
    if (pages <= 7)
    {
        for (int page = 1; page <= pages; ++page)
            append(page);
    }
    else
    {
        append(1);
        const int first = m_currentPage <= 4 ? 2 : qMin(m_currentPage - 1, pages - 4);
        const int last = m_currentPage >= pages - 3 ? pages - 1 : qMax(m_currentPage + 1, 5);
        if (first > 2)
            append(qMax(2, m_currentPage - 5), true);
        for (int page = first; page <= last; ++page)
            append(page);
        if (last < pages - 1)
            append(m_currentPage + qMin(5, pages - 1 - m_currentPage), true);
        append(pages);
    }

    const int count = buttons.size();
    const int gap = 4;
    const int available = qMax(count, width() - 32 - (count - 1) * gap);
    QFont f = font();
    f.setPixelSize(metrics().fontSizeSM);
    const int labelWidth = QFontMetrics(f).horizontalAdvance(QString::number(pages));
    const int buttonWidth = qMin(available / count, qMax(32, labelWidth + 12));
    int x = width() - 16 - count * (buttonWidth + gap) + gap;
    for (auto& button : buttons)
    {
        button.rect = QRect(x, height() - 40, buttonWidth, 32);
        x += buttonWidth + gap;
    }
    return buttons;
}

int AntTable::pageStartIndex() const
{
    return (m_currentPage - 1) * m_pageSize;
}

int AntTable::pageEndIndex() const
{
    const int start = pageStartIndex();
    return start + qMin(m_pageSize, rowCount() - start);
}

bool AntTable::rebuildDisplayOrder()
{
    // Page changes can synchronously replace the data or delete the table.
    // The caller must abandon the old display indices after such a callback.
    const quint64 revision = ++m_orderRevision;
    QPointer<AntTable> guard(this);
    m_displayOrder.clear();
    m_displayOrder.reserve(m_rows.size());
    QVector<QPair<QString, QStringList>> filters;
    for (const auto& col : std::as_const(m_columns))
    {
        const auto values = columnFilter(col.key.isEmpty() ? col.dataIndex : col.key);
        if (!values.isEmpty())
            filters.append(qMakePair(col.dataIndex, values));
    }
    for (int i = 0; i < m_rows.size(); ++i)
    {
        const auto& data = m_rows.at(i).data;
        if (std::all_of(filters.cbegin(), filters.cend(), [&data](const auto& f) {
                return f.second.contains(data.value(f.first).toString());
            }))
            m_displayOrder.append(i);
    }

    m_hoveredRow = -1;
    m_hoveredHeader = -1;
    m_hoveredFilter = false;
    unsetCursor();
    hideRowToolTip();
    const QString dataIndex = sortDataIndex();
    if (m_sortOrder != Ant::TableSortOrder::None && !dataIndex.isEmpty())
        sortRows(dataIndex);
    rebuildExpansion();
    setCurrentPage(m_currentPage);
    if (!guard || revision != m_orderRevision)
        return false;
    updateScrollRange();
    AntItemAccessibility::reset(this);
    return guard && revision == m_orderRevision;
}

void AntTable::sortRows(const QString& dataIndex)
{
    // Extract each key once. Reading a QVariant from the row map and parsing
    // the number inside the comparator makes large sorts unnecessarily costly.
    struct SortKey
    {
        enum Kind { Numeric, Text, Empty };
        int source;
        Kind kind;
        double number;
        QString text;
    };
    QVector<SortKey> keys;
    keys.reserve(rowCount());
    for (int source : std::as_const(m_displayOrder))
    {
        const auto value = m_rows.at(source).data.value(dataIndex);
        if (value.isNull() || !value.isValid())
        {
            keys.append({source, SortKey::Empty, 0, {}});
            continue;
        }
        bool numeric = false;
        const double number = value.toDouble(&numeric);
        if (numeric && !std::isnan(number))
            keys.append({source, SortKey::Numeric, number, {}});
        else
            keys.append({source, SortKey::Text, 0, value.toString()});
    }
    const bool desc = m_sortOrder == Ant::TableSortOrder::Descending;
    std::stable_sort(keys.begin(), keys.end(), [desc](const SortKey& a, const SortKey& b) {
        if (a.kind == SortKey::Empty || b.kind == SortKey::Empty)
            return a.kind != SortKey::Empty;
        if (a.kind != b.kind)
            return desc ? a.kind > b.kind : a.kind < b.kind;
        if (a.kind == SortKey::Numeric)
            return desc ? a.number > b.number : a.number < b.number;
        const int order = QString::localeAwareCompare(a.text, b.text);
        return desc ? order > 0 : order < 0;
    });
    for (int i = 0; i < keys.size(); ++i)
        m_displayOrder[i] = keys.at(i).source;
}

int AntTable::sourceRowIndex(int displayIndex) const
{
    if (displayIndex < 0 || displayIndex >= m_displayOrder.size())
    {
        return -1;
    }
    return m_displayOrder.at(displayIndex);
}

int AntTable::displayRowIndex(int sourceIndex) const
{
    if (sourceIndex < 0)
    {
        return -1;
    }
    for (int displayIndex = 0; displayIndex < m_displayOrder.size(); ++displayIndex)
    {
        if (m_displayOrder.at(displayIndex) == sourceIndex)
        {
            return displayIndex;
        }
    }
    return -1;
}

QString AntTable::sortDataIndex() const
{
    for (const auto& col : m_columns)
    {
        if ((col.key.isEmpty() ? col.dataIndex : col.key) == m_sortColumn)
        {
            return col.dataIndex;
        }
    }
    return {};
}

AntTable::PageSelection AntTable::pageSelection() const
{
    const int start = pageStartIndex();
    const int end = pageEndIndex();
    int enabled = 0;
    int selected = 0;
    int disabledSelected = 0;
    for (int i = start; i < end; ++i)
    {
        const auto& row = m_rows.at(sourceRowIndex(i));
        if (row.disabled)
        {
            disabledSelected += row.selected;
        }
        else
        {
            ++enabled;
            selected += row.selected;
            if (selected > 0 && selected < enabled)
            {
                return {true, Qt::PartiallyChecked};
            }
        }
    }
    // On a disabled page show its existing selection, without enabling edits.
    const int count = enabled ? enabled : end - start;
    const int checked = enabled ? selected : disabledSelected;
    return {enabled > 0, checked == 0 ? Qt::Unchecked : checked == count ? Qt::Checked : Qt::PartiallyChecked};
}

void AntTable::toggleSelectAll()
{
    const auto selection = pageSelection();
    if (!selection.enabled)
    {
        return;
    }
    const bool selectAll = selection.state != Qt::Checked;
    const int start = pageStartIndex();
    const int end = pageEndIndex();
    int firstSelectedSource = -1;
    for (int i = start; i < end; ++i)
    {
        const int sourceIndex = sourceRowIndex(i);
        if (sourceIndex >= 0 && sourceIndex < m_rows.size() && !m_rows.at(sourceIndex).disabled)
        {
            m_rows[sourceIndex].selected = selectAll;
            if (selectAll && firstSelectedSource < 0)
            {
                firstSelectedSource = sourceIndex;
            }
        }
    }
    if (selectAll)
    {
        m_currentSourceRowIndex = firstSelectedSource;
    }
    else if (displayRowIndex(m_currentSourceRowIndex) >= start && displayRowIndex(m_currentSourceRowIndex) < end)
    {
        m_currentSourceRowIndex = -1;
    }
    update();
    Q_EMIT selectionChanged(selectedRowKeys());
}

void AntTable::toggleRowSelection(int index)
{
    const int sourceIndex = sourceRowIndex(index);
    if (sourceIndex < 0 || sourceIndex >= m_rows.size() || m_rows.at(sourceIndex).disabled)
    {
        return;
    }

    if (m_rowSelection == Ant::TableSelectionMode::Radio)
    {
        selectRow(index);
        return;
    }
    m_rows[sourceIndex].selected = !m_rows.at(sourceIndex).selected;
    m_currentSourceRowIndex = sourceIndex;
    updateRow(index);
    const auto m = metrics();
    update(0, 0, m.selectionColWidth, m.headerHeight);
    Q_EMIT selectionChanged(selectedRowKeys());
}

int AntTable::sourceRowCount() const { return m_rows.size(); }
QStringList AntTable::columnFilter(const QString& key) const { return m_filters.value(key); }

void AntTable::setColumnFilter(const QString& key, const QStringList& values)
{
    for (const auto& col : std::as_const(m_columns))
    {
        if ((col.key.isEmpty() ? col.dataIndex : col.key) != key)
            continue;
        QStringList valid;
        for (const QString& option : col.filters)
            if (values.contains(option) && !valid.contains(option))
                valid.append(option);
        if (columnFilter(key) == valid || (!values.isEmpty() && valid.isEmpty()))
            return;
        if (valid.isEmpty())
            m_filters.remove(key);
        else
            m_filters.insert(key, valid);
        applyFilters();
        return;
    }
}

void AntTable::clearFilters()
{
    if (m_filters.isEmpty())
        return;
    m_filters.clear();
    applyFilters();
}

void AntTable::applyFilters()
{
    const bool resetPage = m_currentPage != 1;
    m_currentPage = 1;
    m_scrollY = 0;
    if (!rebuildDisplayOrder())
        return;
    updateGeometry();
    update();
    QPointer<AntTable> guard(this);
    const quint64 revision = m_orderRevision;
    if (resetPage)
        Q_EMIT pageChanged(m_currentPage);
    if (!guard || revision != m_orderRevision)
        return;
    Q_EMIT filtersChanged();
    if (guard && revision == m_orderRevision)
        Q_EMIT rowsChanged();
}

void AntTable::showFilter(const ColumnLayout& column)
{
    if (m_filterPopup)
        m_filterPopup->close();
    const auto col = m_columns.at(column.index);
    if (col.filters.isEmpty())
        return;
    const auto& token = antTheme->tokens();
    const QString key = col.key.isEmpty() ? col.dataIndex : col.key;
    auto* popup = new FilterPopup(this);
    m_filterPopup = popup;
    popup->setObjectName(QStringLiteral("AntTableFilterPopup"));
    auto* layout = new QVBoxLayout(popup);
    const int inset = token.paddingXS + FilterPopup::Margin;
    layout->setContentsMargins(inset, inset, inset, inset);
    layout->setSpacing(token.paddingXS);
    auto* options = new AntWidget(popup);
    auto* list = new QVBoxLayout(options);
    list->setContentsMargins(0, 0, 0, 0);
    list->setSpacing(token.paddingXS);
    QVector<AntCheckBox*> checks;
    for (const auto& value : col.filters)
    {
        auto* check = new AntCheckBox(value, options);
        check->setChecked(columnFilter(key).contains(value));
        list->addWidget(check);
        checks.append(check);
    }
    auto* scroll = new AntScrollArea(popup);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(options);
    options->setAutoFillBackground(false);
    scroll->setFixedSize(qBound(144, options->sizeHint().width() + token.padding, 320),
                         qMin(264, options->sizeHint().height()));
    layout->addWidget(scroll);
    auto* buttons = new QHBoxLayout;
    auto* reset = new AntButton(antLocale->text(QStringLiteral("Table.filterReset")), popup);
    reset->setObjectName(QStringLiteral("AntTableFilterReset"));
    reset->setButtonType(Ant::ButtonType::Link);
    reset->setSize(Ant::Size::Small);
    auto* apply = new AntButton(antLocale->text(QStringLiteral("Table.filterApply")), popup);
    apply->setObjectName(QStringLiteral("AntTableFilterApply"));
    apply->setSize(Ant::Size::Small);
    apply->setButtonType(Ant::ButtonType::Primary);
    buttons->addWidget(reset);
    buttons->addStretch();
    buttons->addWidget(apply);
    layout->addLayout(buttons);
    connect(reset, &AntButton::clicked, popup, [checks]() {
        for (auto* check : checks)
            check->setChecked(false);
    });
    connect(apply, &AntButton::clicked, popup, [this, popup, key, checks]() {
        QStringList chosen;
        for (auto* check : checks)
            if (check->isChecked())
                chosen.append(check->text());
        popup->close();
        setColumnFilter(key, chosen);
    });
    auto* confirm = new QShortcut(QKeySequence(Qt::Key_Return), popup);
    connect(confirm, &QShortcut::activated, apply, &AntButton::click);
    auto* cancel = new QShortcut(QKeySequence(Qt::Key_Escape), popup);
    connect(cancel, &QShortcut::activated, popup, &QWidget::close);
    popup->adjustSize();
    const int gap = token.paddingXXS;
    const QRect header = column.clip.isEmpty() ? rect().intersected(column.rect) : column.clip;
    QPoint anchor = mapToGlobal(QPoint(header.right() + 1 - popup->width() + FilterPopup::Margin,
                                       metrics().headerHeight + gap - FilterPopup::Margin));
    if (auto* monitor = screen())
    {
        const QRect bounds = monitor->availableGeometry();
        anchor.setX(qBound(bounds.left(), anchor.x(), qMax(bounds.left(), bounds.right() + 1 - popup->width())));
        if (anchor.y() + popup->height() > bounds.bottom() + 1)
            anchor.setY(qMax(bounds.top(), mapToGlobal(QPoint()).y() + FilterPopup::Margin - gap - popup->height()));
    }
    popup->move(anchor);
    popup->show();
    checks.first()->setFocus(Qt::PopupFocusReason);
}

int AntTable::prefixWidth() const
{
    return (int(m_rowSelection != Ant::TableSelectionMode::None) + int(m_hasDetails)) * metrics().selectionColWidth;
}

int AntTable::scrollX() const { return m_horizontal->value(); }
void AntTable::setScrollX(int offset) { m_horizontal->setValue(offset); }

void AntTable::updateScrollRange()
{
    const auto& token = antTheme->tokens();
    const int barHeight = token.paddingXS;
    const int total = prefixWidth() + totalColumnsWidth();
    m_horizontal->setRange(0, qMax(0, total - width()));
    m_horizontal->setPageStep(qMax(1, width() - prefixWidth()));
    m_horizontal->setSingleStep(token.controlHeight);
    m_horizontal->setGeometry(0, height() - barHeight - (totalPages() > 1 ? 48 : 0), width(), barHeight);
    m_horizontal->setVisible(m_horizontal->maximum() > 0);
    m_scrollY = qBound(0, m_scrollY, maxScrollY());
}

void AntTable::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateScrollRange();
    hideRowToolTip();
}

QVector<AntTable::ColumnLayout> AntTable::columnLayout() const
{
    const int prefix = prefixWidth();
    const int header = metrics().headerHeight;
    const int total = totalColumnsWidth();
    const auto widthOf = [](const AntTableColumn& c) {
        return qBound(1, qMax(c.minWidth, c.width), QWIDGETSIZE_MAX);
    };
    int fixedWidth = 0;
    for (const auto& col : m_columns)
        if (col.fixed && !col.hidden)
            fixedWidth = qMin(QWIDGETSIZE_MAX, fixedWidth + widthOf(col));
    // On very narrow hosts keep every column reachable by scrolling.
    const bool pin = fixedWidth + prefix + antTheme->tokens().controlHeight <= width();
    if (!pin)
        fixedWidth = 0;
    QVector<ColumnLayout> result;
    int x = prefix;
    const int count = visibleColumnCount();
    for (bool pinned : {true, false})
    {
        const int start = pinned ? prefix : prefix + fixedWidth;
        const QRect viewport(start, 0, qMax(0, width() - start), header);
        if (!pinned)
            x -= scrollX();
        for (int i = 0; i < m_columns.size(); ++i)
        {
            const auto& col = m_columns.at(i);
            if (col.hidden || (pin && col.fixed) != pinned)
                continue;
            const int extra = result.size() + 1 == count ? qMax(0, width() - prefix - total) : 0;
            const QRect cell(x, 0, widthOf(col) + extra, header);
            const int filterWidth = col.filters.isEmpty() ? 0 : qMin(cell.width(), antTheme->tokens().controlHeightSM);
            result.append({i, cell, cell.intersected(viewport),
                           QRect(cell.right() + 1 - filterWidth, 0, filterWidth, header)});
            x = qMin(QWIDGETSIZE_MAX, x + cell.width());
        }
    }
    return result;
}

void AntTable::rebuildExpansion()
{
    m_expandedRows.clear();
    m_hasDetails = false;
    for (int i = 0; i < rowCount(); ++i)
    {
        const auto& row = m_rows.at(sourceRowIndex(i));
        if (!row.expandedText.isEmpty())
        {
            m_hasDetails = true;
            if (row.expanded)
                m_expandedRows.append(i);
        }
    }
}

bool AntTable::isRowExpanded(int row) const
{
    const int source = sourceRowIndex(row);
    return source >= 0 && m_rows.at(source).expanded && !m_rows.at(source).expandedText.isEmpty();
}

void AntTable::setRowExpanded(int row, bool expanded)
{
    const int source = sourceRowIndex(row);
    if (source < 0 || m_rows.at(source).expandedText.isEmpty() || isRowExpanded(row) == expanded)
        return;
    m_rows[source].expanded = expanded;
    rebuildExpansion();
    hideRowToolTip();
    m_hoveredRow = -1;
    updateScrollRange();
    updateGeometry();
    update();
    Q_EMIT rowExpanded(row, expanded);
}

qint64 AntTable::rowOffset(int row) const
{
    const int start = pageStartIndex();
    const auto first = std::lower_bound(m_expandedRows.cbegin(), m_expandedRows.cend(), start);
    const auto last = std::lower_bound(first, m_expandedRows.cend(), row);
    return (qint64(row) - start + (last - first)) * metrics().rowHeight;
}

int AntTable::rowForOffset(qint64 offset) const
{
    int lo = pageStartIndex(), hi = pageEndIndex();
    if (m_expandedRows.isEmpty())
        return lo + int(std::clamp<qint64>(offset / metrics().rowHeight, 0, hi - lo));
    while (lo < hi)
    {
        const int mid = lo + (hi - lo) / 2;
        if (rowOffset(mid + 1) <= offset)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

int AntTable::maxScrollY() const
{
    return int(std::clamp<qint64>(rowOffset(pageEndIndex()) - bodyHeight(), 0, std::numeric_limits<int>::max()));
}

QRect AntTable::cellRect(int row, int column) const
{
    const QRect band = rowUpdateRect(row);
    for (const auto& entry : columnLayout())
        if (entry.index == column && !entry.clip.isEmpty() && !band.isEmpty())
            return QRect(entry.clip.x(), band.y(), entry.clip.width(), band.height());
    return {};
}

int AntTable::currentColumnIndex() const { return m_currentColumn; }

void AntTable::ensureCellVisible(int row, int column)
{
    const qint64 y = rowOffset(row);
    const int h = metrics().rowHeight;
    const qint64 target = qMax(y + qMin(h, bodyHeight()) - bodyHeight(), qMin(y, qint64(m_scrollY)));
    m_scrollY = int(std::clamp<qint64>(target, 0, maxScrollY()));
    const auto columns = columnLayout();
    int left = prefixWidth();
    for (const auto& entry : columns)
    {
        if (entry.index == column)
        {
            if (entry.rect.left() < left || entry.rect.width() >= width() - left)
                setScrollX(scrollX() + entry.rect.left() - left);
            else if (entry.rect.right() >= width())
                setScrollX(scrollX() + entry.rect.right() + 1 - width());
            break;
        }
        if (m_columns.at(entry.index).fixed && entry.rect.x() == left)
            left += entry.rect.width();
    }
}

void AntTable::setCurrentCell(int row, int column)
{
    const int source = sourceRowIndex(row);
    if (source < 0 || m_rows.at(source).disabled || column < 0 || column >= columnCount()
        || m_columns.at(column).hidden)
        return;
    const bool changed = m_currentSourceRowIndex != source || m_currentColumn != column;
    m_currentSourceRowIndex = source;
    m_currentColumn = column;
    QPointer<AntTable> guard(this);
    const quint64 revision = m_orderRevision;
    setCurrentPage(1 + row / m_pageSize);
    if (!guard || revision != m_orderRevision || row < pageStartIndex() || row >= pageEndIndex())
        return;
    ensureCellVisible(row, column);
    hideRowToolTip();
    update();
    if (changed)
        Q_EMIT currentCellChanged(row, column);
}

void AntTable::keyPressEvent(QKeyEvent* event)
{
    const auto columns = columnLayout();
    if (m_loading || columns.isEmpty())
        return QWidget::keyPressEvent(event);
    int pos = 0;
    for (int i = 0; i < columns.size(); ++i)
        if (columns.at(i).index == m_currentColumn)
            pos = i;
    if (event->key() == Qt::Key_Down && (event->modifiers() & Qt::AltModifier))
    {
        if (!columns.at(pos).filter.isEmpty())
            return showFilter(columns.at(pos));
        for (const auto& entry : columns)
            if (!entry.filter.isEmpty())
                return showFilter(entry);
    }
    if (!rowCount())
        return QWidget::keyPressEvent(event);
    int row = currentRowIndex();
    const bool active = row >= pageStartIndex() && row < pageEndIndex();
    if (!active)
        row = pageStartIndex();
    int step = 1;
    switch (event->key())
    {
    case Qt::Key_Up:
        step = -1;
        row = active ? row - 1 : pageEndIndex() - 1;
        break;
    case Qt::Key_Down:
        row += int(active);
        break;
    case Qt::Key_Left: pos = qMax(0, pos - 1); break;
    case Qt::Key_Right: pos = qMin(int(columns.size()) - 1, pos + 1); break;
    case Qt::Key_Home: row = 0; break;
    case Qt::Key_End: row = rowCount() - 1; step = -1; break;
    case Qt::Key_PageUp: row = qMax(0, row - m_pageSize); step = -1; break;
    case Qt::Key_PageDown: row += qMin(rowCount() - 1 - row, m_pageSize); break;
    case Qt::Key_Space:
        if (active && m_rowSelection != Ant::TableSelectionMode::None)
            toggleRowSelection(row);
        return;
    case Qt::Key_Enter:
    case Qt::Key_Return:
        if (active && !rowAt(row).disabled)
        {
            if (!rowAt(row).expandedText.isEmpty())
                setRowExpanded(row, !isRowExpanded(row));
            else
                Q_EMIT rowClicked(row);
        }
        return;
    default: return QWidget::keyPressEvent(event);
    }
    while (row >= 0 && row < rowCount() && m_rows.at(sourceRowIndex(row)).disabled)
        row += step;
    setCurrentCell(row, columns.at(pos).index);
}
