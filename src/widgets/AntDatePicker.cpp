#include "AntDatePicker.h"
#include "styles/AntPickerStyle_p.h"

#include <array>
#include <QFocusEvent>
#include <QFrame>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QSizePolicy>
#include <QStringList>

#include "../styles/AntDatePickerStyle.h"
#include "core/AntPopupMotion.h"
#include "styles/AntPopupShadow_p.h"
#include "core/AntTheme.h"
#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"

namespace
{
constexpr int kDatePickerPopupShadowMargin = 32;
constexpr int kDatePickerPopupTopMargin = 12;
constexpr int kDatePickerPopupTriggerGap = 4;
constexpr int kDatePickerPopupPanelWidth = 288;
constexpr int kDatePickerPopupPanelHeight = 332;
}

class AntDatePickerPopup : public QFrame
{
public:
    explicit AntDatePickerPopup(AntDatePicker* owner)
        : QFrame(owner, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint),
          m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setMouseTracking(true);
        resize(kDatePickerPopupPanelWidth + kDatePickerPopupShadowMargin * 2,
               kDatePickerPopupPanelHeight + kDatePickerPopupTopMargin + kDatePickerPopupShadowMargin);
        syncPopupPerfCounters();
    }

    void invalidateDayCache()
    {
        m_dayCacheValid = false;
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)
        if (!m_owner)
        {
            return;
        }

        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

        const QRectF panel = panelRect();
        AntPopupShadow::draw(painter, rect().adjusted(0,
            kDatePickerPopupTopMargin - kDatePickerPopupShadowMargin, 0, 0), kDatePickerPopupShadowMargin);
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorBgElevated);
        painter.drawRoundedRect(panel, token.borderRadiusLG, token.borderRadiusLG);

        drawHeader(painter, panel);
        drawWeekdays(painter, panel);
        drawDays(painter, panel);
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        const QDate oldHoveredDate = m_hoveredDate;
        const bool oldOverButton = m_hoveringButton;
        const QDate nextHoveredDate = dateAt(antEventPosition(event));
        const bool nextOverButton = previousYearRect().contains(antEventPosition(event))
            || previousRect().contains(antEventPosition(event))
            || nextRect().contains(antEventPosition(event))
            || nextYearRect().contains(antEventPosition(event));
        if (oldHoveredDate == nextHoveredDate && oldOverButton == nextOverButton)
        {
            QFrame::mouseMoveEvent(event);
            return;
        }

        m_hoveredDate = nextHoveredDate;
        m_hoveringButton = nextOverButton;
        setCursor((m_hoveredDate.isValid() || m_hoveringButton) ? Qt::PointingHandCursor : Qt::ArrowCursor);
        updateDateCells(oldHoveredDate, m_hoveredDate);
        QFrame::mouseMoveEvent(event);
    }

    void leaveEvent(QEvent* event) override
    {
        const QDate oldHoveredDate = m_hoveredDate;
        m_hoveredDate = QDate();
        m_hoveringButton = false;
        updateDateCells(oldHoveredDate, m_hoveredDate);
        QFrame::leaveEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (!m_owner || event->button() != Qt::LeftButton)
        {
            QFrame::mousePressEvent(event);
            return;
        }

        if (previousYearRect().contains(antEventPosition(event)))
        {
            m_owner->setPanelDate(m_owner->m_panelDate.addYears(-1));
            event->accept();
            return;
        }
        if (previousRect().contains(antEventPosition(event)))
        {
            m_owner->setPanelDate(m_owner->m_panelDate.addMonths(-1));
            event->accept();
            return;
        }
        if (nextRect().contains(antEventPosition(event)))
        {
            m_owner->setPanelDate(m_owner->m_panelDate.addMonths(1));
            event->accept();
            return;
        }
        if (nextYearRect().contains(antEventPosition(event)))
        {
            m_owner->setPanelDate(m_owner->m_panelDate.addYears(1));
            event->accept();
            return;
        }

        const QDate date = dateAt(antEventPosition(event));
        if (date.isValid() && m_owner->isDateInRange(date))
        {
            m_owner->selectDateFromPopup(date);
            event->accept();
            return;
        }

        QFrame::mousePressEvent(event);
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        event->ignore();
        m_owner->keyPressEvent(event);
        if (!event->isAccepted())
            QFrame::keyPressEvent(event);
    }

    void hideEvent(QHideEvent* event) override
    {
        if (m_owner && m_owner->isOpen())
        {
            m_owner->setOpen(false);
        }
        QFrame::hideEvent(event);
    }

