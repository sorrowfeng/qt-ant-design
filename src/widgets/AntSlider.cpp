#include "AntSlider.h"

#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScreen>
#include <QSizePolicy>

#include <algorithm>
#include <cmath>

#include "../styles/AntSliderStyle.h"
#include "core/AntTheme.h"
#include "styles/AntPopupShadow_p.h"

namespace
{
int clampSliderValue(qint64 value, int minimum, int maximum)
{
    return static_cast<int>(std::clamp(value,
                                       static_cast<qint64>(minimum),
                                       static_cast<qint64>(maximum)));
}

class SliderValueBubble : public QWidget
{
public:
    explicit SliderValueBubble(QWidget* parent)
        : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint |
                          Qt::WindowTransparentForInput)
    {
        setObjectName(QStringLiteral("antSliderValueBubble"));
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_ShowWithoutActivating, true);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    void setText(const QString& text)
    {
        if (m_text == text)
        {
            return;
        }
        m_text = text;
        adjustSize();
        update();
    }

    QSize sizeHint() const override
    {
        QFont f = font();
        f.setPixelSize(antTheme->tokens().fontSizeSM);
        const QFontMetrics fm(f);
        constexpr int extra = 2 * AntPopupShadow::Margin;
        return QSize(qMax(32, fm.horizontalAdvance(m_text) + 16) + extra, fm.height() + 16 + extra);
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)

        const auto& token = antTheme->tokens();
        constexpr int margin = AntPopupShadow::Margin;
        const QRectF bubble = rect().adjusted(margin, margin, -margin, -margin - 6);
        const qreal radius = token.borderRadiusSM;
        const qreal arrowHalfWidth = 5.0;
        const qreal arrowCenter = qBound(bubble.left() + radius + arrowHalfWidth,
                                         static_cast<qreal>(rect().center().x()),
                                         bubble.right() - radius - arrowHalfWidth);
        const qreal arrowTipY = rect().bottom() - margin - 1.0;
        QPainterPath path;
        path.moveTo(bubble.left() + radius, bubble.top());
        path.lineTo(bubble.right() - radius, bubble.top());
        path.quadTo(bubble.right(), bubble.top(), bubble.right(), bubble.top() + radius);
        path.lineTo(bubble.right(), bubble.bottom() - radius);
        path.quadTo(bubble.right(), bubble.bottom(), bubble.right() - radius, bubble.bottom());
        path.lineTo(arrowCenter + arrowHalfWidth, bubble.bottom());
        path.lineTo(arrowCenter, arrowTipY);
        path.lineTo(arrowCenter - arrowHalfWidth, bubble.bottom());
        path.lineTo(bubble.left() + radius, bubble.bottom());
        path.quadTo(bubble.left(), bubble.bottom(), bubble.left(), bubble.bottom() - radius);
        path.lineTo(bubble.left(), bubble.top() + radius);
        path.quadTo(bubble.left(), bubble.top(), bubble.left() + radius, bubble.top());
        path.closeSubpath();

        QColor bg = antTheme->isDarkMode() ? QColor("#424242") : QColor("#262626");
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        AntPopupShadow::drawForPanel(painter, bubble);
        painter.setPen(Qt::NoPen);
        painter.setBrush(bg);
        painter.drawPath(path);

        QFont textFont = painter.font();
        textFont.setPixelSize(token.fontSizeSM);
        painter.setFont(textFont);
        painter.setPen(token.colorTextLightSolid);
        painter.drawText(bubble.adjusted(8, 2, -8, -1), Qt::AlignCenter, m_text);
    }

private:
    QString m_text;
};
} // namespace

AntSlider::AntSlider(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_Hover, true);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_handleAnimation = new QPropertyAnimation(this, "handleScale", this);
    m_handleAnimation->setDuration(200);
    m_handleAnimation->setEasingCurve(QEasingCurve::OutCubic);

    m_focusAnimation = new QPropertyAnimation(this, "focusProgress", this);
    m_focusAnimation->setDuration(200);
    m_focusAnimation->setEasingCurve(QEasingCurve::OutCubic);

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        const QSize oldHint = sizeHint();
        invalidateLayoutCache();
        if (oldHint != sizeHint())
        {
            updateGeometry();
        }
        update();
    });

    auto* sliderStyle = new AntSliderStyle(style());
    sliderStyle->setParent(this);
    setStyle(sliderStyle);

    updateCursor();
    syncSliderPerfCounters();
}

AntSlider::AntSlider(Qt::Orientation orientation, QWidget* parent)
    : AntSlider(parent)
{
    m_orientation = orientation;
    setSizePolicy(m_orientation == Qt::Horizontal ? QSizePolicy::Expanding : QSizePolicy::Fixed,
                  m_orientation == Qt::Horizontal ? QSizePolicy::Fixed : QSizePolicy::Expanding);
}

