#include "AntCalendar.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QTableView>
#include <QVBoxLayout>

#include "../styles/AntCalendarStyle.h"
#include "AntButton.h"
#include "AntSpace.h"
#include "AntSelect.h"
#include "core/AntTheme.h"

// ---- CalendarModel ----

class CalendarModel : public QAbstractTableModel
{
public:
    enum Roles { DateRole = Qt::UserRole + 1, IsTodayRole, IsAdjacentRole, IsDisabledRole };

    CalendarModel(QObject* parent = nullptr) : QAbstractTableModel(parent) {}

    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : m_rowCount; }
    int columnCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : m_colCount; }

    QVariant data(const QModelIndex& index, int role) const override
    {
        if (!index.isValid()) return {};
        int i = index.row() * m_colCount + index.column();
        if (i < 0 || i >= m_items.size()) return {};

        const Item& item = m_items[i];
        if (role == Qt::DisplayRole) return item.text;
        if (role == DateRole) return item.date;
        if (role == IsTodayRole) return item.isToday;
        if (role == IsAdjacentRole) return item.isAdjacent;
        if (role == IsDisabledRole) return item.isDisabled;
        return {};
    }

    Qt::ItemFlags flags(const QModelIndex& index) const override
    {
        if (index.data(IsDisabledRole).toBool())
            return Qt::NoItemFlags;
        return QAbstractTableModel::flags(index);
    }

    struct Item
    {
        QString text;
        QDate date;
        bool isToday = false;
        bool isAdjacent = false;
        bool isDisabled = false;
    };

    void buildDayMode(int year, int month,
                      const QDate& selected, const QDate& today,
                      const QDate& minDate, const QDate& maxDate)
    {
        beginResetModel();
        m_rowCount = 6; m_colCount = 7;
        m_items.clear();
        m_items.reserve(42);

        QDate firstOfMonth(year, month, 1);
        int startDow = firstOfMonth.dayOfWeek() % 7; // 0=Sun

        QDate cur = firstOfMonth.addDays(-startDow);
        for (int i = 0; i < 42; ++i)
        {
            Item item;
            item.text = cur.toString(QStringLiteral("dd"));
            item.date = cur;
            item.isToday = (cur == today);
            item.isAdjacent = (cur.month() != month);
            item.isDisabled = (minDate.isValid() && cur < minDate) || (maxDate.isValid() && cur > maxDate);
            m_items.append(item);
            cur = cur.addDays(1);
        }

        m_firstIndex = startDow; // index of day 1
        endResetModel();
    }

    void buildMonthMode(int year, const QDate& today, const QDate& minDate, const QDate& maxDate)
    {
        beginResetModel();
        m_rowCount = 3; m_colCount = 4;
        m_items.clear();
        m_items.reserve(12);

        for (int m = 1; m <= 12; ++m)
        {
            QDate d(year, m, 15);
            Item item;
            item.text = QLocale(QLocale::English).monthName(m, QLocale::ShortFormat);
            item.date = d;
            item.isToday = (today.year() == year && today.month() == m);
            item.isAdjacent = false;
            item.isDisabled = (minDate.isValid() && QDate(year, m, d.daysInMonth()) < minDate)
                              || (maxDate.isValid() && QDate(year, m, 1) > maxDate);
            m_items.append(item);
        }
        endResetModel();
    }

    void buildYearMode(int decadeStart, const QDate& today, const QDate& minDate, const QDate& maxDate)
    {
        beginResetModel();
        m_rowCount = 3; m_colCount = 4;
        m_items.clear();
        m_items.reserve(12);

        for (int y = decadeStart; y < decadeStart + 12; ++y)
        {
            QDate d(y, 6, 15);
            Item item;
            item.text = QString::number(y);
            item.date = d;
            item.isToday = (today.year() == y);
            item.isAdjacent = false;
            item.isDisabled = (minDate.isValid() && y < minDate.year()) || (maxDate.isValid() && y > maxDate.year());
            m_items.append(item);
        }
        endResetModel();
    }

    QDate dateAt(int row, int col) const
    {
        int i = row * m_colCount + col;
        return i < m_items.size() ? m_items[i].date : QDate();
    }

    int firstDayIndex() const { return m_firstIndex; }

