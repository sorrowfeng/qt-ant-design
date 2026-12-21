#pragma once

#include "core/QtAntDesignExport.h"

#include <QMap>
#include <QPointer>
#include "core/AntSpinner.h"
#include <QRect>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <functional>

#include "core/AntTypes.h"

class AntScrollBar;
class AntToolTip;
class QEvent;
class QMouseEvent;
class QWheelEvent;
struct AntTableRow;

struct AntTableColumn
{
    QString title;
    QString dataIndex;
    QString key;
    int width = 120;
    int minWidth = 50;
    Ant::TableColumnAlign align = Ant::TableColumnAlign::Left;
    bool fixed = false;
    bool sorter = false;
    QStringList filters;
    bool hidden = false;
    bool strong = false;
    // Share the spare width between flexible columns. Zero keeps a fixed width.
    int stretch = 0;
    // The table owns the returned child and creates it only for visible cells.
    // The index is in filtered/sorted order. Persist edits in the row model.
    std::function<QWidget*(QWidget*, int, const AntTableRow&)> cellWidgetFactory;
};

struct AntTableRow
{
    QMap<QString, QVariant> data;
    QString tooltip;
    bool selected = false;
    bool expanded = false;
    bool disabled = false;
    QString expandedText; // Optional detail band, shown when expanded is true.
};

class QT_ANT_DESIGN_EXPORT AntTable : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(bool bordered READ isBordered WRITE setBordered NOTIFY borderedChanged)
    Q_PROPERTY(Ant::Size size READ size WRITE setSize NOTIFY sizeChanged)
    Q_PROPERTY(Ant::Size tableSize READ tableSize WRITE setTableSize NOTIFY tableSizeChanged)
    Q_PROPERTY(bool loading READ isLoading WRITE setLoading NOTIFY loadingChanged)
    Q_PROPERTY(Ant::TableSelectionMode rowSelection READ rowSelection WRITE setRowSelection NOTIFY rowSelectionChanged)
    Q_PROPERTY(QString rowKey READ rowKey WRITE setRowKey NOTIFY rowKeyChanged)
    Q_PROPERTY(int currentPage READ currentPage WRITE setCurrentPage NOTIFY pageChanged)
    Q_PROPERTY(int pageSize READ pageSize WRITE setPageSize NOTIFY pageSizeChanged)
    Q_PROPERTY(int rowHeight READ rowHeight WRITE setRowHeight NOTIFY rowHeightChanged)
    Q_PROPERTY(Qt::ScrollBarPolicy verticalScrollBarPolicy READ verticalScrollBarPolicy WRITE setVerticalScrollBarPolicy NOTIFY verticalScrollBarPolicyChanged)

public:
    explicit AntTable(QWidget* parent = nullptr);

    // Column management
    void addColumn(const AntTableColumn& column);
    void removeColumn(const QString& key);
    void setColumns(const QVector<AntTableColumn>& columns);
    QVector<AntTableColumn> columns() const;
    int columnCount() const;
    AntTableColumn columnAt(int index) const;
    QStringList headerLabels() const;

    // Row management
    void addRow(const AntTableRow& row);
    void removeRow(int index);
    void setRows(const QVector<AntTableRow>& rows);
    void clearRows();
    int rowCount() const;
    AntTableRow rowAt(int index) const;
    QVector<AntTableRow> rows() const;
    QVariant cellData(int row, const QString& dataIndex) const;
    void setData(int row, const QString& dataIndex, const QVariant& value);
    // Borrowed pointer, available after layout for visible custom cells only.
    QWidget* cellWidget(int row, int column) const;

    // Properties
    bool isBordered() const;
    void setBordered(bool bordered);
    // Zero uses the theme's default height. The header always follows size().
    int rowHeight() const;
    void setRowHeight(int height);
    Qt::ScrollBarPolicy verticalScrollBarPolicy() const;
    void setVerticalScrollBarPolicy(Qt::ScrollBarPolicy policy);

    Ant::Size size() const;
    void setSize(Ant::Size size);
    // Legacy alias - prefer size()/setSize().
    Ant::Size tableSize() const { return size(); }
    void setTableSize(Ant::Size size) { setSize(size); }

    bool isLoading() const;
    void setLoading(bool loading);

    Ant::TableSelectionMode rowSelection() const;
    void setRowSelection(Ant::TableSelectionMode mode);

    // Sorting
    QString currentSortColumn() const;
    Ant::TableSortOrder sortOrder() const;
    void setSortOrder(const QString& columnKey, Ant::TableSortOrder order);

    // Filter values are ORed within a column and ANDed between columns.
    // Row indices refer to the current filtered and sorted order.
    QStringList columnFilter(const QString& key) const;
    void setColumnFilter(const QString& key, const QStringList& values);
    void clearFilters();
    int sourceRowCount() const;
    void setRowExpanded(int row, bool expanded);
    bool isRowExpanded(int row) const;
    int scrollX() const;
    int heightForWidth(int width) const override;
    void setScrollX(int offset);
    QRect cellRect(int row, int column) const;
    int currentColumnIndex() const;
    void setCurrentCell(int row, int column);

    // Pagination
    int currentPage() const;
    void setCurrentPage(int page);

    int pageSize() const;
    void setPageSize(int size);

    int totalPages() const;

    // Selection helpers
    // A unique data field, independent of visible columns. Empty retains the
    // legacy first-column key (row index when there are no columns).
    QString rowKey() const;
    void setRowKey(const QString& dataIndex);
    void selectRow(int index);
    int currentRowIndex() const;
    QStringList selectedRowKeys() const;
    // Replace selection across all loaded pages. Unmatched keys are ignored.
    // Single selection uses the first matching key in the supplied list.
    void setSelectedRowKeys(const QStringList& keys);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    // Layout accessors (for style drawing)
    int scrollY() const;
    int hoveredRow() const;