int AntSlider::minimum() const { return m_minimum; }

void AntSlider::setMinimum(int minimum)
{
    setRange(minimum, m_maximum);
}

int AntSlider::maximum() const { return m_maximum; }

void AntSlider::setMaximum(int maximum)
{
    setRange(m_minimum, maximum);
}

void AntSlider::setRange(int minimum, int maximum)
{
    if (minimum > maximum)
    {
        std::swap(minimum, maximum);
    }

    if (m_minimum == minimum && m_maximum == maximum)
    {
        return;
    }

    m_minimum = minimum;
    m_maximum = maximum;
    invalidateLayoutCache();
    setValue(normalizeValue(m_value));
    setRangeValues(m_rangeStart, m_rangeEnd);
    update();
    Q_EMIT rangeChanged(m_minimum, m_maximum);
}

int AntSlider::value() const { return m_value; }

void AntSlider::setValue(int value)
{
    const int normalized = normalizeValue(value);
    if (m_value == normalized)
    {
        return;
    }

    const int oldValue = m_value;
    m_value = normalized;
    updateSliderRegion(sliderValueDirtyRect(oldValue, m_value), QStringLiteral("value"));
    Q_EMIT valueChanged(m_value);
}

int AntSlider::sliderPosition() const
{
    return m_pressed && !m_tracking && !m_rangeMode ? m_dragValue : m_value;
}

void AntSlider::setSliderPosition(int position)
{
    setValue(position);
}

int AntSlider::singleStep() const { return m_singleStep; }

void AntSlider::setSingleStep(int step)
{
    step = std::max(1, step);
    if (m_singleStep == step)
    {
        return;
    }

    m_singleStep = step;
    invalidateLayoutCache();
    setValue(m_value);
    update();
    Q_EMIT singleStepChanged(m_singleStep);
}

int AntSlider::pageStep() const { return m_pageStep; }

void AntSlider::setPageStep(int step)
{
    step = std::max(1, step);
    if (m_pageStep == step)
    {
        return;
    }

    m_pageStep = step;
    Q_EMIT pageStepChanged(m_pageStep);
}

Qt::Orientation AntSlider::orientation() const { return m_orientation; }

void AntSlider::setOrientation(Qt::Orientation orientation)
{
    if (m_orientation == orientation)
    {
        return;
    }

    m_orientation = orientation;
    setSizePolicy(m_orientation == Qt::Horizontal ? QSizePolicy::Expanding : QSizePolicy::Fixed,
                  m_orientation == Qt::Horizontal ? QSizePolicy::Fixed : QSizePolicy::Expanding);
    invalidateLayoutCache();
    updateGeometry();
    update();
    Q_EMIT orientationChanged(m_orientation);
}

bool AntSlider::isReverse() const { return m_reverse; }

void AntSlider::setReverse(bool reverse)
{
    if (m_reverse == reverse)
    {
        return;
    }

    m_reverse = reverse;
    invalidateLayoutCache();
    update();
    Q_EMIT reverseChanged(m_reverse);
}

bool AntSlider::invertedAppearance() const { return m_reverse; }

void AntSlider::setInvertedAppearance(bool inverted)
{
    if (m_reverse == inverted)
    {
        return;
    }
    setReverse(inverted);
    Q_EMIT invertedAppearanceChanged(inverted);
}

bool AntSlider::hasTracking() const { return m_tracking; }

void AntSlider::setTracking(bool tracking)
{
    if (m_tracking == tracking)
    {
        return;
    }
    const int position = sliderPosition();
    m_tracking = tracking;
    if (m_pressed && !m_rangeMode)
    {
        m_dragValue = position;
        if (tracking)
            setValue(position);
    }
    Q_EMIT trackingChanged(m_tracking);
}

bool AntSlider::dots() const { return m_dots; }

void AntSlider::setDots(bool dots)
{
    if (m_dots == dots)
    {
        return;
    }

    m_dots = dots;
    invalidateLayoutCache();
    update();
    Q_EMIT dotsChanged(m_dots);
}

bool AntSlider::included() const { return m_included; }

void AntSlider::setIncluded(bool included)
{
    if (m_included == included)
    {
        return;
    }

    m_included = included;
    update();
    Q_EMIT includedChanged(m_included);
}

bool AntSlider::keyboard() const { return m_keyboard; }

void AntSlider::setKeyboard(bool enabled)
{
    if (m_keyboard == enabled)
    {
        return;
    }

    m_keyboard = enabled;
    Q_EMIT keyboardChanged(m_keyboard);
}

bool AntSlider::isRangeMode() const { return m_rangeMode; }