private:
    QList<Item> m_items;
    int m_rowCount = 0;
    int m_colCount = 0;
    int m_firstIndex = 0;
};

// ---- CalendarDelegate ----

class CalendarDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        const auto& token = antTheme->tokens();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        QString text = index.data(Qt::DisplayRole).toString();
        bool isToday = index.data(CalendarModel::IsTodayRole).toBool();
        bool isAdjacent = index.data(CalendarModel::IsAdjacentRole).toBool();
        bool isDisabled = index.data(CalendarModel::IsDisabledRole).toBool();
        bool isSelected = option.state.testFlag(QStyle::State_Selected);

        QRectF r = option.rect.adjusted(2, 2, -2, -2);
        const qreal dateBoxSize = qMin<qreal>(token.controlHeightSM, qMin(r.width(), r.height()));
        const qreal boxWidth = index.model()->columnCount() == 7 ? dateBoxSize : qMin<qreal>(r.width(), 60);
        QRectF dateBox(r.center().x() - boxWidth / 2, r.center().y() - dateBoxSize / 2,
                       boxWidth, dateBoxSize);

        // Background fill for selected/today
        if (isSelected)
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(token.colorPrimary);
            painter->drawRoundedRect(dateBox, token.borderRadiusSM, token.borderRadiusSM);
        }
        else if (!isDisabled && option.state.testFlag(QStyle::State_MouseOver))
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(token.colorFillTertiary);
            painter->drawRoundedRect(dateBox, token.borderRadiusSM, token.borderRadiusSM);
        }

        // Today ring
        if (isToday && !isSelected)
        {
            painter->setPen(QPen(token.colorPrimary, token.lineWidth));
            const qreal inset = token.lineWidth / 2.0;
            dateBox.adjust(inset, inset, -inset, -inset);
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(dateBox, token.borderRadiusSM, token.borderRadiusSM);
        }

        // Text
        QFont f = painter->font();
        f.setPixelSize(token.fontSize);
        painter->setFont(f);

        QColor textColor = token.colorText;
        if (isSelected) textColor = token.colorTextLightSolid;
        if (isAdjacent && !isSelected) textColor = token.colorTextDisabled;
        if (isDisabled) textColor = token.colorTextDisabled;

        painter->setPen(textColor);
        painter->drawText(r, Qt::AlignCenter, text);

        painter->restore();
    }
};

// ---- AntCalendar ----

