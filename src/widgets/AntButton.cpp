#include "AntButton.h"

#include <QCursor>
#include <QEvent>
#include <QFocusEvent>
#include <QHideEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QShowEvent>
#include <QStyleOptionButton>

#include "../styles/AntButtonStyle.h"
#include "core/AntThemeRefresh_p.h"
#include "core/AntFocusRing_p.h"
#include "core/AntTheme.h"
#include "core/AntWave.h"

AntButton::AntButton(QWidget* parent)
    : QPushButton(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    // AntButton 绘制整个控件，布局时不能扣除 macOS 原生按钮的透明边距。
    setAttribute(Qt::WA_LayoutUsesWidgetRect);
    // macOS 原生焦点框会画在按钮文字外圈，与 Ant 只在键盘导航时显示的自绘焦点环冲突。
    setAttribute(Qt::WA_MacShowFocusRect, false);

    auto* buttonStyle = new AntButtonStyle(style());
    buttonStyle->setParent(this);
    setStyle(buttonStyle);

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        updateGeometryFromState(false);
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        update();
    });
    // Button 的 motionDurationMid / motionEaseInOut。两个分量分别是 hover 与 active 的权重。
    QEasingCurve easing(QEasingCurve::BezierSpline);
    easing.addCubicBezierSegment(QPointF(0.645, 0.045), QPointF(0.355, 1), QPointF(1, 1));
    m_transition.setEasingCurve(easing);
    m_transition.setDuration(200);
    m_transition.setStartValue(QPointF());
    m_transition.setEndValue(QPointF());
    connect(&m_transition, &QVariantAnimation::valueChanged, this, [this]() { update(); });
    connect(this, &QPushButton::pressed, this, &AntButton::animateState);
    connect(this, &QPushButton::released, this, &AntButton::animateState);
    connect(this, &QPushButton::clicked, this, [this]() {
        if (m_loading || m_buttonType == Ant::ButtonType::Text || m_buttonType == Ant::ButtonType::Link)
            return;
        QTimer::singleShot(0, this, [this]() {
            if (!isVisible() || !isEnabled() || m_loading)
                return;
            AntWave::triggerRect(this, rect(), waveColor(), cornerRadius(metrics()));
        });
    });
    m_spinner.setInterval(16);
    m_spinner.setStep(6);
    connect(&m_spinner, &AntSpinner::ticked, this, [this]() {
        updateSpinnerRegion();
    });

    updateCursorState();
    updateGeometryFromState();
    syncButtonPerfCounters();
}

AntButton::AntButton(const QString& text, QWidget* parent)
    : AntButton(parent)
{
    setText(text);
}

Ant::ButtonType AntButton::buttonType() const { return m_buttonType; }

void AntButton::setButtonType(Ant::ButtonType type)
{
    if (m_buttonType == type)
        return;
    m_buttonType = type;
    updateGeometryFromState();
    update();
    Q_EMIT buttonTypeChanged(m_buttonType);
}

Ant::Size AntButton::size() const { return m_size; }

void AntButton::setSize(Ant::Size size)
{
    if (m_size == size)
        return;
    m_size = size;
    updateGeometryFromState();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT buttonSizeChanged(m_size);
}

Ant::ButtonShape AntButton::buttonShape() const { return m_buttonShape; }

void AntButton::setButtonShape(Ant::ButtonShape shape)
{
    if (m_buttonShape == shape)
        return;
    m_buttonShape = shape;
    updateGeometryFromState();
    update();
    Q_EMIT buttonShapeChanged(m_buttonShape);
}

bool AntButton::autoInsertSpace() const { return m_autoInsertSpace; }

void AntButton::setAutoInsertSpace(bool enabled)
{
    if (m_autoInsertSpace == enabled)
        return;
    m_autoInsertSpace = enabled;
    updateGeometry();
    update();
    Q_EMIT autoInsertSpaceChanged(enabled);
}

bool AntButton::isLoading() const { return m_loading; }

void AntButton::setLoading(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    if (loading && isDown())
    {
        setDown(false);
        animateState();
    }
    updateCursorState();
    updateSpinnerTimer();
    updateGeometryFromState();
    update();
    Q_EMIT loadingChanged(m_loading);
}

bool AntButton::isDanger() const { return m_danger; }