void AntSlider::setRangeMode(bool rangeMode)
{
    if (m_rangeMode == rangeMode)
    {
        return;
    }
    m_rangeMode = rangeMode;
    invalidateLayoutCache();
    setRangeValues(m_rangeStart, m_rangeEnd);
    update();
    Q_EMIT rangeModeChanged(m_rangeMode);
}

int AntSlider::rangeStart() const { return m_rangeStart; }

int AntSlider::rangeEnd() const { return m_rangeEnd; }

void AntSlider::setRangeValues(int start, int end)
{
    start = normalizeValue(start);
    end = normalizeValue(end);
    if (start > end)
    {
        std::swap(start, end);
    }
    if (m_rangeStart == start && m_rangeEnd == end)
    {
        return;
    }
    const int oldStart = m_rangeStart;
    const int oldEnd = m_rangeEnd;
    m_rangeStart = start;
    m_rangeEnd = end;
    updateSliderRegion(sliderRangeDirtyRect(oldStart, oldEnd, m_rangeStart, m_rangeEnd), QStringLiteral("range"));
    Q_EMIT rangeValuesChanged(m_rangeStart, m_rangeEnd);
}

QMap<int, QString> AntSlider::marks() const { return m_marks; }

void AntSlider::setMarks(const QMap<int, QString>& marks)
{
    if (m_marks == marks)
    {
        return;
    }
    m_marks = marks;
    invalidateLayoutCache();
    updateGeometry();
    update();
    Q_EMIT marksChanged();
}

qreal AntSlider::handleScale() const { return m_handleScale; }

void AntSlider::setHandleScale(qreal scale)
{
    const qreal oldScale = m_handleScale;
    m_handleScale = std::clamp(scale, 1.0, 1.2);
    if (qFuzzyCompare(oldScale, m_handleScale))
    {
        return;
    }
    ++m_handleRegionUpdateCount;
    updateSliderRegion(sliderValueDirtyRect(activeDisplayValue(), activeDisplayValue(), oldScale),
                       QStringLiteral("handle"));
}

qreal AntSlider::focusProgress() const { return m_focusProgress; }

void AntSlider::setFocusProgress(qreal progress)
{
    const qreal oldProgress = m_focusProgress;
    m_focusProgress = std::clamp(progress, 0.0, 1.0);
    if (qFuzzyCompare(oldProgress, m_focusProgress))
    {
        return;
    }
    ++m_focusRegionUpdateCount;
    updateSliderRegion(sliderFocusDirtyRect(), QStringLiteral("focus"));
}

bool AntSlider::isHoveredState() const { return m_hovered; }

bool AntSlider::isPressedState() const { return m_pressed; }

QSize AntSlider::sizeHint() const
{
    return layoutCache().sizeHint;
}

QSize AntSlider::minimumSizeHint() const
{
    return layoutCache().minimumSizeHint;
}

void AntSlider::enterEvent(AntEnterEvent* event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}

void AntSlider::leaveEvent(QEvent* event)
{
    m_hovered = false;
    m_hoveredHandle = -1;
    if (!m_pressed)
        hideValueBubble();
    if (!m_pressed && !hasFocus())
    {
        animateHandle(1.0);
    }
    update();
    QWidget::leaveEvent(event);
}

