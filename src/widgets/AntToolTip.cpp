#include "AntToolTip.h"

#include <QApplication>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QTimer>

#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "styles/AntPopupShadow_p.h"
#include "styles/AntToolTipStyle.h"

namespace
{
QRect availableScreenGeometryFor(const QWidget* widget)
{
    if (widget)
    {
        if (QScreen* screen = widget->screen())
        {
            return screen->availableGeometry();
        }
    }
    if (QScreen* screen = QGuiApplication::primaryScreen())
    {
        return screen->availableGeometry();
    }
    return QRect(0, 0, 1280, 720);
}

bool isTopPlacement(Ant::Placement placement)
{
    return placement == Ant::Placement::Top
        || placement == Ant::Placement::TopLeft
        || placement == Ant::Placement::TopRight;
}

bool isBottomPlacement(Ant::Placement placement)
{
    return placement == Ant::Placement::Bottom
        || placement == Ant::Placement::BottomLeft
        || placement == Ant::Placement::BottomRight;
}
}

AntToolTip::AntToolTip(QWidget* parent)
    : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint |
                      Qt::WindowTransparentForInput)
{
    installAntStyle<AntToolTipStyle>(this);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    m_openTimer = new QTimer(this);
    m_openTimer->setSingleShot(true);
    connect(m_openTimer, &QTimer::timeout, this, &AntToolTip::showTooltip);
    m_closeTimer = new QTimer(this);
    m_closeTimer->setSingleShot(true);
    connect(m_closeTimer, &QTimer::timeout, this, &AntToolTip::hideTooltip);

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateToolTipLayout();
        invalidateToolTipPosition();
        if (isVisible())
        {
            updatePosition();
        }
        requestToolTipUpdate(rect(), QStringLiteral("theme"));
    });

    syncToolTipPerfCounters();
}

AntToolTip::~AntToolTip()
{
    uninstallTarget();
}

QString AntToolTip::title() const
{
    return m_title;
}

void AntToolTip::setTitle(const QString& title)
{
    if (m_title == title)
    {
        return;
    }
    m_title = title;
    invalidateToolTipLayout();
    invalidateToolTipPosition();
    if (m_title.trimmed().isEmpty())
        hideTooltip();
    else if (isVisible())
        updatePosition();
    else
    {
        adjustSize();
        if (m_pointerOver || m_keyboardFocus)
            maybeStartOpenTimer();
    }
    requestToolTipUpdate(rect(), QStringLiteral("title"));
    Q_EMIT titleChanged(m_title);
}

Ant::Placement AntToolTip::placement() const
{
    return m_placement;
}

Ant::Placement AntToolTip::renderPlacement() const
{
    return m_renderPlacement;
}

void AntToolTip::setPlacement(Ant::Placement placement)
{
    if (m_placement == placement)
    {
        return;
    }
    m_placement = placement;
    m_renderPlacement = placement;
    invalidateToolTipLayout();
    invalidateToolTipPosition();
    if (isVisible())
    {
        updatePosition();
    }
    requestToolTipUpdate(rect(), QStringLiteral("placement"));
    Q_EMIT placementChanged(m_placement);
}

QColor AntToolTip::color() const
{
    return m_color;
}

void AntToolTip::setColor(const QColor& color)
{
    if (m_color == color)
    {
        return;
    }
    m_color = color;
    invalidateToolTipLayout();
    requestToolTipUpdate(rect(), QStringLiteral("color"));
    Q_EMIT colorChanged(m_color);
}

bool AntToolTip::arrowVisible() const
{
    return m_arrowVisible;
}

void AntToolTip::setArrowVisible(bool visible)
{
    if (m_arrowVisible == visible)
    {
        return;
    }
    m_arrowVisible = visible;
    invalidateToolTipLayout();
    invalidateToolTipPosition();
    if (isVisible())
        updatePosition();
    else
        adjustSize();
    requestToolTipUpdate(rect(), QStringLiteral("arrow"));
    Q_EMIT arrowVisibleChanged(m_arrowVisible);
}

