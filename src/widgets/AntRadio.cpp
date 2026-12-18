#include "AntRadio.h"

#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QResizeEvent>
#include <QSizePolicy>

#include <algorithm>

#include "../styles/AntRadioStyle.h"
#include "core/AntFocusRing_p.h"
#include "core/AntTheme.h"
#include "core/AntWave.h"
#include "core/AntThemeRefresh_p.h"

AntRadio::AntRadio(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_Hover, true);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);

    auto* radioStyle = new AntRadioStyle(style());
    radioStyle->setParent(this);
    setStyle(radioStyle);

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateLayoutCache();
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        updateFocusFrame();
        update();
    });
    QEasingCurve easing(QEasingCurve::BezierSpline);
    easing.addCubicBezierSegment(QPointF(0.785, 0.135), QPointF(0.15, 0.86), QPointF(1, 1));
    m_markAnimation.setEasingCurve(easing);
    m_markAnimation.setDuration(300);
    connect(&m_markAnimation, &QVariantAnimation::valueChanged, this, [this]() { updateVisualStateRegion(); });
    syncRadioPerfCounters();
}

AntRadio::AntRadio(const QString& text, QWidget* parent)
    : AntRadio(parent)
{
    setText(text);
}

bool AntRadio::isChecked() const { return m_checked; }

void AntRadio::setChecked(bool checked)
{
    if (m_checked == checked)
    {
        return;
    }

    const qreal from = m_markAnimation.state() == QAbstractAnimation::Running
        ? m_markAnimation.currentValue().toReal() : (m_checked ? 1.0 : 0.0);
    m_markAnimation.stop();
    m_checked = checked;
    if (isVisible() && !m_buttonStyle)
    {
        m_markAnimation.setStartValue(from);
        m_markAnimation.setEndValue(checked ? 1.0 : 0.0);
        m_markAnimation.start();
    }
    if (m_checked && m_autoExclusive)
    {
        uncheckSiblings();
    }
    updateVisualStateRegion();
    Q_EMIT checkedChanged(m_checked);
    Q_EMIT toggled(m_checked);
}

QString AntRadio::text() const { return m_text; }

void AntRadio::setText(const QString& text)
{
    if (m_text == text)
    {
        return;
    }
    m_text = text;
    invalidateLayoutCache();
    updateGeometry();
    update();
    Q_EMIT textChanged(m_text);
}

QVariant AntRadio::value() const { return m_value; }

void AntRadio::setValue(const QVariant& value)
{
    if (m_value == value)
    {
        return;
    }
    m_value = value;
    Q_EMIT valueChanged(m_value);
}

bool AntRadio::autoExclusive() const { return m_autoExclusive; }

void AntRadio::setAutoExclusive(bool autoExclusive)
{
    if (m_autoExclusive == autoExclusive)
    {
        return;
    }
    m_autoExclusive = autoExclusive;
    if (m_checked && m_autoExclusive)
    {
        uncheckSiblings();
    }
    Q_EMIT autoExclusiveChanged(m_autoExclusive);
}

bool AntRadio::isButtonStyle() const { return m_buttonStyle; }

void AntRadio::setButtonStyle(bool buttonStyle)
{
    if (m_buttonStyle == buttonStyle)
    {
        return;
    }
    m_buttonStyle = buttonStyle;
    invalidateLayoutCache();
    updateFocusFrame();
    updateGeometry();
    update();
    Q_EMIT buttonStyleChanged(m_buttonStyle);
}

void AntRadio::toggle()
{
    setChecked(!m_checked);
}

void AntRadio::click()
{
    if (!isEnabled())
    {
        return;
    }
    const bool wasChecked = m_checked;
    QPointer<AntRadio> guard(this);
    toggleFromUser();
    if (!guard)
        return;
    if (isVisible() && (m_buttonStyle || (!wasChecked && m_checked)))
    {
        const QRect body = m_buttonStyle ? rect() : indicatorRect().toRect();
        AntWave::triggerRect(this, body, antTheme->tokens().colorPrimary,
                             m_buttonStyle ? antTheme->tokens().borderRadius : body.width() / 2, !m_buttonStyle);
    }
    Q_EMIT clicked(m_checked);
}

QSize AntRadio::sizeHint() const
{
    return layoutCache().sizeHint;
}