void AntSlider::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && isEnabled())
    {
        m_dragValue = m_value;
        m_pressed = true;
        setFocus(Qt::MouseFocusReason);
        animateHandle(1.2);
        if (m_rangeMode)
        {
            const Metrics m = metrics();
            const qreal startDistance = QLineF(antEventPosition(event), handleRectForValue(m, m_rangeStart).center()).length();
            const qreal endDistance = QLineF(antEventPosition(event), handleRectForValue(m, m_rangeEnd).center()).length();
            m_activeRangeHandle = startDistance <= endDistance ? 0 : 1;
        }
        setValueFromUser(valueFromPosition(antEventPosition(event)), false);
        updateValueBubble();
        Q_EMIT sliderPressed();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntSlider::mouseMoveEvent(QMouseEvent* event)
{
    if (m_pressed && isEnabled())
    {
        setValueFromUser(valueFromPosition(antEventPosition(event)), false);
        updateValueBubble();
        event->accept();
        return;
    }
    if (isEnabled())
    {
        const auto& cache = layoutCache();
        const auto hits = [&](const QRectF& rect) {
            return rect.adjusted(-4, -4, 4, 4).contains(antEventPosition(event));
        };
        const int hovered = !m_rangeMode ? (hits(cache.valueHandleRect) ? 0 : -1)
            : hits(cache.rangeStartHandleRect) ? 0 : hits(cache.rangeEndHandleRect) ? 1 : -1;
        if (hovered != m_hoveredHandle)
        {
            m_hoveredHandle = hovered;
            if (hovered >= 0)
            {
                if (!hasFocus())
                    m_activeRangeHandle = hovered;
                animateHandle(1.2);
                updateValueBubble();
            }
            else
            {
                if (!hasFocus())
                    animateHandle(1.0);
                hideValueBubble();
            }
            update();
        }
    }
    QWidget::mouseMoveEvent(event);
}

void AntSlider::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_pressed)
    {
        m_pressed = false;
        update();
        setValueFromUser(valueFromPosition(antEventPosition(event)), true);
        if (!m_hovered && !hasFocus())
        {
            animateHandle(1.0);
        }
        hideValueBubble();
        Q_EMIT sliderReleased();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AntSlider::keyPressEvent(QKeyEvent* event)
{
    if (!m_keyboard || !isEnabled())
    {
        QWidget::keyPressEvent(event);
        return;
    }

    const qint64 step = std::max(1, m_singleStep);
    qint64 delta = 0;
    bool absolute = false;
    qint64 target = activeDisplayValue();

    switch (event->key())
    {
    case Qt::Key_Left:
    case Qt::Key_Down:
        delta = -step;
        break;
    case Qt::Key_Right:
    case Qt::Key_Up:
        delta = step;
        break;
    case Qt::Key_PageDown:
        delta = -static_cast<qint64>(m_pageStep);
        break;
    case Qt::Key_PageUp:
        delta = static_cast<qint64>(m_pageStep);
        break;
    case Qt::Key_Home:
        target = m_minimum;
        absolute = true;
        break;
    case Qt::Key_End:
        target = m_maximum;
        absolute = true;
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }

    if (!absolute)
    {
        const bool directional = event->key() != Qt::Key_PageUp && event->key() != Qt::Key_PageDown;
        target += directional && m_reverse ? -delta : delta;
    }

    setValueFromUser(clampSliderValue(target, m_minimum, m_maximum), true);
    event->accept();
}

bool AntSlider::focusNextPrevChild(bool next)
{
    if (m_rangeMode && m_keyboard && hasFocus() && m_activeRangeHandle == (next ? 0 : 1))
    {
        m_activeRangeHandle = next ? 1 : 0;
        update();
        return true;
    }
    return QWidget::focusNextPrevChild(next);
}

void AntSlider::focusInEvent(QFocusEvent* event)
{
    if (m_rangeMode && event->reason() != Qt::MouseFocusReason)
        m_activeRangeHandle = event->reason() == Qt::BacktabFocusReason ? 1 : 0;
    animateFocus(isEnabled() ? 1.0 : 0.0);
    if (isEnabled())
    {
        animateHandle(1.2);
    }
    QWidget::focusInEvent(event);
}

void AntSlider::focusOutEvent(QFocusEvent* event)
{
    animateFocus(0.0);
    if (m_hoveredHandle < 0 && !m_pressed)
    {
        animateHandle(1.0);
    }
    QWidget::focusOutEvent(event);
}

void AntSlider::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        updateCursor();
        if (!isEnabled())
        {
            m_pressed = false;
            m_hoveredHandle = -1;
            m_handleAnimation->stop();
            m_focusAnimation->stop();
            setHandleScale(1);
            setFocusProgress(0);
            hideValueBubble();
        }
        update();
    }
    else if (event->type() == QEvent::FontChange)
    {
        invalidateLayoutCache();
        updateGeometry();
        update();
    }
    QWidget::changeEvent(event);
}

void AntSlider::resizeEvent(QResizeEvent* event)
{
    invalidateLayoutCache();
    QWidget::resizeEvent(event);
}

AntSlider::Metrics AntSlider::metrics() const
{
    if (m_layoutCache.valid)
    {
        return m_layoutCache.metrics;
    }

    const auto& token = antTheme->tokens();
    Metrics m;
    m.controlSize = token.controlHeightLG / 4;
    m.railSize = 4;
    m.handleSize = m.controlSize;
    m.handleSizeHover = token.controlHeightSM / 2;
    m.dotSize = 8;
    m.margin = m.controlSize;
    ++m_metricsResolveCount;
    syncSliderPerfCounters();
    return m;
}