private:
    QRectF panelRect() const
    {
        return rect().adjusted(kDatePickerPopupShadowMargin,
                               kDatePickerPopupTopMargin,
                               -kDatePickerPopupShadowMargin,
                               -kDatePickerPopupShadowMargin);
    }

    QRectF previousRect() const
    {
        const QRectF panel = panelRect();
        return QRectF(panel.left() + 36, panel.top() + 12, 28, 28);
    }

    QRectF previousYearRect() const
    {
        const QRectF panel = panelRect();
        return QRectF(panel.left() + 12, panel.top() + 12, 28, 28);
    }

    QRectF nextRect() const
    {
        const QRectF panel = panelRect();
        return QRectF(panel.right() - 64, panel.top() + 12, 28, 28);
    }

    QRectF nextYearRect() const
    {
        const QRectF panel = panelRect();
        return QRectF(panel.right() - 40, panel.top() + 12, 28, 28);
    }

    QRectF gridRect() const
    {
        const QRectF panel = panelRect();
        return QRectF(panel.left() + 14, panel.top() + 88, panel.width() - 28, 6 * 34);
    }

    struct DayCell
    {
        QDate date;
        QRectF cellRect;
        QRectF innerRect;
        bool inPanelMonth = false;
        bool enabled = false;
    };

    QDate firstGridDate() const
    {
        const QDate first(m_owner->m_panelDate.year(), m_owner->m_panelDate.month(), 1);
        const int sundayBasedOffset = first.dayOfWeek() % 7;
        return first.addDays(-sundayBasedOffset);
    }

    const std::array<DayCell, 42>& dayCells() const
    {
        if (!m_owner)
        {
            return m_dayCells;
        }

        const QDate panelMonth(m_owner->m_panelDate.year(), m_owner->m_panelDate.month(), 1);
        if (m_dayCacheValid &&
            m_dayCacheSize == QWidget::size() &&
            m_dayCachePanelMonth == panelMonth &&
            m_dayCacheMinimumDate == m_owner->m_minimumDate &&
            m_dayCacheMaximumDate == m_owner->m_maximumDate)
        {
            ++m_dayCacheHitCount;
            syncPopupPerfCounters();
            return m_dayCells;
        }

        const QRectF grid = gridRect();
        const qreal cellW = grid.width() / 7.0;
        const qreal cellH = grid.height() / 6.0;
        const QDate first = firstGridDate();
        for (int i = 0; i < 42; ++i)
        {
            const QDate date = first.addDays(i);
            const int row = i / 7;
            const int col = i % 7;
            const QRectF cell(grid.left() + col * cellW, grid.top() + row * cellH, cellW, cellH);
            m_dayCells[static_cast<std::size_t>(i)] = {
                date,
                cell,
                QRectF(cell.center().x() - 14, cell.center().y() - 14, 28, 28),
                date.year() == panelMonth.year() && date.month() == panelMonth.month(),
                m_owner->isDateInRange(date),
            };
        }

        m_dayCacheSize = QWidget::size();
        m_dayCachePanelMonth = panelMonth;
        m_dayCacheMinimumDate = m_owner->m_minimumDate;
        m_dayCacheMaximumDate = m_owner->m_maximumDate;
        m_dayCacheValid = true;
        ++m_dayCacheBuildCount;
        syncPopupPerfCounters();
        return m_dayCells;
    }

    QRect dateCellDirtyRect(const QDate& date) const
    {
        if (!date.isValid())
        {
            return QRect();
        }
        for (const auto& day : dayCells())
        {
            if (day.date == date)
            {
                return day.cellRect.toAlignedRect().adjusted(-2, -2, 2, 2).intersected(rect());
            }
        }
        return QRect();
    }

    void updateDateCells(const QDate& oldDate, const QDate& newDate)
    {
        QRect dirty = dateCellDirtyRect(oldDate).united(dateCellDirtyRect(newDate));
        if (dirty.isNull())
        {
            return;
        }
        ++m_scopedDateCellUpdateCount;
        syncPopupPerfCounters();
        update(dirty);
    }

    QDate dateAt(const QPointF& pos) const
    {
        for (const auto& day : dayCells())
        {
            if (day.cellRect.contains(pos))
            {
                return day.date;
            }
        }
        return QDate();
    }

    void drawHeader(QPainter& painter, const QRectF& panel) const
    {
        const auto& token = antTheme->tokens();
        QFont font = painter.font();
        font.setPixelSize(token.fontSize);
        font.setWeight(QFont::DemiBold);
        painter.setFont(font);
        painter.setPen(token.colorText);
        painter.drawText(QRectF(panel.left() + 72, panel.top() + 10, panel.width() - 144, 32),
                         Qt::AlignCenter,
                         m_owner->m_panelDate.toString(QStringLiteral("MMM yyyy")));

        painter.setPen(QPen(token.colorTextSecondary, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        drawDoubleChevron(painter, previousYearRect(), true);
        drawChevron(painter, previousRect(), true);
        drawChevron(painter, nextRect(), false);
        drawDoubleChevron(painter, nextYearRect(), false);

        painter.setPen(QPen(token.colorSplit, token.lineWidth));
        painter.drawLine(QPointF(panel.left(), panel.top() + 54), QPointF(panel.right(), panel.top() + 54));
    }

    void drawWeekdays(QPainter& painter, const QRectF& panel) const
    {
        const auto& token = antTheme->tokens();
        static const QStringList weekdays = {
            QStringLiteral("Su"),
            QStringLiteral("Mo"),
            QStringLiteral("Tu"),
            QStringLiteral("We"),
            QStringLiteral("Th"),
            QStringLiteral("Fr"),
            QStringLiteral("Sa"),
        };

        QFont font = painter.font();
        font.setPixelSize(token.fontSizeSM);
        font.setWeight(QFont::DemiBold);
        painter.setFont(font);
        painter.setPen(token.colorTextSecondary);

        const QRectF grid = gridRect();
        const qreal cellW = grid.width() / 7.0;
        for (int i = 0; i < weekdays.size(); ++i)
        {
            painter.drawText(QRectF(grid.left() + i * cellW, panel.top() + 60, cellW, 24), Qt::AlignCenter, weekdays.at(i));
        }
    }

    void drawDays(QPainter& painter, const QRectF& panel) const
    {
        Q_UNUSED(panel)
        const auto& token = antTheme->tokens();
        const QDate today = QDate::currentDate();

        QFont font = painter.font();
        font.setPixelSize(token.fontSize);
        font.setWeight(QFont::Normal);
        painter.setFont(font);

        for (const auto& day : dayCells())
        {
            const bool selected = m_owner->m_rangeMode
                ? day.date == m_owner->m_startDate || day.date == m_owner->m_endDate
                : day.date == m_owner->m_selectedDate;
            if (m_owner->m_rangeMode && m_owner->m_startDate.isValid() && m_owner->m_endDate.isValid()
                && day.date >= m_owner->m_startDate && day.date <= m_owner->m_endDate)
                painter.fillRect(day.cellRect, token.colorPrimaryBg);
            const bool isToday = day.date == today;
            const bool hovered = day.enabled && (day.date == m_hoveredDate || day.date == m_owner->m_keyboardDate);

            if (hovered && !selected)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(token.colorFillTertiary);
                painter.drawRoundedRect(day.innerRect, token.borderRadiusSM, token.borderRadiusSM);
            }
            if (selected)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(token.colorPrimary);
                painter.drawRoundedRect(day.innerRect, token.borderRadiusSM, token.borderRadiusSM);
            }
            else if (isToday)
            {
                painter.setPen(QPen(token.colorPrimary, token.lineWidth));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(day.innerRect.adjusted(0.5, 0.5, -0.5, -0.5), token.borderRadiusSM, token.borderRadiusSM);
            }

            painter.setPen(selected
                               ? token.colorTextLightSolid
                               : ((day.inPanelMonth && day.enabled) ? token.colorText : token.colorTextDisabled));
            painter.drawText(day.cellRect, Qt::AlignCenter, QString::number(day.date.day()));
        }
    }

    void syncPopupPerfCounters() const
    {
        if (!m_owner)
        {
            return;
        }
        m_owner->setProperty("antDatePickerPopupDayCacheBuildCount", m_dayCacheBuildCount);
        m_owner->setProperty("antDatePickerPopupDayCacheHitCount", m_dayCacheHitCount);
        m_owner->setProperty("antDatePickerPopupScopedCellUpdateCount", m_scopedDateCellUpdateCount);
    }

    void drawChevron(QPainter& painter, const QRectF& rect, bool left) const
    {
        AntIconPainter::drawIcon(painter,
                                 left ? Ant::IconType::Left : Ant::IconType::Right,
                                 rect.adjusted(8, 7, -8, -7),
                                 antTheme->tokens().colorTextTertiary);
    }

    void drawDoubleChevron(QPainter& painter, const QRectF& rect, bool left) const
    {
        painter.save();
        painter.translate(left ? -4 : 4, 0);
        drawChevron(painter, rect, left);
        painter.translate(left ? 8 : -8, 0);
        drawChevron(painter, rect, left);
        painter.restore();
    }

    AntDatePicker* m_owner = nullptr;
    QDate m_hoveredDate;
    bool m_hoveringButton = false;
    mutable bool m_dayCacheValid = false;
    mutable QSize m_dayCacheSize;
    mutable QDate m_dayCachePanelMonth;
    mutable QDate m_dayCacheMinimumDate;
    mutable QDate m_dayCacheMaximumDate;
    mutable std::array<DayCell, 42> m_dayCells;
    mutable int m_dayCacheBuildCount = 0;
    mutable int m_dayCacheHitCount = 0;
    int m_scopedDateCellUpdateCount = 0;
};