void AntButton::setDanger(bool danger)
{
    if (m_danger == danger)
        return;
    m_danger = danger;
    updateFocusFrame();
    update();
    Q_EMIT dangerChanged(m_danger);
}

bool AntButton::isGhost() const { return m_ghost; }

void AntButton::setGhost(bool ghost)
{
    if (m_ghost == ghost)
        return;
    m_ghost = ghost;
    updateFocusFrame();
    update();
    Q_EMIT ghostChanged(m_ghost);
}

bool AntButton::isBlock() const { return m_block; }

void AntButton::setBlock(bool block)
{
    if (m_block == block)
        return;
    m_block = block;
    setSizePolicy(block ? QSizePolicy::Expanding : QSizePolicy::Minimum, QSizePolicy::Fixed);
    updateGeometry();
    Q_EMIT blockChanged(m_block);
}

Ant::IconType AntButton::buttonIconType() const { return m_buttonIconType; }

void AntButton::setButtonIconType(Ant::IconType iconType)
{
    const bool hadName = !m_buttonIconName.isEmpty();
    const bool changed = m_buttonIconType != iconType;
    if (!changed && !hadName)
        return;
    m_buttonIconName.clear();
    m_buttonIconType = iconType;
    updateGeometryFromState();
    update();
    if (hadName)
        Q_EMIT buttonIconNameChanged(m_buttonIconName);
    if (changed)
        Q_EMIT buttonIconTypeChanged(m_buttonIconType);
}

void AntButton::setButtonIconName(const QString& name)
{
    const QString trimmed = name.trimmed();
    const bool hadType = m_buttonIconType != Ant::IconType::None;
    const bool changed = m_buttonIconName != trimmed;
    if (!changed && !hadType)
        return;
    m_buttonIconType = Ant::IconType::None;
    m_buttonIconName = trimmed;
    updateGeometryFromState();
    update();
    if (hadType)
        Q_EMIT buttonIconTypeChanged(m_buttonIconType);
    if (changed)
        Q_EMIT buttonIconNameChanged(m_buttonIconName);
}

QColor AntButton::buttonIconColor() const { return m_buttonIconColor; }

void AntButton::setButtonIconColor(const QColor& color)
{
    if (m_buttonIconColor == color)
        return;
    m_buttonIconColor = color;
    update();
    Q_EMIT buttonIconColorChanged(m_buttonIconColor);
}

Ant::IconPlacement AntButton::iconPlacement() const { return m_iconPlacement; }

void AntButton::setIconPlacement(Ant::IconPlacement placement)
{
    if (m_iconPlacement == placement)
        return;
    m_iconPlacement = placement;
    updateGeometry();
    update();
    Q_EMIT iconPlacementChanged(m_iconPlacement);
}

QSize AntButton::sizeHint() const
{
    QStyleOptionButton option;
    option.initFrom(this);
    option.text = text();
    return style()->sizeFromContents(QStyle::CT_PushButton, &option, QSize(), this);
}

QSize AntButton::minimumSizeHint() const
{
    return sizeHint();
}

bool AntButton::event(QEvent* event)
{
    if (m_loading && event->type() == QEvent::Shortcut)
    {
        event->accept();
        return true;
    }
    return QPushButton::event(event);
}

void AntButton::animateState()
{
    const QPointF target = isDown() ? QPointF(0, 1) : QPointF(m_hovered ? 1 : 0, 0);
    const QPointF current = m_transition.currentValue().toPointF();
    m_transition.stop();
    m_transition.setStartValue(current);
    m_transition.setEndValue(target);
    if (current != target && isVisible() && isEnabled())
        m_transition.start();
    else
        m_transition.setCurrentTime(m_transition.duration());
}

void AntButton::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    animateState();
    update();
}

void AntButton::enterEvent(AntEnterEvent* event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    setHovered(hitButton(event->position().toPoint()));
#else
    setHovered(hitButton(mapFromGlobal(QCursor::pos())));
#endif
    QPushButton::enterEvent(event);
}

void AntButton::leaveEvent(QEvent* event)
{
    setHovered(false);
    QPushButton::leaveEvent(event);
}

void AntButton::mouseMoveEvent(QMouseEvent* event)
{
    setHovered(hitButton(event->pos()));
    if (m_loading && event->buttons().testFlag(Qt::LeftButton))
    {
        event->accept();
        return;
    }
    QPushButton::mouseMoveEvent(event);
}