const AntSlider::LayoutCache& AntSlider::layoutCache() const
{
    const Metrics currentMetrics = metrics();
    const auto sameMetrics = [](const Metrics& lhs, const Metrics& rhs) {
        return lhs.controlSize == rhs.controlSize
            && lhs.railSize == rhs.railSize
            && lhs.handleSize == rhs.handleSize
            && lhs.handleSizeHover == rhs.handleSizeHover
            && lhs.dotSize == rhs.dotSize
            && lhs.margin == rhs.margin;
    };

    if (m_layoutCache.valid
        && m_layoutCache.widgetSize == size()
        && sameMetrics(m_layoutCache.metrics, currentMetrics)
        && m_layoutCache.minimum == m_minimum
        && m_layoutCache.maximum == m_maximum
        && m_layoutCache.value == sliderPosition()
        && m_layoutCache.rangeStart == m_rangeStart
        && m_layoutCache.rangeEnd == m_rangeEnd
        && m_layoutCache.singleStep == m_singleStep
        && m_layoutCache.orientation == m_orientation
        && m_layoutCache.reverse == m_reverse
        && m_layoutCache.rangeMode == m_rangeMode
        && qFuzzyCompare(m_layoutCache.handleScale, m_handleScale)
        && m_layoutCache.marks == m_marks)
    {
        return m_layoutCache;
    }

    m_layoutCache.widgetSize = size();
    m_layoutCache.metrics = currentMetrics;
    m_layoutCache.minimum = m_minimum;
    m_layoutCache.maximum = m_maximum;
    m_layoutCache.value = sliderPosition();
    m_layoutCache.rangeStart = m_rangeStart;
    m_layoutCache.rangeEnd = m_rangeEnd;
    m_layoutCache.singleStep = m_singleStep;
    m_layoutCache.orientation = m_orientation;
    m_layoutCache.reverse = m_reverse;
    m_layoutCache.rangeMode = m_rangeMode;
    m_layoutCache.handleScale = m_handleScale;
    m_layoutCache.marks = m_marks;
    if (m_orientation == Qt::Vertical)
    {
        m_layoutCache.sizeHint = QSize(currentMetrics.controlSize * 3, 180);
        m_layoutCache.minimumSizeHint = QSize(currentMetrics.controlSize * 3, 96);
    }
    else
    {
        const int heightHint = m_marks.isEmpty() ? currentMetrics.controlSize * 3 : 46;
        m_layoutCache.sizeHint = QSize(180, heightHint);
        m_layoutCache.minimumSizeHint = QSize(96, heightHint);
    }

    m_layoutCache.grooveRect = grooveRect(currentMetrics);
    m_layoutCache.trackRect = trackRect(currentMetrics);
    m_layoutCache.valueHandleRect = handleRectForValue(currentMetrics, sliderPosition());
    m_layoutCache.rangeStartHandleRect = handleRectForValue(currentMetrics, m_rangeStart);
    m_layoutCache.rangeEndHandleRect = handleRectForValue(currentMetrics, m_rangeEnd);
    m_layoutCache.dotCenters.clear();
    m_layoutCache.markLayouts.clear();

    const qint64 rangeSpan = static_cast<qint64>(m_maximum) - static_cast<qint64>(m_minimum);
    const qint64 wideDotCount = std::max<qint64>(1, rangeSpan / std::max(1, m_singleStep));
    if (wideDotCount <= 80)
    {
        const int dotCount = static_cast<int>(wideDotCount);
        m_layoutCache.dotCenters.reserve(dotCount + 1);
        for (int index = 0; index <= dotCount; ++index)
        {
            const qreal stepRatio = index / static_cast<qreal>(dotCount);
            if (m_orientation == Qt::Vertical)
            {
                m_layoutCache.dotCenters.append(QPointF(m_layoutCache.grooveRect.center().x(),
                                                        m_layoutCache.grooveRect.bottom() - m_layoutCache.grooveRect.height() * stepRatio));
            }
            else
            {
                m_layoutCache.dotCenters.append(QPointF(m_layoutCache.grooveRect.left() + m_layoutCache.grooveRect.width() * stepRatio,
                                                        m_layoutCache.grooveRect.center().y()));
            }
        }
    }

    if (!m_marks.isEmpty() && m_orientation == Qt::Horizontal)
    {
        QFont markFont = font();
        markFont.setPixelSize(antTheme->tokens().fontSizeSM);
        const QFontMetrics fm(markFont);
        m_layoutCache.markLayouts.reserve(m_marks.size());
        for (auto it = m_marks.constBegin(); it != m_marks.constEnd(); ++it)
        {
            const qreal ratio = ratioForValue(it.key());
            const QPointF center(m_layoutCache.grooveRect.left() + m_layoutCache.grooveRect.width() * ratio,
                                 m_layoutCache.grooveRect.center().y());
            const int textWidth = fm.horizontalAdvance(it.value());
            MarkLayout mark;
            mark.value = it.key();
            mark.text = it.value();
            mark.center = center;
            mark.textRect = QRectF(center.x() - textWidth / 2.0,
                                   m_layoutCache.grooveRect.bottom() + 12,
                                   textWidth,
                                   fm.height());
            m_layoutCache.markLayouts.append(mark);
        }
    }

    m_layoutCache.valid = true;
    ++m_layoutBuildCount;
    ++m_sizeHintResolveCount;
    syncSliderPerfCounters();
    return m_layoutCache;
}