AntDatePicker::AntDatePicker(QWidget* parent)
    : QWidget(parent)
{
    AntFieldStyle::initialize(m_frameTransition, this, 200);
    connect(antTheme, &AntTheme::themeChanged, this, &AntDatePicker::updateFrame);
    connect(this, &AntDatePicker::sizeChanged, this, &AntDatePicker::updateFrame);
    connect(this, &AntDatePicker::variantChanged, this, &AntDatePicker::updateFrame);
    connect(this, &AntDatePicker::statusChanged, this, &AntDatePicker::updateFrame);
    connect(this, &AntDatePicker::openChanged, this, &AntDatePicker::updateFrame);

    installAntStyle<AntDatePickerStyle>(this);
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);

    m_panelDate = QDate::currentDate();
    m_popup = new AntDatePickerPopup(this);

    updateCursor();
}

AntDatePicker::~AntDatePicker()
{
    delete m_popup;
    m_popup = nullptr;
}

QDate AntDatePicker::selectedDate() const { return m_selectedDate; }

void AntDatePicker::setSelectedDate(const QDate& date)
{
    const QDate nextDate = boundedDate(date);
    if (m_selectedDate == nextDate)
    {
        return;
    }
    m_selectedDate = nextDate;
    if (m_selectedDate.isValid())
    {
        m_panelDate = m_selectedDate;
    }
    update();
    if (m_popup)
    {
        m_popup->update();
    }
    Q_EMIT selectedDateChanged(m_selectedDate);
    Q_EMIT dateChanged(m_selectedDate);
    Q_EMIT dateStringChanged(dateString());
}