QSize AntRadio::minimumSizeHint() const
{
    return layoutCache().minimumSizeHint;
}

void AntRadio::enterEvent(AntEnterEvent* event)
{
    if (m_hovered)
    {
        QWidget::enterEvent(event);
        return;
    }
    m_hovered = true;
    updateVisualStateRegion();
    QWidget::enterEvent(event);
}

void AntRadio::leaveEvent(QEvent* event)
{
    if (!m_hovered && !m_pressed)
    {
        QWidget::leaveEvent(event);
        return;
    }
    const QRect oldStateRect = visualStateRect();
    m_hovered = false;
    m_pressed = false;
    updateVisualStateRegion(oldStateRect);
    QWidget::leaveEvent(event);
}

void AntRadio::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && isEnabled())
    {
        if (m_pressed)
        {
            event->accept();
            return;
        }
        m_keyboardFocus = false;
        updateFocusFrame();
        m_pressed = true;
        updateVisualStateRegion();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntRadio::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_pressed)
    {
        const QRect oldStateRect = visualStateRect();
        m_pressed = false;
        const bool activate = rect().contains(event->pos());
        updateVisualStateRegion(oldStateRect);
        event->accept();
        if (activate)
            click();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AntRadio::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        if (!isEnabled())
            m_pressed = m_spaceDown = m_keyboardFocus = false;
        setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ForbiddenCursor);
        updateFocusFrame();
        update();
    }
    else if (event->type() == QEvent::FontChange || event->type() == QEvent::ApplicationFontChange
             || event->type() == QEvent::LayoutDirectionChange)
    {
        invalidateLayoutCache();
        updateGeometry();
        updateFocusFrame();
    }
    QWidget::changeEvent(event);
}