QRectF AntSlider::grooveRect(const Metrics& metrics) const
{
    const qreal halfHandle = metrics.margin;
    if (m_orientation == Qt::Vertical)
    {
        const qreal h = std::max<qreal>(0.0, height() - halfHandle * 2.0);
        return QRectF((width() - metrics.railSize) / 2.0, halfHandle, metrics.railSize, h);
    }

    const qreal w = std::max<qreal>(0.0, width() - halfHandle * 2.0);
    const qreal y = !m_marks.isEmpty()
        ? halfHandle - metrics.railSize / 2.0
        : (height() - metrics.railSize) / 2.0;
    return QRectF(halfHandle, y, w, metrics.railSize);
}

QRectF AntSlider::trackRect(const Metrics& metrics) const
{
    const QRectF groove = grooveRect(metrics);
    if (m_rangeMode)
    {
        const qreal startRatio = ratioForValue(m_rangeStart);
        const qreal endRatio = ratioForValue(m_rangeEnd);
        if (m_orientation == Qt::Vertical)
        {
            const qreal top = groove.bottom() - groove.height() * std::max(startRatio, endRatio);
            const qreal bottom = groove.bottom() - groove.height() * std::min(startRatio, endRatio);
            return QRectF(groove.left(), top, groove.width(), bottom - top);
        }
        const qreal left = groove.left() + groove.width() * std::min(startRatio, endRatio);
        const qreal right = groove.left() + groove.width() * std::max(startRatio, endRatio);
        return QRectF(left, groove.top(), right - left, groove.height());
    }

    const qreal ratio = valueRatio();

    if (m_orientation == Qt::Vertical)
    {
        const qreal handleY = groove.bottom() - groove.height() * ratio;
        if (m_reverse)
        {
            return QRectF(groove.left(), groove.top(), groove.width(), handleY - groove.top());
        }
        return QRectF(groove.left(), handleY, groove.width(), groove.bottom() - handleY);
    }

    const qreal handleX = groove.left() + groove.width() * ratio;
    if (m_reverse)
    {
        return QRectF(handleX, groove.top(), groove.right() - handleX, groove.height());
    }
    return QRectF(groove.left(), groove.top(), handleX - groove.left(), groove.height());
}

QRectF AntSlider::handleRect(const Metrics& metrics) const
{
    return handleRectForValue(metrics, m_value);
}

QRectF AntSlider::handleRectForValue(const Metrics& metrics, int value) const
{
    const QRectF groove = grooveRect(metrics);
    const qreal size = metrics.handleSize * m_handleScale;
    QPointF center;

    if (m_orientation == Qt::Vertical)
    {
        center = QPointF(groove.center().x(), groove.bottom() - groove.height() * ratioForValue(value));
    }
    else
    {
        center = QPointF(groove.left() + groove.width() * ratioForValue(value), groove.center().y());
    }

    return QRectF(center.x() - size / 2.0, center.y() - size / 2.0, size, size);
}

QRectF AntSlider::cachedHandleRectForValue(const LayoutCache& cache, int value) const
{
    if (m_rangeMode)
    {
        if (value == m_rangeStart)
        {
            return cache.rangeStartHandleRect;
        }
        if (value == m_rangeEnd)
        {
            return cache.rangeEndHandleRect;
        }
    }
    if (value == m_value)
    {
        return cache.valueHandleRect;
    }
    return handleRectForValue(cache.metrics, value);
}

qreal AntSlider::valueRatio() const
{
    return ratioForValue(sliderPosition());
}

qreal AntSlider::ratioForValue(int value) const
{
    if (m_maximum == m_minimum)
    {
        return 0.0;
    }

    const qint64 rangeSpan = static_cast<qint64>(m_maximum) - static_cast<qint64>(m_minimum);
    const qint64 offset = static_cast<qint64>(value) - static_cast<qint64>(m_minimum);
    qreal ratio = static_cast<qreal>(static_cast<double>(offset) / static_cast<double>(rangeSpan));
    if (m_reverse)
    {
        ratio = 1.0 - ratio;
    }
    return std::clamp(ratio, 0.0, 1.0);
}

int AntSlider::valueFromPosition(const QPointF& pos) const
{
    const Metrics m = metrics();
    const QRectF groove = grooveRect(m);
    qreal ratio = 0.0;

    if (m_orientation == Qt::Vertical)
    {
        ratio = (groove.bottom() - pos.y()) / std::max<qreal>(1.0, groove.height());
    }
    else
    {
        ratio = (pos.x() - groove.left()) / std::max<qreal>(1.0, groove.width());
    }

    ratio = std::clamp(ratio, 0.0, 1.0);
    if (m_reverse)
    {
        ratio = 1.0 - ratio;
    }

    const qint64 rangeSpan = static_cast<qint64>(m_maximum) - static_cast<qint64>(m_minimum);
    const double raw = static_cast<double>(m_minimum) + static_cast<double>(ratio) * static_cast<double>(rangeSpan);
    return steppedValue(clampSliderValue(std::llround(raw), m_minimum, m_maximum));
}