QDate AntDatePicker::date() const { return selectedDate(); }

void AntDatePicker::setDate(const QDate& date)
{
    setSelectedDate(date);
}

QDate AntDatePicker::minimumDate() const { return m_minimumDate; }

void AntDatePicker::setMinimumDate(const QDate& date)
{
    setDateRange(date, m_maximumDate);
}

QDate AntDatePicker::maximumDate() const { return m_maximumDate; }

void AntDatePicker::setMaximumDate(const QDate& date)
{
    setDateRange(m_minimumDate, date);
}

void AntDatePicker::setDateRange(const QDate& minDate, const QDate& maxDate)
{
    QDate nextMin = minDate.isValid() ? minDate : QDate(100, 1, 1);
    QDate nextMax = maxDate.isValid() ? maxDate : QDate(9999, 12, 31);
    if (nextMin > nextMax)
    {
        nextMax = nextMin;
    }

    const bool minChanged = m_minimumDate != nextMin;
    const bool maxChanged = m_maximumDate != nextMax;
    if (!minChanged && !maxChanged)
    {
        return;
    }

    m_minimumDate = nextMin;
    m_maximumDate = nextMax;
    if (m_selectedDate.isValid())
    {
        setSelectedDate(m_selectedDate);
    }
    if (m_startDate.isValid())
    {
        m_startDate = boundedDate(m_startDate);
    }
    if (m_endDate.isValid())
    {
        m_endDate = boundedDate(m_endDate);
    }
    if (m_panelDate.isValid())
    {
        m_panelDate = QDate(boundedDate(m_panelDate).year(), boundedDate(m_panelDate).month(), 1);
    }

    updateGeometry();
    update();
    if (m_popup)
    {
        m_popup->update();
    }
    if (minChanged)
    {
        Q_EMIT minimumDateChanged(m_minimumDate);
    }
    if (maxChanged)
    {
        Q_EMIT maximumDateChanged(m_maximumDate);
    }
    Q_EMIT dateRangeChanged(m_minimumDate, m_maximumDate);
    Q_EMIT dateStringChanged(dateString());
}