void AntToolTip::setCloseDelay(int delayMs)
{
    delayMs = qMax(0, delayMs);
    if (m_closeDelay == delayMs)
        return;
    m_closeDelay = delayMs;
    if (m_closeTimer->isActive())
        m_closeTimer->start(delayMs);
    Q_EMIT closeDelayChanged(delayMs);
}

int AntToolTip::openDelay() const
{
    return m_openDelay;
}

void AntToolTip::setOpenDelay(int delayMs)
{
    delayMs = qMax(0, delayMs);
    if (m_openDelay == delayMs)
    {
        return;
    }
    m_openDelay = delayMs;
    if (m_openTimer->isActive())
        m_openTimer->start(delayMs);
    Q_EMIT openDelayChanged(m_openDelay);
}

QWidget* AntToolTip::target() const
{
    return m_target.data();
}

void AntToolTip::setTarget(QWidget* target)
{
    if (m_target == target)
    {
        return;
    }
    uninstallTarget();
    installTarget(target);
}

void AntToolTip::showTooltip()
{
    if (!m_target || !m_target->isVisible() || m_title.trimmed().isEmpty())
    {
        return;
    }
    m_openTimer->stop();
    m_closeTimer->stop();
    syncToolTipPerfCounters();
    if (AntPopupMotion::isClosing(this))
    {
        AntPopupMotion::stop(this);
        invalidateToolTipPosition();
    }
    updatePosition();
    if (isVisible())
        return;
    AntPopupMotion::show(this, AntPopupMotion::fromTooltipPlacement(m_renderPlacement));
}

void AntToolTip::hideTooltip()
{
    m_openTimer->stop();
    m_closeTimer->stop();
    syncToolTipPerfCounters();
    if (AntPopupMotion::isClosing(this))
        return;
    AntPopupMotion::hide(this, AntPopupMotion::fromTooltipPlacement(m_renderPlacement));
}

QSize AntToolTip::sizeHint() const
{
    return tooltipLayout().sizeHint;
}

QSize AntToolTip::minimumSizeHint() const
{
    return tooltipLayout().minimumSizeHint;
}