int AntSlider::normalizeValue(int value) const
{
    return std::clamp(steppedValue(value), m_minimum, m_maximum);
}

int AntSlider::steppedValue(int value) const
{
    if (m_singleStep <= 1)
    {
        return std::clamp(value, m_minimum, m_maximum);
    }

    const qint64 offset = static_cast<qint64>(value) - static_cast<qint64>(m_minimum);
    const qint64 steps = std::llround(static_cast<double>(offset) / static_cast<double>(m_singleStep));
    const qint64 stepped = static_cast<qint64>(m_minimum) + steps * static_cast<qint64>(m_singleStep);
    return clampSliderValue(stepped, m_minimum, m_maximum);
}

void AntSlider::setValueFromUser(int value, bool finalChange)
{
    if (m_rangeMode)
    {
        const int oldStart = m_rangeStart;
        const int oldEnd = m_rangeEnd;
        if (m_activeRangeHandle == 0)
        {
            setRangeValues(std::min(value, m_rangeEnd), m_rangeEnd);
        }
        else
        {
            setRangeValues(m_rangeStart, std::max(value, m_rangeStart));
        }
        const int current = m_activeRangeHandle == 0 ? m_rangeStart : m_rangeEnd;
        if (oldStart != m_rangeStart || oldEnd != m_rangeEnd)
        {
            Q_EMIT sliderMoved(current);
        }
        if (finalChange)
        {
            Q_EMIT changeComplete(current);
        }
        return;
    }

    if (!m_tracking && m_pressed && !finalChange)
    {
        const int position = normalizeValue(value);
        if (position != m_dragValue)
        {
            m_dragValue = position;
            update();
            Q_EMIT sliderMoved(position);
        }
        return;
    }
    const int oldValue = m_value;
    setValue(value);
    if (oldValue != m_value && (m_tracking || value != m_dragValue))
    {
        Q_EMIT sliderMoved(m_value);
    }
    if (finalChange)
    {
        Q_EMIT changeComplete(m_value);
    }
}

void AntSlider::animateHandle(qreal scale)
{
    m_handleAnimation->stop();
    m_handleAnimation->setStartValue(m_handleScale);
    m_handleAnimation->setEndValue(scale);
    m_handleAnimation->start();
}

void AntSlider::animateFocus(qreal progress)
{
    m_focusAnimation->stop();
    m_focusAnimation->setStartValue(m_focusProgress);
    m_focusAnimation->setEndValue(progress);
    m_focusAnimation->start();
}

int AntSlider::activeDisplayValue() const
{
    if (!m_rangeMode)
    {
        return sliderPosition();
    }
    return m_activeRangeHandle == 0 ? m_rangeStart : m_rangeEnd;
}

QPointF AntSlider::activeHandleCenter() const
{
    const Metrics m = metrics();
    return handleRectForValue(m, activeDisplayValue()).center();
}

void AntSlider::updateValueBubble()
{
    if ((!m_pressed && m_hoveredHandle < 0) || !isEnabled())
    {
        return;
    }
    if (!m_valueBubble)
    {
        m_valueBubble = new SliderValueBubble(this);
    }

    auto* bubble = static_cast<SliderValueBubble*>(m_valueBubble);
    const int display = !m_pressed && m_rangeMode && m_hoveredHandle >= 0
        ? (m_hoveredHandle == 0 ? m_rangeStart : m_rangeEnd) : activeDisplayValue();
    bubble->setText(QString::number(display));
    bubble->adjustSize();

    const QPoint globalCenter = mapToGlobal(handleRectForValue(metrics(), display).center().toPoint());
    constexpr int margin = AntPopupShadow::Margin;
    const QSize visibleSize = bubble->size() - QSize(2 * margin, 2 * margin);
    QPoint topLeft;
    if (m_orientation == Qt::Vertical)
    {
        topLeft = QPoint(globalCenter.x() + 12, globalCenter.y() - visibleSize.height() / 2);
    }
    else
    {
        topLeft = QPoint(globalCenter.x() - visibleSize.width() / 2, globalCenter.y() - visibleSize.height() - 10);
    }

    if (QScreen* screen = this->screen())
    {
        const QRect available = screen->availableGeometry();
        topLeft.setX(qBound(available.left() + 4, topLeft.x(), available.right() - visibleSize.width() - 4));
        topLeft.setY(qBound(available.top() + 4, topLeft.y(), available.bottom() - visibleSize.height() - 4));
    }

    bubble->move(topLeft - QPoint(margin, margin));
    if (!bubble->isVisible())
    {
        bubble->show();
    }
}