void AntDatePicker::clearMinimumDate()
{
    setMinimumDate(QDate(100, 1, 1));
}

void AntDatePicker::clearMaximumDate()
{
    setMaximumDate(QDate(9999, 12, 31));
}

bool AntDatePicker::hasSelectedDate() const
{
    if (m_rangeMode)
    {
        return m_startDate.isValid() || m_endDate.isValid();
    }
    return m_selectedDate.isValid();
}

void AntDatePicker::clear()
{
    if (!hasSelectedDate())
    {
        return;
    }
    const bool hadSelectedDate = m_selectedDate.isValid();
    m_selectedDate = QDate();
    if (m_rangeMode)
    {
        m_startDate = QDate();
        m_endDate = QDate();
        m_pickingEnd = false;
        Q_EMIT startDateChanged(m_startDate);
        Q_EMIT endDateChanged(m_endDate);
    }
    if (hadSelectedDate)
    {
        Q_EMIT selectedDateChanged(m_selectedDate);
    }
    update();
    if (m_popup)
    {
        m_popup->update();
    }
    Q_EMIT dateStringChanged(dateString());
    Q_EMIT cleared();
}

QString AntDatePicker::displayFormat() const { return m_displayFormat; }

void AntDatePicker::setDisplayFormat(const QString& format)
{
    if (format.isEmpty() || m_displayFormat == format)
    {
        return;
    }
    m_displayFormat = format;
    update();
    Q_EMIT displayFormatChanged(m_displayFormat);
    Q_EMIT dateStringChanged(dateString());
}