AntCalendar::AntCalendar(QWidget* parent)
    : QWidget(parent)
{
    auto* s = new AntCalendarStyle(style());
    s->setParent(this);
    setStyle(s);

    m_selectedDate = QDate::currentDate();
    m_navYear = m_selectedDate.year();
    m_navMonth = m_selectedDate.month();
    m_decadeStart = (m_navYear / 12) * 12;

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 8);
    mainLayout->setSpacing(0);

    // Header
    m_header = new QWidget(this);
    auto* headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(8, 12, 8, 12);
    headerLayout->setSpacing(8);

    m_yearSelect = new AntSelect(m_header);
    m_yearSelect->setSize(Ant::Size::Small);
    m_yearSelect->setFixedWidth(80);
    m_yearSelect->setObjectName(QStringLiteral("ant-calendar-year"));
    m_monthSelect = new AntSelect(m_header);
    m_monthSelect->setSize(Ant::Size::Small);
    m_monthSelect->setFixedWidth(70);
    m_monthSelect->setObjectName(QStringLiteral("ant-calendar-month"));

    m_monthModeBtn = new AntButton(QStringLiteral("Month"), m_header);
    m_monthModeBtn->setButtonSize(Ant::Size::Small);
    m_monthModeBtn->setFixedWidth(58);
    m_yearModeBtn = new AntButton(QStringLiteral("Year"), m_header);
    m_yearModeBtn->setButtonSize(Ant::Size::Small);
    m_yearModeBtn->setFixedWidth(43);

    headerLayout->addStretch();
    headerLayout->addWidget(m_yearSelect);
    headerLayout->addWidget(m_monthSelect);
    auto* modes = new AntSpace(m_header);
    modes->setCompact(true);
    modes->addItem(m_monthModeBtn);
    modes->addItem(m_yearModeBtn);
    headerLayout->addWidget(modes);
    mainLayout->addWidget(m_header);

    mainLayout->addSpacing(9);

    // Weekday labels
    m_weekdayRow = new QWidget(this);
    auto* weekdayLayout = new QHBoxLayout(m_weekdayRow);
    weekdayLayout->setContentsMargins(0, 0, 0, 0);
    weekdayLayout->setSpacing(0);
    const QStringList dayNames = {QStringLiteral("Su"), QStringLiteral("Mo"), QStringLiteral("Tu"),
                                  QStringLiteral("We"), QStringLiteral("Th"), QStringLiteral("Fr"), QStringLiteral("Sa")};
    for (const auto& name : dayNames)
    {
        auto* label = new QLabel(name, m_weekdayRow);
        label->setAlignment(Qt::AlignCenter);
        label->setFixedHeight(18);
        QFont f = label->font();
        f.setPixelSize(antTheme->tokens().fontSize);
        label->setFont(f);
        QPalette lp = label->palette();
        lp.setColor(QPalette::WindowText, antTheme->tokens().colorText);
        label->setPalette(lp);
        weekdayLayout->addWidget(label);
    }
    mainLayout->addWidget(m_weekdayRow);

    // Table view for day/month/year grid
    m_model = new CalendarModel(this);
    m_delegate = new CalendarDelegate(this);
    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setItemDelegate(m_delegate);
    m_view->horizontalHeader()->hide();
    m_view->verticalHeader()->hide();
    m_view->setShowGrid(false);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setSelectionBehavior(QAbstractItemView::SelectItems);
    m_view->setMouseTracking(true);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setFocusPolicy(Qt::NoFocus);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_view->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    applyThemePalette();
    mainLayout->addWidget(m_view, 1);

    setMinimumSize(286, 321);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        if (m_weekdayRow)
        {
            const auto& token = antTheme->tokens();
            for (auto* child : m_weekdayRow->children())
            {
                if (auto* label = qobject_cast<QLabel*>(child))
                {
                    QPalette lp = label->palette();
                    lp.setColor(QPalette::WindowText, token.colorText);
                    QFont f = label->font();
                    f.setPixelSize(token.fontSize);
                    label->setFont(f);
                    label->setPalette(lp);
                }
            }
        }
        applyThemePalette();
        requestCalendarUpdate(rect(), QStringLiteral("theme"));
    });

    connect(m_yearSelect, &AntSelect::activated, this, [this](int index) {
        const int year = m_yearSelect->itemData(index).toInt();
        setSelectedDate(m_selectedDate.addYears(year - m_selectedDate.year()));
    });
    connect(m_monthSelect, &AntSelect::activated, this, [this](int index) {
        const int month = m_monthSelect->itemData(index).toInt();
        setSelectedDate(m_selectedDate.addMonths(month - m_selectedDate.month()));
    });
    connect(m_monthModeBtn, &QPushButton::clicked, this, [this]() {
        setCalendarMode(Ant::CalendarMode::Day);
    });
    connect(m_yearModeBtn, &QPushButton::clicked, this, [this]() {
        setCalendarMode(Ant::CalendarMode::Month);
    });

    // View click handler
    connect(m_view, &QTableView::clicked, this, [this](const QModelIndex& idx) {
        switch (m_mode)
        {
        case Ant::CalendarMode::Day:
            handleDayClick(idx.row() * m_model->columnCount() + idx.column());
            break;
        case Ant::CalendarMode::Month:
            handleMonthClick(idx.row() * m_model->columnCount() + idx.column());
            break;
        case Ant::CalendarMode::Year:
            handleYearClick(idx.row() * m_model->columnCount() + idx.column());
            break;
        }
    });

    rebuildModel();
    syncCalendarPerfCounters();
}

QDate AntCalendar::selectedDate() const { return m_selectedDate; }