void AntSlider::hideValueBubble()
{
    if (m_valueBubble)
    {
        m_valueBubble->hide();
    }
}

void AntSlider::updateCursor()
{
    setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

QRect AntSlider::sliderValueDirtyRect(int oldValue, int newValue, qreal oldScale) const
{
    const LayoutCache& cache = layoutCache();
    QRectF dirty = cache.grooveRect.adjusted(-cache.metrics.dotSize, -cache.metrics.dotSize,
                                             cache.metrics.dotSize, cache.metrics.dotSize);
    dirty = dirty.united(cachedHandleRectForValue(cache, oldValue));
    dirty = dirty.united(cachedHandleRectForValue(cache, newValue));
    dirty = dirty.united(cache.trackRect);
    if (oldScale > 0.0)
    {
        const qreal currentScale = m_handleScale;
        auto* self = const_cast<AntSlider*>(this);
        self->m_handleScale = std::clamp(oldScale, 1.0, 1.2);
        const QRectF oldScaleRect = handleRectForValue(cache.metrics, oldValue);
        self->m_handleScale = currentScale;
        dirty = dirty.united(oldScaleRect);
    }
    for (const MarkLayout& mark : cache.markLayouts)
    {
        const bool between = (mark.value >= std::min(oldValue, newValue) && mark.value <= std::max(oldValue, newValue));
        if (between)
        {
            dirty = dirty.united(QRectF(mark.center.x() - cache.metrics.dotSize,
                                        mark.center.y() - cache.metrics.dotSize,
                                        cache.metrics.dotSize * 2,
                                        cache.metrics.dotSize * 2));
        }
    }
    return dirty.toAlignedRect().adjusted(-8, -8, 8, 8).intersected(rect());
}

QRect AntSlider::sliderRangeDirtyRect(int oldStart, int oldEnd, int newStart, int newEnd) const
{
    const LayoutCache& cache = layoutCache();
    QRectF dirty = cache.grooveRect.adjusted(-cache.metrics.dotSize, -cache.metrics.dotSize,
                                             cache.metrics.dotSize, cache.metrics.dotSize);
    dirty = dirty.united(cachedHandleRectForValue(cache, oldStart));
    dirty = dirty.united(cachedHandleRectForValue(cache, oldEnd));
    dirty = dirty.united(cachedHandleRectForValue(cache, newStart));
    dirty = dirty.united(cachedHandleRectForValue(cache, newEnd));
    dirty = dirty.united(cache.trackRect);
    const int low = std::min(std::min(oldStart, oldEnd), std::min(newStart, newEnd));
    const int high = std::max(std::max(oldStart, oldEnd), std::max(newStart, newEnd));
    for (const MarkLayout& mark : cache.markLayouts)
    {
        if (mark.value >= low && mark.value <= high)
        {
            dirty = dirty.united(QRectF(mark.center.x() - cache.metrics.dotSize,
                                        mark.center.y() - cache.metrics.dotSize,
                                        cache.metrics.dotSize * 2,
                                        cache.metrics.dotSize * 2));
        }
    }
    return dirty.toAlignedRect().adjusted(-8, -8, 8, 8).intersected(rect());
}

QRect AntSlider::sliderFocusDirtyRect() const
{
    const LayoutCache& cache = layoutCache();
    return cachedHandleRectForValue(cache, activeDisplayValue())
        .adjusted(-12, -12, 12, 12)
        .toAlignedRect()
        .intersected(rect());
}

void AntSlider::updateSliderRegion(const QRect& dirty, const QString& mode)
{
    QRect updateRect = dirty;
    if (!updateRect.isValid() || updateRect.isEmpty())
    {
        updateRect = rect();
    }
    ++m_regionUpdateCount;
    setProperty("antSliderLastUpdateMode", mode);
    syncSliderPerfCounters();
    update(updateRect);
}

void AntSlider::invalidateLayoutCache() const
{
    m_layoutCache.valid = false;
    syncSliderPerfCounters();
}

void AntSlider::syncSliderPerfCounters() const
{
    auto* self = const_cast<AntSlider*>(this);
    self->setProperty("antSliderLayoutBuildCount", m_layoutBuildCount);
    self->setProperty("antSliderMetricsResolveCount", m_metricsResolveCount);
    self->setProperty("antSliderSizeHintResolveCount", m_sizeHintResolveCount);
    self->setProperty("antSliderRegionUpdateCount", m_regionUpdateCount);
    self->setProperty("antSliderHandleRegionUpdateCount", m_handleRegionUpdateCount);
    self->setProperty("antSliderFocusRegionUpdateCount", m_focusRegionUpdateCount);
}