QString AntDatePicker::placeholderText() const { return m_placeholderText; }

void AntDatePicker::setPlaceholderText(const QString& text)
{
    if (m_placeholderText == text)
    {
        return;
    }
    m_placeholderText = text;
    update();
    Q_EMIT placeholderTextChanged(m_placeholderText);
}

Ant::Size AntDatePicker::size() const { return m_size; }

void AntDatePicker::setSize(Ant::Size size)
{
    if (m_size == size)
    {
        return;
    }
    m_size = size;
    updateGeometry();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT pickerSizeChanged(m_size);
}

Ant::Status AntDatePicker::status() const { return m_status; }

void AntDatePicker::setStatus(Ant::Status status)
{
    if (m_status == status)
    {
        return;
    }
    m_status = status;
    update();
    Q_EMIT statusChanged(m_status);
}

Ant::Variant AntDatePicker::variant() const { return m_variant; }

void AntDatePicker::setVariant(Ant::Variant variant)
{
    if (m_variant == variant)
    {
        return;
    }
    m_variant = variant;
    update();
    Q_EMIT variantChanged(m_variant);
}

bool AntDatePicker::allowClear() const { return m_allowClear; }

void AntDatePicker::setAllowClear(bool allowClear)
{
    if (m_allowClear == allowClear)
    {
        return;
    }
    m_allowClear = allowClear;
    update();
    Q_EMIT allowClearChanged(m_allowClear);
}

bool AntDatePicker::isOpen() const { return m_open; }

void AntDatePicker::setOpen(bool open)
{
    if (m_open == open || (open && !isEnabled()))
    {
        return;
    }
    m_open = open;
    if (m_open)
    {
        const QDate initial = m_rangeMode ? m_startDate : m_selectedDate;
        m_panelDate = boundedDate(initial.isValid() ? initial : QDate::currentDate());
        m_keyboardDate = {};
        updatePopupGeometry();
        AntPopupMotion::show(m_popup, AntPickerStyle::popupPlacement(this, m_popup));
    }
    else if (m_popup->isVisible())
    {
        AntPopupMotion::hide(m_popup, AntPickerStyle::popupPlacement(this, m_popup));
    }
    update();
    Q_EMIT openChanged(m_open);
}

QString AntDatePicker::dateString() const
{
    if (m_rangeMode)
    {
        const QString startText = m_startDate.isValid() ? m_startDate.toString(m_displayFormat) : QString();
        const QString endText = m_endDate.isValid() ? m_endDate.toString(m_displayFormat) : QString();
        if (startText.isEmpty() && endText.isEmpty())
        {
            return QString();
        }
        return QStringLiteral("%1 - %2").arg(startText, endText);
    }
    return m_selectedDate.isValid() ? m_selectedDate.toString(m_displayFormat) : QString();
}

bool AntDatePicker::isHoveredState() const { return m_hovered; }

QSize AntDatePicker::sizeHint() const
{
    if (m_rangeMode)
    {
        return QSize(288, metrics().height);
    }
    if (m_size == Ant::Size::Large)
    {
        return QSize(164, metrics().height);
    }
    if (m_size == Ant::Size::Small)
    {
        return QSize(140, metrics().height);
    }
    return QSize(150, metrics().height);
}

QSize AntDatePicker::minimumSizeHint() const
{
    return QSize(120, metrics().height);
}

void AntDatePicker::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntDatePicker::enterEvent(AntEnterEvent* event)
{
    m_hovered = true;
    updateFrame();
    QWidget::enterEvent(event);
}

void AntDatePicker::leaveEvent(QEvent* event)
{
    m_hovered = false;
    m_pressed = false;
    updateFrame();
    QWidget::leaveEvent(event);
}