void AntCalendar::setSelectedDate(QDate date)
{
    if (!date.isValid()) return;
    if (m_minimumDate.isValid() && date < m_minimumDate) date = m_minimumDate;
    if (m_maximumDate.isValid() && date > m_maximumDate) date = m_maximumDate;
    if (m_selectedDate == date) return;
    const QDate previousDate = m_selectedDate;
    m_selectedDate = date;
    if (m_mode == Ant::CalendarMode::Day)
    {
        const bool sameVisibleMonth = date.year() == m_navYear && date.month() == m_navMonth;
        if (sameVisibleMonth)
        {
            updateSelectedDateInView(previousDate);
        }
        else
        {
            m_navYear = date.year();
            m_navMonth = date.month();
            rebuildModel();
        }
    }
    else
    {
        m_navYear = date.year();
        m_navMonth = date.month();
        m_decadeStart = (m_navYear / 12) * 12;
        rebuildModel();
    }
    Q_EMIT selectedDateChanged(m_selectedDate);
}

QDate AntCalendar::minimumDate() const { return m_minimumDate; }
void AntCalendar::setMinimumDate(QDate date)
{
    if (m_minimumDate == date) return;
    m_minimumDate = date;
    if (m_selectedDate < m_minimumDate) setSelectedDate(m_minimumDate);
    rebuildModel();
    Q_EMIT minimumDateChanged(m_minimumDate);
}

QDate AntCalendar::maximumDate() const { return m_maximumDate; }
void AntCalendar::setMaximumDate(QDate date)
{
    if (m_maximumDate == date) return;
    m_maximumDate = date;
    if (m_selectedDate > m_maximumDate) setSelectedDate(m_maximumDate);
    rebuildModel();
    Q_EMIT maximumDateChanged(m_maximumDate);
}

Ant::CalendarMode AntCalendar::calendarMode() const { return m_mode; }

void AntCalendar::setCalendarMode(Ant::CalendarMode mode)
{
    if (m_mode == mode) return;
    m_mode = mode;

    // Adjust nav state for the new mode
    if (mode == Ant::CalendarMode::Day) { m_navYear = m_selectedDate.year(); m_navMonth = m_selectedDate.month(); }
    else if (mode == Ant::CalendarMode::Month) { m_navYear = m_selectedDate.year(); }
    else if (mode == Ant::CalendarMode::Year) { m_decadeStart = (m_selectedDate.year() / 12) * 12; }

    m_weekdayRow->setVisible(mode == Ant::CalendarMode::Day);

    rebuildModel();
    Q_EMIT calendarModeChanged(m_mode);
}

QSize AntCalendar::sizeHint() const { return QSize(312, 321); }

void AntCalendar::applyThemePalette()
{
    if (!m_view)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    QPalette palette = m_view->palette();
    palette.setColor(QPalette::Base, token.colorBgContainer);
    palette.setColor(QPalette::Window, token.colorBgContainer);
    palette.setColor(QPalette::Text, token.colorText);
    palette.setColor(QPalette::WindowText, token.colorText);
    // Only the centered inner cell is selected. Suppress the platform's full-cell fill.
    palette.setColor(QPalette::Highlight, Qt::transparent);
    palette.setColor(QPalette::HighlightedText, token.colorTextLightSolid);
    m_view->setPalette(palette);
    m_view->viewport()->setPalette(palette);
    m_view->viewport()->setAutoFillBackground(true);
    m_view->viewport()->update();
}

void AntCalendar::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateViewMetrics();
}