Q_SIGNALS:
    void rowClicked(int index);
    void selectionChanged(const QStringList& keys);
    void sortChanged(const QString& key, Ant::TableSortOrder order);
    void pageChanged(int page);
    void pageSizeChanged(int size);
    void rowHeightChanged(int height);
    void verticalScrollBarPolicyChanged(Qt::ScrollBarPolicy policy);
    void borderedChanged(bool bordered);
    void sizeChanged(Ant::Size size);
    void tableSizeChanged(Ant::Size size);
    void loadingChanged(bool loading);
    void rowSelectionChanged(Ant::TableSelectionMode mode);
    void rowKeyChanged(const QString& dataIndex);
    void filtersChanged();
    void rowExpanded(int row, bool expanded);
    void currentCellChanged(int row, int column);
    void columnsChanged();
    void rowsChanged();
    void cellDataChanged(int row, const QString& dataIndex, const QVariant& value);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    friend class AntTableStyle;
    friend class AntAccessibleTable;

    struct ColumnLayout
    {
        int index;
        QRect rect;
        QRect clip;
        QRect filter;
    };
    QVector<ColumnLayout> columnLayout() const;
    void showFilter(const ColumnLayout& column);
    void applyFilters();
    int prefixWidth() const;
    void updateScrollRange();
    void scheduleCellLayout();
    void layoutCellWidgets();
    void clearCellWidgets();
    void updateHover(const QPoint& pos);
    void rebuildExpansion();
    int rowForOffset(qint64 offset) const;
    void sortRows(const QString& dataIndex);
    qint64 rowOffset(int row) const;
    int maxScrollY() const;
    void ensureCellVisible(int row, int column);

    struct PageSelection
    {
        bool enabled;
        Qt::CheckState state;
    };

    struct TableMetrics
    {
        int headerHeight = 40;
        int rowHeight = 48;
        int selectionColWidth = 48;
        int cellHPadding = 12;
        int cellVPadding = 12;
        int fontSize = 14;
        int fontSizeSM = 12;
    };

    TableMetrics metrics() const;
    int visibleColumnCount() const;
    int totalColumnsWidth() const;
    int bodyHeight() const;
    int visibleRowCount() const;
    int rowAtPos(const QPoint& pos) const;
    QRect tableBodyRect() const;
    QRect rowUpdateRect(int displayIndex) const;
    void showRowToolTip(int displayIndex, const QString& text);
    void hideRowToolTip();
    void updateRow(int displayIndex);
    void updateRows(int firstDisplayIndex, int secondDisplayIndex);
    bool isInSelectionColumn(const QPoint& pos) const;
    bool isInHeader(const QPoint& pos) const;
    bool isInPagination(const QPoint& pos) const;
    struct PageButton
    {
        QRect rect;
        int page;
        bool jump;
    };
    QVector<PageButton> pageButtons() const;
    int pageStartIndex() const;
    int pageEndIndex() const;
    QString keyForRow(int sourceIndex) const;
    void normalizeRadioSelection();
    PageSelection pageSelection() const;
    void toggleSelectAll();
    void toggleRowSelection(int index);
    bool rebuildDisplayOrder();
    int sourceRowIndex(int displayIndex) const;
    int displayRowIndex(int sourceIndex) const;
    QString sortDataIndex() const;

    QVector<AntTableColumn> m_columns;
    QVector<AntTableRow> m_rows;
    QVector<int> m_displayOrder;
    quint64 m_orderRevision = 0;
    int m_hoveredHeader = -1;
    bool m_hoveredFilter = false;

    bool m_bordered = false;
    Ant::Size m_size = Ant::Size::Large;
    bool m_loading = false;
    Ant::TableSelectionMode m_rowSelection = Ant::TableSelectionMode::None;
    QString m_rowKey;

    QString m_sortColumn;
    Ant::TableSortOrder m_sortOrder = Ant::TableSortOrder::None;

    int m_currentPage = 1;
    int m_pageSize = 10;
    int m_scrollY = 0;

    int m_currentSourceRowIndex = -1;
    int m_hoveredRow = -1;
    int m_currentColumn = -1;
    QMap<QString, QStringList> m_filters;
    QVector<int> m_expandedRows;
    bool m_hasDetails = false;
    AntScrollBar* m_horizontal = nullptr;
    AntScrollBar* m_vertical = nullptr;
    Qt::ScrollBarPolicy m_verticalPolicy = Qt::ScrollBarAlwaysOff;
    int m_rowHeight = 0;
    bool m_layoutScheduled = false;
    quint64 m_cellRevision = 0;
    using CellKey = QPair<int, int>;
    QMap<CellKey, QPointer<QWidget>> m_cellWidgets;
    QPointer<QWidget> m_filterPopup;
    AntSpinner m_spinner;
    QWidget* m_rowToolTipTarget = nullptr;
    AntToolTip* m_rowToolTip = nullptr;
    int m_toolTipDisplayRow = -1;
};