void AntRadio::keyPressEvent(QKeyEvent* event)
{
    if (m_autoExclusive && parentWidget() && (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right
                                           || event->key() == Qt::Key_Up || event->key() == Qt::Key_Down))
    {
        const bool forward = event->key() == Qt::Key_Down
            || event->key() == (isRightToLeft() ? Qt::Key_Left : Qt::Key_Right);
        QWidget* next = this;
        while ((next = forward ? next->nextInFocusChain() : next->previousInFocusChain()) != this)
        {
            QPointer<AntRadio> radio = qobject_cast<AntRadio*>(next);
            if (!radio || radio->parentWidget() != parentWidget() || !radio->autoExclusive()
                || !radio->isEnabled() || !radio->isVisible() || radio->focusPolicy() == Qt::NoFocus)
                continue;
            event->accept();
            radio->setFocus(forward ? Qt::TabFocusReason : Qt::BacktabFocusReason);
            if (radio)
                radio->click();
            return;
        }
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Space && isEnabled())
    {
        if (!event->isAutoRepeat())
        {
            m_spaceDown = true;
            m_keyboardFocus = true;
            updateFocusFrame();
        }
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntRadio::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space && m_spaceDown)
    {
        event->accept();
        if (!event->isAutoRepeat())
        {
            m_spaceDown = false;
            click();
        }
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void AntRadio::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    m_keyboardFocus = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason
                      || event->reason() == Qt::ShortcutFocusReason;
    updateFocusFrame();
}

void AntRadio::focusOutEvent(QFocusEvent* event)
{
    m_keyboardFocus = m_spaceDown = false;
    updateFocusFrame();
    QWidget::focusOutEvent(event);
}

void AntRadio::updateFocusFrame()
{
    if (!m_keyboardFocus && !m_focusRing)
        return;
    const QRectF body = m_buttonStyle ? QRectF(rect()) : indicatorRect();
    const int radius = m_buttonStyle ? antTheme->tokens().borderRadius : qRound(body.width() / 2);
    AntFocusRing::syncButton(m_focusRing, this, m_keyboardFocus, radius, Qt::transparent, body);
}

void AntRadio::moveEvent(QMoveEvent* event)
{
    if (m_buttonStyle)
    {
        invalidateLayoutCache();
    }
    QWidget::moveEvent(event);
}

void AntRadio::resizeEvent(QResizeEvent* event)
{
    invalidateLayoutCache();
    updateFocusFrame();
    QWidget::resizeEvent(event);
}

const AntRadio::LayoutCache& AntRadio::layoutCache() const
{
    const auto& token = antTheme->tokens();
    if (m_layoutCache.valid
        && m_layoutCache.widgetSize == size()
        && m_layoutCache.text == m_text
        && m_layoutCache.buttonStyle == m_buttonStyle
        && m_layoutCache.fontSize == token.fontSize
        && m_layoutCache.controlHeight == token.controlHeight
        && m_layoutCache.borderRadius == token.borderRadius)
    {
        return m_layoutCache;
    }

    m_layoutCache.widgetSize = size();
    m_layoutCache.text = m_text;
    m_layoutCache.buttonStyle = m_buttonStyle;
    m_layoutCache.fontSize = token.fontSize;
    m_layoutCache.controlHeight = token.controlHeight;
    m_layoutCache.borderRadius = token.borderRadius;

    QFontMetrics fm(radioFont());
    if (m_buttonStyle)
    {
        m_layoutCache.sizeHint = QSize(fm.horizontalAdvance(m_text) + token.padding * 2, token.controlHeight);
        m_layoutCache.minimumSizeHint = QSize(token.controlHeight, token.controlHeight);
        m_layoutCache.buttonFrame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        m_layoutCache.buttonEdges = buttonSegmentEdges();
        const qreal radius = std::min<qreal>(token.borderRadius, m_layoutCache.buttonFrame.height() / 2.0);
        const bool roundLeft = m_layoutCache.buttonEdges.first;
        const bool roundRight = m_layoutCache.buttonEdges.second;
        QPainterPath path;
        path.moveTo(m_layoutCache.buttonFrame.left() + (roundLeft ? radius : 0), m_layoutCache.buttonFrame.top());
        path.lineTo(m_layoutCache.buttonFrame.right() - (roundRight ? radius : 0), m_layoutCache.buttonFrame.top());
        if (roundRight)
        {
            path.quadTo(m_layoutCache.buttonFrame.right(), m_layoutCache.buttonFrame.top(),
                        m_layoutCache.buttonFrame.right(), m_layoutCache.buttonFrame.top() + radius);
        }
        path.lineTo(m_layoutCache.buttonFrame.right(), m_layoutCache.buttonFrame.bottom() - (roundRight ? radius : 0));
        if (roundRight)
        {
            path.quadTo(m_layoutCache.buttonFrame.right(), m_layoutCache.buttonFrame.bottom(),
                        m_layoutCache.buttonFrame.right() - radius, m_layoutCache.buttonFrame.bottom());
        }
        path.lineTo(m_layoutCache.buttonFrame.left() + (roundLeft ? radius : 0), m_layoutCache.buttonFrame.bottom());
        if (roundLeft)
        {
            path.quadTo(m_layoutCache.buttonFrame.left(), m_layoutCache.buttonFrame.bottom(),
                        m_layoutCache.buttonFrame.left(), m_layoutCache.buttonFrame.bottom() - radius);
        }
        path.lineTo(m_layoutCache.buttonFrame.left(), m_layoutCache.buttonFrame.top() + (roundLeft ? radius : 0));
        if (roundLeft)
        {
            path.quadTo(m_layoutCache.buttonFrame.left(), m_layoutCache.buttonFrame.top(),
                        m_layoutCache.buttonFrame.left() + radius, m_layoutCache.buttonFrame.top());
        }
        path.closeSubpath();
        m_layoutCache.buttonPath = path;
    }
    else
    {
        const int side = token.fontSizeLG;
        const int textWidth = m_text.isEmpty() ? 0 : 2 * token.paddingXS + fm.horizontalAdvance(m_text);
        m_layoutCache.sizeHint = QSize(side + textWidth, qMax(side, qRound(token.fontSize * token.lineHeight)));
        m_layoutCache.minimumSizeHint = QSize(side, side);
        m_layoutCache.indicatorRect = QRectF(isRightToLeft() ? width() - side : 0, (height() - side) / 2, side, side);
        m_layoutCache.textRect = QRectF(isRightToLeft() ? 0 : side + token.paddingXS, 0,
                                        qMax(0, width() - side - token.paddingXS), height());
        m_layoutCache.buttonFrame = QRectF();
        m_layoutCache.buttonPath = QPainterPath();
        m_layoutCache.buttonEdges = {true, true};
    }

    m_layoutCache.valid = true;
    ++m_layoutBuildCount;
    ++m_sizeHintResolveCount;
    syncRadioPerfCounters();
    return m_layoutCache;
}

QPair<bool, bool> AntRadio::buttonSegmentEdges() const
{
    if (!m_buttonStyle || !parentWidget())
    {
        return {true, true};
    }

    auto radios = parentWidget()->findChildren<AntRadio*>(QString(), Qt::FindDirectChildrenOnly);
    radios.erase(std::remove_if(radios.begin(), radios.end(), [](const AntRadio* item) {
                    return !item->isButtonStyle();
                }),
                 radios.end());
    std::sort(radios.begin(), radios.end(), [](const AntRadio* a, const AntRadio* b) {
        if (a->geometry().top() == b->geometry().top())
        {
            return a->geometry().left() < b->geometry().left();
        }
        return a->geometry().top() < b->geometry().top();
    });

    ++m_buttonEdgeResolveCount;
    syncRadioPerfCounters();

    if (radios.size() <= 1)
    {
        return {true, true};
    }
    return {radios.first() == this, radios.last() == this};
}

QRectF AntRadio::indicatorRect() const
{
    if (m_buttonStyle)
    {
        return QRectF();
    }
    return layoutCache().indicatorRect;
}

QRectF AntRadio::textRect() const
{
    return layoutCache().textRect;
}

QRectF AntRadio::buttonFrameRect() const
{
    return layoutCache().buttonFrame;
}

const QPainterPath& AntRadio::buttonSegmentPath() const
{
    return layoutCache().buttonPath;
}

QFont AntRadio::radioFont() const
{
    QFont f = font();
    f.setPixelSize(antTheme->tokens().fontSize);
    return f;
}

QRect AntRadio::visualStateRect() const
{
    if (m_buttonStyle)
    {
        return rect();
    }
    return indicatorRect().toAlignedRect().adjusted(-4, -4, 4, 4).intersected(rect());
}

void AntRadio::invalidateLayoutCache() const
{
    m_layoutCache.valid = false;
    syncRadioPerfCounters();
}

void AntRadio::updateVisualStateRegion(const QRect& oldRect)
{
    QRect dirty = visualStateRect();
    if (oldRect.isValid())
    {
        dirty = dirty.united(oldRect);
    }
    if (!dirty.isValid() || dirty.isEmpty())
    {
        dirty = rect();
    }
    ++m_regionUpdateCount;
    setProperty("antRadioLastUpdateMode", m_buttonStyle ? QStringLiteral("button") : QStringLiteral("indicator"));
    syncRadioPerfCounters();
    update(dirty);
}

void AntRadio::syncRadioPerfCounters() const
{
    auto* self = const_cast<AntRadio*>(this);
    self->setProperty("antRadioLayoutBuildCount", m_layoutBuildCount);
    self->setProperty("antRadioSizeHintResolveCount", m_sizeHintResolveCount);
    self->setProperty("antRadioButtonEdgeResolveCount", m_buttonEdgeResolveCount);
    self->setProperty("antRadioRegionUpdateCount", m_regionUpdateCount);
}

void AntRadio::toggleFromUser()
{
    if (!m_checked)
    {
        setChecked(true);
    }
}

void AntRadio::uncheckSiblings()
{
    QWidget* owner = parentWidget();
    if (!owner)
    {
        return;
    }

    const auto radios = owner->findChildren<AntRadio*>(QString(), Qt::FindDirectChildrenOnly);
    for (AntRadio* radio : radios)
    {
        if (radio != this && radio->m_autoExclusive && radio->m_checked)
        {
            radio->setChecked(false);
        }
    }
}

QColor AntRadio::indicatorBorderColor() const
{
    const auto& token = antTheme->tokens();
    if (!isEnabled())
    {
        return token.colorBorder;
    }
    if (m_checked)
    {
        return m_hovered ? token.colorPrimaryHover : token.colorPrimary;
    }
    return m_hovered ? token.colorPrimary : token.colorBorder;
}

QColor AntRadio::indicatorBackgroundColor() const
{
    const auto& token = antTheme->tokens();
    if (!isEnabled())
    {
        return token.colorBgContainerDisabled;
    }
    if (m_checked)
        return m_hovered ? token.colorPrimaryHover : token.colorPrimary;
    return token.colorBgContainer;
}

bool AntRadio::isHoveredState() const
{
    return m_hovered;
}

bool AntRadio::isPressedState() const
{
    return m_pressed;
}