void AntCalendar::rebuildModel()
{
    auto* calModel = static_cast<CalendarModel*>(m_model);
    QDate today = QDate::currentDate();
    ++m_modelBuildCount;
    invalidateViewMetricsCache();

    switch (m_mode)
    {
    case Ant::CalendarMode::Day:
    {
        calModel->buildDayMode(m_navYear, m_navMonth, m_selectedDate, today, m_minimumDate, m_maximumDate);
        updateSelectedDateInView();
        break;
    }
    case Ant::CalendarMode::Month:
        calModel->buildMonthMode(m_navYear, today, m_minimumDate, m_maximumDate);
        m_view->selectionModel()->select(m_model->index((m_navMonth - 1) / 4, (m_navMonth - 1) % 4),
                                         QItemSelectionModel::ClearAndSelect);
        break;
    case Ant::CalendarMode::Year:
        calModel->buildYearMode(m_decadeStart, today, m_minimumDate, m_maximumDate);
        m_view->selectionModel()->select(m_model->index((m_navYear - m_decadeStart) / 4, (m_navYear - m_decadeStart) % 4),
                                         QItemSelectionModel::ClearAndSelect);
        break;
    }

    updateViewMetrics();
    updateHeaderText();
    requestCalendarUpdate(rect(), QStringLiteral("model"));
}

void AntCalendar::updateHeaderText()
{
    const QSignalBlocker yearBlock(m_yearSelect);
    const QSignalBlocker monthBlock(m_monthSelect);
    // Match Calendar's rolling 20-year selector. Bound both ends for a valid range.
    const int firstYear = qMax(m_navYear - 10, m_minimumDate.isValid() ? m_minimumDate.year() : 1);
    const int lastYear = m_maximumDate.isValid() ? qMin(m_navYear + 9, m_maximumDate.year()) : m_navYear + 9;
    if (m_yearSelect->itemData(0).toInt() != firstYear || m_yearSelect->count() != lastYear - firstYear + 1)
    {
        m_yearSelect->clear();
        for (int y = firstYear; y <= lastYear; ++y)
            m_yearSelect->addItem(QString::number(y), y);
    }
    m_yearSelect->setCurrentIndex(m_navYear - firstYear);
    const int firstMonth = m_navYear == m_minimumDate.year() ? m_minimumDate.month() : 1;
    const int lastMonth = m_navYear == m_maximumDate.year() ? m_maximumDate.month() : 12;
    if (m_monthSelect->itemData(0).toInt() != firstMonth || m_monthSelect->count() != lastMonth - firstMonth + 1)
    {
        m_monthSelect->clear();
        const QLocale english(QLocale::English);
        for (int m = firstMonth; m <= lastMonth; ++m)
            m_monthSelect->addItem(english.monthName(m, QLocale::ShortFormat), m);
    }
    m_monthSelect->setCurrentIndex(m_navMonth - firstMonth);

    const bool dayView = m_mode == Ant::CalendarMode::Day;
    m_monthSelect->setVisible(dayView);
    m_monthModeBtn->setButtonType(dayView ? Ant::ButtonType::Primary : Ant::ButtonType::Default);
    m_monthModeBtn->setGhost(dayView);
    m_yearModeBtn->setButtonType(dayView ? Ant::ButtonType::Default : Ant::ButtonType::Primary);
    m_yearModeBtn->setGhost(!dayView);
}

void AntCalendar::updateViewMetrics()
{
    if (!m_model || !m_view)
    {
        return;
    }

    const int cols = m_model->columnCount();
    const int rows = m_model->rowCount();
    if (cols <= 0 || rows <= 0)
    {
        return;
    }

    const int rowHeight = (m_mode == Ant::CalendarMode::Day) ? 40 : 64;
    if (m_viewMetricsCacheValid &&
        m_viewMetricsRows == rows &&
        m_viewMetricsRowHeight == rowHeight)
    {
        ++m_viewMetricsCacheHitCount;
        syncCalendarPerfCounters();
        return;
    }

    for (int r = 0; r < rows; ++r)
    {
        // The 256 px mini grid includes the 18 px weekday row.
        const int height = rows == 6 ? qRound((r + 1) * 238.0 / rows) - qRound(r * 238.0 / rows) : rowHeight;
        if (m_view->rowHeight(r) != height)
        {
            m_view->setRowHeight(r, height);
        }
    }
    m_viewMetricsCacheValid = true;
    m_viewMetricsRows = rows;
    m_viewMetricsRowHeight = rowHeight;
    ++m_viewMetricsBuildCount;
    syncCalendarPerfCounters();
}