void AntButton::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && hitButton(event->pos()))
    {
        m_focusVisible = false;
        updateFocusFrame();
        update();
        if (m_loading)
        {
            event->accept();
            return;
        }
    }
    QPushButton::mousePressEvent(event);
}

void AntButton::keyPressEvent(QKeyEvent* event)
{
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (event->key() == Qt::Key_Space || enter)
    {
        m_focusVisible = true;
        updateFocusFrame();
        update();
        if (m_loading || enter)
        {
            event->accept();
            if (!m_loading && !event->isAutoRepeat())
                click();
            return;
        }
    }
    QPushButton::keyPressEvent(event);
}

void AntButton::focusInEvent(QFocusEvent* event)
{
    const Qt::FocusReason reason = event->reason();
    m_focusVisible = reason == Qt::TabFocusReason
        || reason == Qt::BacktabFocusReason
        || reason == Qt::ShortcutFocusReason;
    update();
    QPushButton::focusInEvent(event);
    updateFocusFrame();
}

void AntButton::focusOutEvent(QFocusEvent* event)
{
    m_focusVisible = false;
    update();
    QPushButton::focusOutEvent(event);
    updateFocusFrame();
}

bool AntButton::hitButton(const QPoint& pos) const
{
    // Native styles can inset the clickable rect for platform button margins.
    return rect().contains(pos);
}

void AntButton::updateFocusFrame()
{
    if (!isVisible())
        return;
    const auto& token = antTheme->tokens();
    QColor shadow = Qt::transparent;
    if (!m_ghost && m_buttonType != Ant::ButtonType::Text && m_buttonType != Ant::ButtonType::Link)
    {
        shadow = m_danger ? token.colorErrorBg
            : m_buttonType == Ant::ButtonType::Primary ? token.colorPrimaryBg : token.colorFillQuaternary;
        if (m_loading)
            shadow.setAlphaF(0.65);
    }
    AntFocusRing::syncButton(m_focusRing, this, m_focusVisible, cornerRadius(metrics()), shadow);
}

void AntButton::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange || event->type() == QEvent::FontChange)
    {
        if (event->type() == QEvent::EnabledChange)
        {
            animateState();
            updateCursorState();
        }
        updateGeometryFromState();
        update();
    }
    QPushButton::changeEvent(event);
}

void AntButton::showEvent(QShowEvent* event)
{
    QPushButton::showEvent(event);
    updateFocusFrame();
    updateSpinnerTimer();
}

void AntButton::hideEvent(QHideEvent* event)
{
    QPushButton::hideEvent(event);
    updateSpinnerTimer();
}

AntButton::Metrics AntButton::metrics() const
{
    const auto& token = antTheme->tokens();
    Metrics m;
    switch (m_size)
    {
    case Ant::Size::Large:
        m.height = token.controlHeightLG;
        m.fontSize = token.fontSizeLG;
        m.paddingX = token.padding - token.lineWidth;
        m.radius = token.borderRadiusLG;
        break;
    case Ant::Size::Small:
        m.height = token.controlHeightSM;
        m.fontSize = token.fontSize;
        m.paddingX = token.paddingXS - token.lineWidth;
        m.radius = token.borderRadiusSM;
        break;
    case Ant::Size::Middle:
        m.height = token.controlHeight;
        m.fontSize = token.fontSize;
        m.paddingX = token.padding - token.lineWidth;
        m.radius = token.borderRadius;
        break;
    }
    m.iconSize = m.fontSize;
    const QVariant radius = antTheme->componentToken(QStringLiteral("Button"), QStringLiteral("borderRadius"));
    if (radius.isValid())
        m.radius = qMax(0, radius.toInt());
    return m;
}

int AntButton::cornerRadius(const Metrics& metrics) const
{
    if (m_buttonShape == Ant::ButtonShape::Circle || m_buttonShape == Ant::ButtonShape::Round)
        return metrics.height / 2;
    return metrics.radius;
}