void AntDatePicker::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && isEnabled())
    {
        if (canClear() && iconRect(metrics()).contains(antEventPosition(event)))
        {
            clear();
            event->accept();
            return;
        }
        setFocus(Qt::MouseFocusReason);
        setOpen(!m_open);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntDatePicker::keyPressEvent(QKeyEvent* event)
{
    if (!isEnabled())
    {
        QWidget::keyPressEvent(event);
        return;
    }

    const int key = event->key();
    event->accept();
    if (key == Qt::Key_Escape)
    {
        setOpen(false);
        return;
    }
    if (key == Qt::Key_Space || key == Qt::Key_Return || key == Qt::Key_Enter)
    {
        if (!m_open)
            setOpen(true);
        else
            selectDateFromPopup(m_keyboardDate.isValid() ? m_keyboardDate : m_panelDate);
        return;
    }
    if (!m_open && (key == Qt::Key_Down || key == Qt::Key_Up))
    {
        setOpen(true);
        return;
    }
    QDate next = m_keyboardDate.isValid() ? m_keyboardDate : m_panelDate;
    switch (key)
    {
    case Qt::Key_Left: next = next.addDays(-1); break;
    case Qt::Key_Right: next = next.addDays(1); break;
    case Qt::Key_Up: next = next.addDays(-7); break;
    case Qt::Key_Down: next = next.addDays(7); break;
    case Qt::Key_PageUp: next = next.addMonths(-1); break;
    case Qt::Key_PageDown: next = next.addMonths(1); break;
    case Qt::Key_Home: next = next.addDays(1 - next.day()); break;
    case Qt::Key_End: next = next.addDays(next.daysInMonth() - next.day()); break;
    default: QWidget::keyPressEvent(event); return;
    }
    if (!m_open)
        setOpen(true);
    m_keyboardDate = boundedDate(next);
    if (m_keyboardDate.isValid())
        m_panelDate = m_keyboardDate;
    m_popup->update();
}

void AntDatePicker::focusInEvent(QFocusEvent* event)
{
    updateFrame();
    QWidget::focusInEvent(event);
}

void AntDatePicker::focusOutEvent(QFocusEvent* event)
{
    if (!m_popup->isVisible())
    {
        setOpen(false);
    }
    updateFrame();
    QWidget::focusOutEvent(event);
}

void AntDatePicker::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        updateCursor();
        if (!isEnabled())
        {
            setOpen(false);
        }
        updateFrame();
    }
    QWidget::changeEvent(event);
}

AntDatePicker::Metrics AntDatePicker::metrics() const
{
    const auto& token = antTheme->tokens();
    Metrics m;
    m.height = token.controlHeight;
    m.fontSize = token.fontSize;
    m.radius = token.borderRadius;
    m.paddingX = token.paddingSM;
    m.iconWidth = token.fontSize + token.paddingXXS;
    if (m_size == Ant::Size::Large)
    {
        m.height = token.controlHeightLG;
        m.fontSize = token.fontSizeLG;
        m.radius = token.borderRadiusLG;
    }
    else if (m_size == Ant::Size::Small)
    {
        m.height = token.controlHeightSM;
        m.fontSize = token.fontSize;
        m.radius = token.borderRadiusSM;
        m.paddingX = token.paddingXS;
    }
    if (m_variant == Ant::Variant::Underlined || m_variant == Ant::Variant::Borderless)
        m.paddingX -= token.lineWidth;
    return m;
}

QRectF AntDatePicker::controlRect() const
{
    const Metrics m = metrics();
    return QRectF(0, (height() - m.height) / 2.0, width(), m.height);
}

QRectF AntDatePicker::iconRect(const Metrics& metrics) const
{
    const QRectF control = controlRect();
    const qreal extent = antTheme->tokens().fontSize;
    return QRectF(control.right() - metrics.paddingX - extent, control.center().y() - extent / 2, extent, extent);
}