QModelIndex AntCalendar::modelIndexForDate(const QDate& date) const
{
    if (!m_model || m_mode != Ant::CalendarMode::Day || !date.isValid() ||
        date.year() != m_navYear || date.month() != m_navMonth)
    {
        return {};
    }

    auto* calModel = static_cast<CalendarModel*>(m_model);
    const int cols = calModel->columnCount();
    const int index = date.day() - 1 + calModel->firstDayIndex();
    const int row = index / cols;
    const int col = index % cols;
    return m_model->index(row, col);
}

void AntCalendar::updateSelectedDateInView(const QDate& previousDate)
{
    if (!m_view || !m_view->selectionModel())
    {
        return;
    }

    const QModelIndex previousIndex = modelIndexForDate(previousDate);
    const QModelIndex currentIndex = modelIndexForDate(m_selectedDate);
    QRect dirty;
    if (previousIndex.isValid())
    {
        dirty = dirty.united(m_view->visualRect(previousIndex));
    }
    if (currentIndex.isValid())
    {
        dirty = dirty.united(m_view->visualRect(currentIndex));
        const QSignalBlocker blocker(m_view->selectionModel());
        m_view->selectionModel()->select(currentIndex, QItemSelectionModel::ClearAndSelect);
    }
    else
    {
        m_view->clearSelection();
    }

    if (!dirty.isEmpty())
    {
        ++m_selectionRegionUpdateCount;
        m_view->viewport()->update(dirty.adjusted(-2, -2, 2, 2));
        syncCalendarPerfCounters();
    }
    requestCalendarUpdate(dirty, QStringLiteral("selection"), true);
}

void AntCalendar::invalidateViewMetricsCache()
{
    m_viewMetricsCacheValid = false;
}

void AntCalendar::requestCalendarUpdate(const QRect& region, const QString& mode, bool selectionScoped)
{
    QRect dirty = region.isValid() && !region.isEmpty() ? region : rect();
    if (selectionScoped && m_view)
    {
        dirty = dirty.intersected(m_view->viewport()->rect());
    }
    ++m_regionUpdateCount;
    m_lastUpdateMode = mode;
    syncCalendarPerfCounters();
    if (selectionScoped && m_view)
    {
        m_view->viewport()->update(dirty);
    }
    else
    {
        update(dirty);
    }
}

void AntCalendar::syncCalendarPerfCounters() const
{
    auto* self = const_cast<AntCalendar*>(this);
    self->setProperty("antCalendarModelBuildCount", m_modelBuildCount);
    self->setProperty("antCalendarSelectionRegionUpdateCount", m_selectionRegionUpdateCount);
    self->setProperty("antCalendarViewMetricsBuildCount", m_viewMetricsBuildCount);
    self->setProperty("antCalendarViewMetricsCacheHitCount", m_viewMetricsCacheHitCount);
    self->setProperty("antCalendarRegionUpdateCount", m_regionUpdateCount);
    self->setProperty("antCalendarLastUpdateMode", m_lastUpdateMode);
}

void AntCalendar::handleDayClick(int dayIndex)
{
    auto* calModel = static_cast<CalendarModel*>(m_model);
    int row = dayIndex / calModel->columnCount();
    int col = dayIndex % calModel->columnCount();
    QDate date = calModel->dateAt(row, col);
    if (!date.isValid()) return;
    if (m_minimumDate.isValid() && date < m_minimumDate) return;
    if (m_maximumDate.isValid() && date > m_maximumDate) return;
    m_selectedDate = date;
    m_navYear = date.year();
    m_navMonth = date.month();
    rebuildModel();
    Q_EMIT clicked(date);
    Q_EMIT selectedDateChanged(date);
}

void AntCalendar::handleMonthClick(int monthIndex)
{
    setSelectedDate(m_selectedDate.addMonths(monthIndex + 1 - m_selectedDate.month()));
    Q_EMIT clicked(m_selectedDate);
}

void AntCalendar::handleYearClick(int yearIndex)
{
    const int year = m_decadeStart + yearIndex;
    setSelectedDate(m_selectedDate.addYears(year - m_selectedDate.year()));
    setCalendarMode(Ant::CalendarMode::Month);
}