QString AntButton::displayText() const
{
    QString label = text();
    const auto isHan = [](QChar ch) { return ch.unicode() >= 0x4e00 && ch.unicode() <= 0x9fa5; };
    if (m_autoInsertSpace && !hasButtonIcon()
        && m_buttonType != Ant::ButtonType::Text && m_buttonType != Ant::ButtonType::Link
        && label.size() == 2 && isHan(label.at(0)) && isHan(label.at(1)))
        label.insert(1, QLatin1Char(' '));
    return label;
}

QRectF AntButton::iconRect(const Metrics& m, const QRectF& body, QRectF* textArea) const
{
    // 图标与文字作为一组居中，局部重绘 loading 时也使用同一位置。
    const bool trailing = m_iconPlacement == Ant::IconPlacement::End || m_buttonIconType == Ant::IconType::Down;
    const bool onRight = trailing != isRightToLeft();
    const qreal gap = text().isEmpty() ? 0 : antTheme->tokens().marginXS;
    const qreal labelWidth = qMin<qreal>(QFontMetricsF(font()).horizontalAdvance(displayText()),
                                        qMax<qreal>(0, body.width() - m.iconSize - gap));
    const qreal groupLeft = body.center().x() - (m.iconSize + gap + labelWidth) / 2;
    if (textArea)
        *textArea = body.adjusted(onRight ? 0 : m.iconSize + gap, 0, onRight ? -m.iconSize - gap : 0, 0);
    return QRectF(groupLeft + (onRight ? labelWidth + gap : 0), body.center().y() - m.iconSize / 2.0,
                  m.iconSize, m.iconSize);
}

QColor AntButton::waveColor() const
{
    const auto& token = antTheme->tokens();
    const bool hovered = m_hovered;
    const QColor accent = m_danger ? token.colorError : token.colorPrimary;
    const QColor accentHover = m_danger ? token.colorErrorHover : token.colorPrimaryHover;

    if (m_buttonType == Ant::ButtonType::Primary)
    {
        return hovered ? accentHover : accent;
    }
    if (m_buttonType == Ant::ButtonType::Default || m_buttonType == Ant::ButtonType::Dashed)
    {
        if (m_danger)
        {
            return hovered ? token.colorErrorHover : token.colorError;
        }
        return hovered ? token.colorPrimaryHover : token.colorBorder;
    }

    return hovered ? accentHover : accent;
}

void AntButton::updateCursorState()
{
    if (!isEnabled())
    {
        setCursor(Qt::ForbiddenCursor);
        return;
    }

    setCursor(m_loading ? Qt::ArrowCursor : Qt::PointingHandCursor);
}

void AntButton::updateGeometryFromState(bool notifyGeometry)
{
    const Metrics m = metrics();
    QFont f = font();
    f.setPixelSize(m.fontSize);
    if (font() != f)
    {
        setFont(f);
    }
    setFixedHeight(m.height);
    updateFocusFrame();
    setSizePolicy(m_block ? QSizePolicy::Expanding : QSizePolicy::Minimum, QSizePolicy::Fixed);
    if (notifyGeometry)
    {
        updateGeometry();
    }
}

QRect AntButton::spinnerIndicatorRect() const
{
    if (!m_loading)
    {
        return {};
    }

    const Metrics m = metrics();
    const QRect bodyRect = rect();
    if (!bodyRect.isValid())
    {
        return {};
    }

    return iconRect(m, bodyRect).toAlignedRect().adjusted(-4, -4, 4, 4).intersected(rect());
}

void AntButton::updateSpinnerRegion()
{
    const QRect dirty = spinnerIndicatorRect();
    if (!dirty.isValid())
    {
        return;
    }

    update(dirty);
    ++m_spinnerRegionUpdateCount;
    syncButtonPerfCounters();
}

void AntButton::updateSpinnerTimer()
{
    const bool shouldRun = m_loading && isVisible();
    m_spinner.setRunning(shouldRun);
    syncButtonPerfCounters();
}

void AntButton::syncButtonPerfCounters() const
{
    auto* self = const_cast<AntButton*>(this);
    self->setProperty("antButtonSpinnerRegionUpdateCount", m_spinnerRegionUpdateCount);
    self->setProperty("antButtonSpinnerTimerActive", m_spinner.isRunning());
}

int AntButton::spinnerAngle() const
{
    return m_spinner.angle();
}

bool AntButton::isFocusVisibleState() const
{
    return m_focusVisible;
}