bool AntDatePicker::canClear() const
{
    return isEnabled() && m_allowClear && m_hovered && hasSelectedDate();
}

void AntDatePicker::updatePopupGeometry()
{
    if (!m_popup)
    {
        return;
    }
    const QPoint globalPos = AntPickerStyle::popupPosition(this, m_popup->size(),
        kDatePickerPopupShadowMargin, kDatePickerPopupTriggerGap, kDatePickerPopupTopMargin);
    m_popup->move(globalPos);
}

void AntDatePicker::setPanelDate(const QDate& date)
{
    const QDate nextDate = boundedDate(date);
    if (!nextDate.isValid())
    {
        return;
    }
    m_panelDate = nextDate;
    m_keyboardDate = {};
    if (m_popup)
    {
        static_cast<AntDatePickerPopup*>(m_popup)->invalidateDayCache();
        m_popup->update();
    }
}

void AntDatePicker::selectDateFromPopup(const QDate& date)
{
    if (!isDateInRange(date))
    {
        return;
    }

    if (m_rangeMode)
    {
        if (!m_pickingEnd || !m_startDate.isValid())
        {
            m_startDate = boundedDate(date);
            m_endDate = QDate();
            m_pickingEnd = true;
            update();
            Q_EMIT startDateChanged(m_startDate);
            Q_EMIT endDateChanged(m_endDate);
            Q_EMIT dateStringChanged(dateString());
        }
        else
        {
            const QDate nextDate = boundedDate(date);
            m_endDate = (nextDate >= m_startDate) ? nextDate : m_startDate;
            if (nextDate < m_startDate) m_startDate = nextDate;
            m_pickingEnd = false;
            setSelectedDate(m_startDate); // update display
            setOpen(false);
            Q_EMIT startDateChanged(m_startDate);
            Q_EMIT endDateChanged(m_endDate);
        }
    }
    else
    {
        setSelectedDate(date);
        setOpen(false);
    }
}

bool AntDatePicker::isRangeMode() const { return m_rangeMode; }
void AntDatePicker::setRangeMode(bool rangeMode)
{
    if (m_rangeMode == rangeMode) return;
    m_rangeMode = rangeMode;
    m_pickingEnd = false;
    updateGeometry();
    update();
    Q_EMIT rangeModeChanged(m_rangeMode);
    Q_EMIT dateStringChanged(dateString());
}

QDate AntDatePicker::startDate() const { return m_startDate; }
void AntDatePicker::setStartDate(const QDate& date)
{
    const QDate nextDate = boundedDate(date);
    if (m_startDate == nextDate) return;
    m_startDate = nextDate;
    updateGeometry();
    update();
    Q_EMIT startDateChanged(m_startDate);
    Q_EMIT dateStringChanged(dateString());
}

QDate AntDatePicker::endDate() const { return m_endDate; }
void AntDatePicker::setEndDate(const QDate& date)
{
    const QDate nextDate = boundedDate(date);
    if (m_endDate == nextDate) return;
    m_endDate = nextDate;
    updateGeometry();
    update();
    Q_EMIT endDateChanged(m_endDate);
    Q_EMIT dateStringChanged(dateString());
}

void AntDatePicker::updateCursor()
{
    setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

QDate AntDatePicker::boundedDate(const QDate& date) const
{
    if (!date.isValid())
    {
        return QDate();
    }
    if (date < m_minimumDate)
    {
        return m_minimumDate;
    }
    if (date > m_maximumDate)
    {
        return m_maximumDate;
    }
    return date;
}

bool AntDatePicker::isDateInRange(const QDate& date) const
{
    return date.isValid() && date >= m_minimumDate && date <= m_maximumDate;
}

void AntDatePicker::updateFrame()
{
    AntPickerStyle::sync(this, m_frameTransition, m_focusRing, m_size, m_status, m_variant,
                         m_hovered, hasFocus() || m_open);
    update();
}