bool AntToolTip::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_host && isVisible() && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
        updatePosition();
    if (watched == m_target)
    {
        switch (event->type())
        {
        case QEvent::Enter:
            m_pointerOver = true;
            maybeStartOpenTimer();
            break;
        case QEvent::FocusIn:
        {
            const auto reason = static_cast<QFocusEvent*>(event)->reason();
            m_keyboardFocus = reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason
                || reason == Qt::ShortcutFocusReason;
            if (m_keyboardFocus)
                maybeStartOpenTimer();
            break;
        }
        case QEvent::Leave:
        case QEvent::FocusOut:
            if (event->type() == QEvent::Leave)
                m_pointerOver = false;
            else
                m_keyboardFocus = false;
            if (!m_pointerOver && !m_keyboardFocus)
            {
                m_openTimer->stop();
                if (isVisible())
                    m_closeTimer->start(m_closeDelay);
                syncToolTipPerfCounters();
            }
            break;
        case QEvent::KeyPress:
            if (static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape)
                hideTooltip();
            break;
        case QEvent::Hide:
            m_keyboardFocus = false;
            m_pointerOver = false;
            hideTooltip();
            break;
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::MouseMove:
            if (isVisible())
                updatePosition();
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntToolTip::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntToolTip::hideEvent(QHideEvent* event)
{
    m_openTimer->stop();
    m_closeTimer->stop();
    invalidateToolTipPosition();
    syncToolTipPerfCounters();
    QWidget::hideEvent(event);
}

void AntToolTip::mousePressEvent(QMouseEvent* event)
{
    hideTooltip();
    QWidget::mousePressEvent(event);
}

AntToolTip::Metrics AntToolTip::metrics() const
{
    Metrics m;
    if (m_target && isWindow())
        m.shadow = AntPopupShadow::Margin;
    return m;
}

const AntToolTip::ToolTipLayoutCache& AntToolTip::tooltipLayout() const
{
    const auto& token = antTheme->tokens();
    if (m_layoutCache.valid &&
        m_layoutCache.widgetSize == size() &&
        m_layoutCache.font == font() &&
        m_layoutCache.themeMode == antTheme->themeMode() &&
        m_layoutCache.tokenFontSize == token.fontSize &&
        m_layoutCache.tokenBorderRadius == token.borderRadius &&
        m_layoutCache.title == m_title &&
        m_layoutCache.customColor == m_color &&
        m_layoutCache.arrowVisible == m_arrowVisible &&
        m_layoutCache.renderPlacement == m_renderPlacement)
    {
        ++m_layoutCacheHitCount;
        syncToolTipPerfCounters();
        return m_layoutCache;
    }

    ++m_layoutBuildCount;
    ToolTipLayoutCache cache;
    cache.valid = true;
    cache.widgetSize = size();
    cache.font = font();
    cache.themeMode = antTheme->themeMode();
    cache.tokenFontSize = token.fontSize;
    cache.tokenBorderRadius = token.borderRadius;
    cache.title = m_title;
    cache.customColor = m_color;
    cache.arrowVisible = m_arrowVisible;
    cache.renderPlacement = m_renderPlacement;
    cache.metrics = metrics();
    cache.minimumSizeHint = QSize(48, 28);

    QFont textFont = font();
    textFont.setPixelSize(token.fontSize);
    QFontMetrics fm(textFont);
    const int availableWidth = cache.metrics.maxWidth - 2 * cache.metrics.paddingX;
    const QRect measuredText = fm.boundingRect(QRect(0, 0, availableWidth, 1000),
                                               Qt::TextWordWrap | Qt::TextWrapAnywhere, m_title);
    const int arrow = m_arrowVisible ? cache.metrics.arrowSize : 0;
    const int shadow = cache.metrics.shadow;
    const bool side = m_renderPlacement == Ant::Placement::Left || m_renderPlacement == Ant::Placement::Right;
    const int minWidth = 2 * (token.borderRadius + cache.metrics.arrowSize);
    const int textWidth = qMin(availableWidth, measuredText.width());
    const int lines = qBound(1, qRound(qreal(measuredText.height()) / fm.lineSpacing()), 100);
    const int textHeight = lines * qRound(token.fontSize * token.lineHeight);
    cache.sizeHint = QSize(qMax(minWidth, textWidth + 2 * cache.metrics.paddingX) + (side ? arrow : 0) + 2 * shadow,
                           qMax(token.controlHeight, textHeight + 2 * cache.metrics.paddingY) + (side ? 0 : arrow) + 2 * shadow);
    const QRect fullRect = QRect(QPoint(), size().isEmpty() ? cache.sizeHint : size()).adjusted(shadow, shadow, -shadow, -shadow);
    if (!m_arrowVisible)
    {
        cache.bubbleRect = fullRect;
    }
    else if (isTopPlacement(m_renderPlacement))
    {
        cache.bubbleRect = fullRect.adjusted(0, 0, 0, -cache.metrics.arrowSize);
    }
    else if (isBottomPlacement(m_renderPlacement))
    {
        cache.bubbleRect = fullRect.adjusted(0, cache.metrics.arrowSize, 0, 0);
    }
    else if (m_renderPlacement == Ant::Placement::Left)
    {
        cache.bubbleRect = fullRect.adjusted(0, 0, -cache.metrics.arrowSize, 0);
    }
    else
    {
        cache.bubbleRect = fullRect.adjusted(cache.metrics.arrowSize, 0, 0, 0);
    }

    const QRect& bubble = cache.bubbleRect;
    if (m_arrowVisible)
    {
        const int arrowSize = cache.metrics.arrowSize;
        switch (m_renderPlacement)
        {
        case Ant::Placement::Top:
            cache.arrowPolygon = QPolygonF({QPointF(fullRect.left() + fullRect.width() / 2.0 - arrowSize, bubble.bottom()),
                                            QPointF(fullRect.left() + fullRect.width() / 2.0 + arrowSize, bubble.bottom()),
                                            QPointF(fullRect.left() + fullRect.width() / 2.0, fullRect.bottom())});
            break;
        case Ant::Placement::TopLeft:
            cache.arrowPolygon = QPolygonF({QPointF(bubble.left() + 18 - arrowSize, bubble.bottom()),
                                            QPointF(bubble.left() + 18 + arrowSize, bubble.bottom()),
                                            QPointF(bubble.left() + 18, fullRect.bottom())});
            break;
        case Ant::Placement::TopRight:
            cache.arrowPolygon = QPolygonF({QPointF(bubble.right() - 18 - arrowSize, bubble.bottom()),
                                            QPointF(bubble.right() - 18 + arrowSize, bubble.bottom()),
                                            QPointF(bubble.right() - 18, fullRect.bottom())});
            break;
        case Ant::Placement::Bottom:
            cache.arrowPolygon = QPolygonF({QPointF(fullRect.left() + fullRect.width() / 2.0 - arrowSize, bubble.top()),
                                            QPointF(fullRect.left() + fullRect.width() / 2.0 + arrowSize, bubble.top()),
                                            QPointF(fullRect.left() + fullRect.width() / 2.0, fullRect.top())});
            break;
        case Ant::Placement::BottomLeft:
            cache.arrowPolygon = QPolygonF({QPointF(bubble.left() + 18 - arrowSize, bubble.top()),
                                            QPointF(bubble.left() + 18 + arrowSize, bubble.top()),
                                            QPointF(bubble.left() + 18, fullRect.top())});
            break;
        case Ant::Placement::BottomRight:
            cache.arrowPolygon = QPolygonF({QPointF(bubble.right() - 18 - arrowSize, bubble.top()),
                                            QPointF(bubble.right() - 18 + arrowSize, bubble.top()),
                                            QPointF(bubble.right() - 18, fullRect.top())});
            break;
        case Ant::Placement::Left:
            cache.arrowPolygon = QPolygonF({QPointF(bubble.right(), fullRect.top() + fullRect.height() / 2.0 - arrowSize),
                                            QPointF(bubble.right(), fullRect.top() + fullRect.height() / 2.0 + arrowSize),
                                            QPointF(fullRect.right(), fullRect.top() + fullRect.height() / 2.0)});
            break;
        case Ant::Placement::Right:
        default:
            cache.arrowPolygon = QPolygonF({QPointF(bubble.left(), fullRect.top() + fullRect.height() / 2.0 - arrowSize),
                                            QPointF(bubble.left(), fullRect.top() + fullRect.height() / 2.0 + arrowSize),
                                            QPointF(fullRect.left(), fullRect.top() + fullRect.height() / 2.0)});
            break;
        }
    }

    cache.textRect = cache.bubbleRect.adjusted(cache.metrics.paddingX,
                                               cache.metrics.paddingY,
                                               -cache.metrics.paddingX,
                                               -cache.metrics.paddingY);
    cache.bubbleColor = bubbleColor();
    cache.textColor = textColor();

    m_layoutCache = cache;
    syncToolTipPerfCounters();
    return m_layoutCache;
}

void AntToolTip::invalidateToolTipLayout() const
{
    m_layoutCache.valid = false;
}

void AntToolTip::invalidateToolTipPosition()
{
    m_positionCacheValid = false;
}

QRect AntToolTip::bubbleRect() const
{
    return tooltipLayout().bubbleRect;
}

QPolygonF AntToolTip::arrowPolygon() const
{
    return tooltipLayout().arrowPolygon;
}

QColor AntToolTip::bubbleColor() const
{
    if (m_color.isValid())
    {
        return m_color;
    }
    return antTheme->isDarkMode() ? QColor("#424242") : QColor(0, 0, 0, 217);
}

QColor AntToolTip::textColor() const
{
    if (m_color.isValid())
    {
        return m_color.lightnessF() > 0.6 ? QColor(Qt::black) : QColor(Qt::white);
    }
    return QColor(Qt::white);
}

Ant::Placement AntToolTip::resolvedPlacement(const QRect& targetRect, const QRect& screenRect, const QSize& tipSize) const
{
    // Flip only if the visible bubble and arrow would leave the screen.
    const int gap = metrics().gap - 2 * metrics().shadow;

    switch (m_placement)
    {
    case Ant::Placement::Top:
    case Ant::Placement::TopLeft:
    case Ant::Placement::TopRight:
        if (targetRect.top() - gap - tipSize.height() < screenRect.top())
        {
            return m_placement == Ant::Placement::TopLeft ? Ant::Placement::BottomLeft :
                   m_placement == Ant::Placement::TopRight ? Ant::Placement::BottomRight :
                                                                    Ant::Placement::Bottom;
        }
        break;
    case Ant::Placement::Bottom:
    case Ant::Placement::BottomLeft:
    case Ant::Placement::BottomRight:
        if (targetRect.bottom() + 1 + gap + tipSize.height() > screenRect.bottom())
        {
            return m_placement == Ant::Placement::BottomLeft ? Ant::Placement::TopLeft :
                   m_placement == Ant::Placement::BottomRight ? Ant::Placement::TopRight :
                                                                       Ant::Placement::Top;
        }
        break;
    case Ant::Placement::Left:
        if (targetRect.left() - gap - tipSize.width() < screenRect.left())
        {
            return Ant::Placement::Right;
        }
        break;
    case Ant::Placement::Right:
        if (targetRect.right() + 1 + gap + tipSize.width() > screenRect.right())
        {
            return Ant::Placement::Left;
        }
        break;
    }
    return m_placement;
}

QPoint AntToolTip::tooltipTopLeft(const QRect& targetRect,
                                  const QSize& tooltipSize,
                                  Ant::Placement placement) const
{
    const int gap = metrics().gap - metrics().shadow;
    switch (placement)
    {
    case Ant::Placement::Top:
        return QPoint(targetRect.x() + (targetRect.width() - tooltipSize.width()) / 2, targetRect.top() - tooltipSize.height() - gap);
    case Ant::Placement::TopLeft:
        return QPoint(targetRect.left() - metrics().shadow, targetRect.top() - tooltipSize.height() - gap);
    case Ant::Placement::TopRight:
        return QPoint(targetRect.right() + 1 + metrics().shadow - tooltipSize.width(), targetRect.top() - tooltipSize.height() - gap);
    case Ant::Placement::Bottom:
        return QPoint(targetRect.x() + (targetRect.width() - tooltipSize.width()) / 2, targetRect.bottom() + 1 + gap);
    case Ant::Placement::BottomLeft:
        return QPoint(targetRect.left() - metrics().shadow, targetRect.bottom() + 1 + gap);
    case Ant::Placement::BottomRight:
        return QPoint(targetRect.right() + 1 + metrics().shadow - tooltipSize.width(), targetRect.bottom() + 1 + gap);
    case Ant::Placement::Left:
        return QPoint(targetRect.left() - tooltipSize.width() - gap, targetRect.y() + (targetRect.height() - tooltipSize.height()) / 2);
    case Ant::Placement::Right:
    default:
        return QPoint(targetRect.right() + 1 + gap, targetRect.y() + (targetRect.height() - tooltipSize.height()) / 2);
    }
}

void AntToolTip::updatePosition()
{
    if (!m_target)
    {
        return;
    }

    const QRect targetRect(m_target->mapToGlobal(QPoint(0, 0)), m_target->size());
    const QRect screenRect = availableScreenGeometryFor(m_target);
    const QSize tooltipSize = sizeHint();
    const Ant::Placement placement = resolvedPlacement(targetRect, screenRect, tooltipSize);
    QPoint topLeft = tooltipTopLeft(targetRect, tooltipSize, placement);

    const int inset = 4 - metrics().shadow;
    topLeft.setX(qBound(screenRect.left() + inset, topLeft.x(),
                        qMax(screenRect.left() + inset, screenRect.right() + 1 - tooltipSize.width() - inset)));
    topLeft.setY(qBound(screenRect.top() + inset, topLeft.y(),
                        qMax(screenRect.top() + inset, screenRect.bottom() + 1 - tooltipSize.height() - inset)));

    if (m_positionCacheValid &&
        m_lastTargetRect == targetRect &&
        m_lastScreenRect == screenRect &&
        m_lastTooltipSize == tooltipSize &&
        m_lastTooltipTopLeft == topLeft &&
        m_lastPositionPlacement == placement)
    {
        ++m_positionSkipCount;
        syncToolTipPerfCounters();
        return;
    }

    const bool placementChanged = m_renderPlacement != placement;
    m_renderPlacement = placement;
    if (placementChanged)
    {
        invalidateToolTipLayout();
    }

    m_lastTargetRect = targetRect;
    m_lastScreenRect = screenRect;
    m_lastTooltipSize = tooltipSize;
    m_lastTooltipTopLeft = topLeft;
    m_lastPositionPlacement = placement;
    m_positionCacheValid = true;
    ++m_positionApplyCount;
    if (isVisible() && !AntPopupMotion::isClosing(this))
        AntPopupMotion::stop(this);
    setGeometry(QRect(topLeft, tooltipSize));
    syncToolTipPerfCounters();
}

void AntToolTip::requestToolTipUpdate(const QRect& region, const QString& mode)
{
    m_lastUpdateMode = mode;
    ++m_regionUpdateCount;
    syncToolTipPerfCounters();

    if (region.isValid() && !region.isEmpty())
    {
        update(region);
        return;
    }
    update();
}

void AntToolTip::maybeStartOpenTimer()
{
    m_closeTimer->stop();
    if (AntPopupMotion::isClosing(this))
    {
        showTooltip();
        return;
    }
    if (m_title.trimmed().isEmpty())
    {
        ++m_openTimerSkipCount;
        syncToolTipPerfCounters();
        return;
    }
    if (isVisible() || m_openTimer->isActive())
    {
        ++m_openTimerSkipCount;
        syncToolTipPerfCounters();
        return;
    }
    ++m_openTimerStartCount;
    m_openTimer->start(m_openDelay);
    syncToolTipPerfCounters();
}

void AntToolTip::syncToolTipPerfCounters() const
{
    auto* self = const_cast<AntToolTip*>(this);
    self->setProperty("antToolTipLayoutBuildCount", m_layoutBuildCount);
    self->setProperty("antToolTipLayoutCacheHitCount", m_layoutCacheHitCount);
    self->setProperty("antToolTipPositionApplyCount", m_positionApplyCount);
    self->setProperty("antToolTipPositionSkipCount", m_positionSkipCount);
    self->setProperty("antToolTipOpenTimerStartCount", m_openTimerStartCount);
    self->setProperty("antToolTipOpenTimerSkipCount", m_openTimerSkipCount);
    self->setProperty("antToolTipOpenTimerActive", m_openTimer && m_openTimer->isActive());
    self->setProperty("antToolTipRegionUpdateCount", m_regionUpdateCount);
    self->setProperty("antToolTipLastUpdateMode", m_lastUpdateMode);
}

void AntToolTip::installTarget(QWidget* target)
{
    m_target = target;
    invalidateToolTipLayout();
    if (m_target)
    {
        m_target->installEventFilter(this);
        if (m_target->window() != m_target)
        {
            m_host = m_target->window();
            m_host->installEventFilter(this);
        }
        m_targetDestroyedConnection = connect(m_target.data(), &QObject::destroyed, this, [this]() {
            m_target = nullptr;
            uninstallTarget();
        });
    }
    invalidateToolTipPosition();
    syncToolTipPerfCounters();
}

void AntToolTip::uninstallTarget()
{
    m_pointerOver = false;
    m_keyboardFocus = false;
    m_openTimer->stop();
    m_closeTimer->stop();
    if (m_host)
        m_host->removeEventFilter(this);
    m_host = nullptr;
    if (isVisible())
    {
        AntPopupMotion::stop(this);
        hide();
    }
    if (m_target)
    {
        m_target->removeEventFilter(this);
    }
    QObject::disconnect(m_targetDestroyedConnection);
    m_targetDestroyedConnection = {};
    m_target = nullptr;
    invalidateToolTipLayout();
    invalidateToolTipPosition();
    syncToolTipPerfCounters();
}
