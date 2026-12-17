#include "AntCheckBox.h"

#include <algorithm>
#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainterPath>
#include <QSizePolicy>

#include "../styles/AntCheckBoxStyle.h"
#include "core/AntFocusRing_p.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"
#include "core/AntWave.h"

AntCheckBox::AntCheckBox(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_Hover, true);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);

    auto* checkboxStyle = new AntCheckBoxStyle(style());
    checkboxStyle->setParent(this);
    setStyle(checkboxStyle);

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateLayoutCache();
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        updateFocusFrame();
        update();
    });
    m_markAnimation.setDuration(300);
    m_markAnimation.setStartValue(0.0);
    m_markAnimation.setKeyValueAt(1.0 / 3.0, 0.0);
    m_markAnimation.setEndValue(1.0);
    connect(&m_markAnimation, &QVariantAnimation::valueChanged, this, [this]() { updateIndicatorRegion(); });
    syncCheckBoxPerfCounters();
}

AntCheckBox::AntCheckBox(const QString& text, QWidget* parent)
    : AntCheckBox(parent)
{
    setText(text);
}

bool AntCheckBox::isChecked() const { return m_checked; }

void AntCheckBox::setChecked(bool checked)
{
    setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

Qt::CheckState AntCheckBox::checkState() const
{
    if (m_indeterminate)
    {
        return Qt::PartiallyChecked;
    }
    return m_checked ? Qt::Checked : Qt::Unchecked;
}

void AntCheckBox::setCheckState(Qt::CheckState state)
{
    const Qt::CheckState oldState = checkState();
    const bool oldChecked = m_checked;
    const bool oldIndeterminate = m_indeterminate;

    if (state == Qt::PartiallyChecked)
    {
        if (!m_tristate)
        {
            setTristate(true);
        }
        m_indeterminate = true;
    }
    else
    {
        m_checked = state == Qt::Checked;
        m_indeterminate = false;
    }

    const Qt::CheckState newState = checkState();
    if (oldState == newState && oldChecked == m_checked && oldIndeterminate == m_indeterminate)
    {
        return;
    }

    m_markAnimation.stop();
    if (newState == Qt::Checked && isVisible())
        m_markAnimation.start();
    updateIndicatorRegion();
    if (oldChecked != m_checked)
    {
        Q_EMIT checkedChanged(m_checked);
        Q_EMIT toggled(m_checked);
    }
    if (oldIndeterminate != m_indeterminate)
    {
        Q_EMIT indeterminateChanged(m_indeterminate);
    }
    if (oldState != newState)
    {
        Q_EMIT checkStateChanged(newState);
        Q_EMIT stateChanged(newState);
    }
}

bool AntCheckBox::isIndeterminate() const { return m_indeterminate; }

void AntCheckBox::setIndeterminate(bool indeterminate)
{
    if (indeterminate)
    {
        setCheckState(Qt::PartiallyChecked);
        return;
    }
    setCheckState(m_checked ? Qt::Checked : Qt::Unchecked);
}

bool AntCheckBox::isTristate() const { return m_tristate; }

void AntCheckBox::setTristate(bool tristate)
{
    if (m_tristate == tristate)
    {
        return;
    }
    m_tristate = tristate;
    if (!m_tristate && m_indeterminate)
    {
        setCheckState(m_checked ? Qt::Checked : Qt::Unchecked);
    }
    Q_EMIT tristateChanged(m_tristate);
}

void AntCheckBox::toggle()
{
    if (m_tristate)
    {
        switch (checkState())
        {
        case Qt::Unchecked:
            setCheckState(Qt::PartiallyChecked);
            break;
        case Qt::PartiallyChecked:
            setCheckState(Qt::Checked);
            break;
        case Qt::Checked:
            setCheckState(Qt::Unchecked);
            break;
        }
        return;
    }
    setChecked(!m_checked);
}

void AntCheckBox::click()
{
    if (!isEnabled())
    {
        return;
    }
    QPointer<AntCheckBox> guard(this);
    toggle();
    if (!guard)
        return;
    if (isVisible() && checkState() == Qt::Checked)
        AntWave::triggerRect(this, indicatorRect().toRect(), antTheme->tokens().colorPrimary,
                             antTheme->tokens().borderRadiusSM, true);
    Q_EMIT clicked(m_checked);
}

QString AntCheckBox::text() const { return m_text; }

void AntCheckBox::setText(const QString& text)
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

QSize AntCheckBox::sizeHint() const
{
    return layoutData().sizeHint;
}

QSize AntCheckBox::minimumSizeHint() const
{
    const int side = antTheme->tokens().controlHeight / 2;
    return QSize(side, side);
}

void AntCheckBox::enterEvent(AntEnterEvent* event)
{
    if (!m_hovered)
    {
        m_hovered = true;
        updateIndicatorRegion();
    }
    QWidget::enterEvent(event);
}

void AntCheckBox::leaveEvent(QEvent* event)
{
    const bool changed = m_hovered || m_pressed;
    m_hovered = false;
    m_pressed = false;
    if (changed)
    {
        updateIndicatorRegion();
    }
    QWidget::leaveEvent(event);
}

void AntCheckBox::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && isEnabled())
    {
        m_keyboardFocus = false;
        updateFocusFrame();
        m_pressed = true;
        updateIndicatorRegion();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntCheckBox::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_pressed)
    {
        m_pressed = false;
        const bool activate = rect().contains(event->pos());
        updateIndicatorRegion();
        event->accept();
        if (activate)
            click();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AntCheckBox::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        if (!isEnabled())
            m_pressed = m_spaceDown = m_keyboardFocus = false;
        setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ForbiddenCursor);
        updateFocusFrame();
        update();
    }
    else if (event->type() == QEvent::FontChange || event->type() == QEvent::ApplicationFontChange || event->type() == QEvent::StyleChange || event->type() == QEvent::LayoutDirectionChange)
    {
        invalidateLayoutCache();
        updateGeometry();
        updateFocusFrame();
        update();
    }
    QWidget::changeEvent(event);
}

void AntCheckBox::keyPressEvent(QKeyEvent* event)
{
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

void AntCheckBox::keyReleaseEvent(QKeyEvent* event)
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

void AntCheckBox::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    m_keyboardFocus = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason
                      || event->reason() == Qt::ShortcutFocusReason;
    updateFocusFrame();
}

void AntCheckBox::focusOutEvent(QFocusEvent* event)
{
    m_keyboardFocus = m_spaceDown = false;
    updateFocusFrame();
    QWidget::focusOutEvent(event);
}

void AntCheckBox::updateFocusFrame()
{
    if (!m_keyboardFocus && !m_focusRing)
        return;
    AntFocusRing::syncButton(m_focusRing, this, m_keyboardFocus, antTheme->tokens().borderRadiusSM,
                             Qt::transparent, indicatorRect());
}

void AntCheckBox::resizeEvent(QResizeEvent* event)
{
    invalidateLayoutCache();
    updateFocusFrame();
    QWidget::resizeEvent(event);
}

QRectF AntCheckBox::indicatorRect() const
{
    return layoutData().indicatorRect;
}

QColor AntCheckBox::indicatorBorderColor() const
{
    const auto& token = antTheme->tokens();
    if (!isEnabled())
    {
        return token.colorBorder;
    }
    if (m_checked && !m_indeterminate)
    {
        return m_hovered ? token.colorPrimaryHover : token.colorPrimary;
    }
    return m_hovered ? token.colorPrimary : token.colorBorder;
}

QColor AntCheckBox::indicatorBackgroundColor() const
{
    const auto& token = antTheme->tokens();
    if (!isEnabled())
    {
        return token.colorBgContainerDisabled;
    }
    if (m_checked && !m_indeterminate)
    {
        return m_hovered || m_pressed ? token.colorPrimaryHover : token.colorPrimary;
    }
    return token.colorBgContainer;
}

bool AntCheckBox::isHoveredState() const
{
    return m_hovered;
}

bool AntCheckBox::isPressedState() const
{
    return m_pressed;
}

const AntCheckBox::LayoutData& AntCheckBox::layoutData() const
{
    QFont f = font();
    f.setPixelSize(antTheme->tokens().fontSize);
    const QSize widgetSize = size();
    if (m_layoutCacheValid &&
        m_layoutCacheRevision == m_layoutRevision &&
        m_layoutCacheWidgetSize == widgetSize &&
        m_layoutCacheFont == f)
    {
        ++m_layoutCacheHitCount;
        syncCheckBoxPerfCounters();
        return m_cachedLayout;
    }

    const auto& token = antTheme->tokens();
    const int side = token.controlHeight / 2;
    const int textWidth = m_text.isEmpty() ? 0 : 2 * token.paddingXS + QFontMetrics(f).horizontalAdvance(m_text);
    LayoutData data;
    data.sizeHint = QSize(side + textWidth, qMax(side, qRound(token.fontSize * token.lineHeight)));
    data.indicatorRect = QRectF(isRightToLeft() ? width() - side : 0, (height() - side) / 2, side, side);
    data.textRect = QRectF(isRightToLeft() ? 0 : side + token.paddingXS, 0,
                           qMax(0, width() - side - token.paddingXS), height());

    const QPointF center = data.indicatorRect.center();
    data.checkPath.moveTo(center + QPointF(-0.26 * side, -0.03 * side));
    data.checkPath.lineTo(center + QPointF(-0.07 * side, 0.16 * side));
    data.checkPath.lineTo(center + QPointF(0.26 * side, -0.17 * side));
    const int partial = token.fontSizeLG / 2;
    data.indeterminateRect = QRectF(center.x() - partial / 2.0, center.y() - partial / 2.0, partial, partial);

    m_cachedLayout = data;
    m_layoutCacheRevision = m_layoutRevision;
    m_layoutCacheWidgetSize = widgetSize;
    m_layoutCacheFont = f;
    m_layoutCacheValid = true;
    ++m_layoutBuildCount;
    syncCheckBoxPerfCounters();
    return m_cachedLayout;
}

QRect AntCheckBox::indicatorDirtyRect() const
{
    return layoutData().indicatorRect.toAlignedRect().adjusted(-4, -4, 4, 4).intersected(rect());
}

void AntCheckBox::invalidateLayoutCache()
{
    ++m_layoutRevision;
    if (m_layoutRevision == 0)
    {
        m_layoutRevision = 1;
    }
    m_layoutCacheValid = false;
}

void AntCheckBox::updateIndicatorRegion()
{
    const QRect dirty = indicatorDirtyRect();
    if (dirty.isNull())
    {
        update();
        return;
    }
    ++m_indicatorScopedUpdateCount;
    syncCheckBoxPerfCounters();
    update(dirty);
}

void AntCheckBox::syncCheckBoxPerfCounters() const
{
    auto* self = const_cast<AntCheckBox*>(this);
    self->setProperty("antCheckBoxLayoutCacheHitCount", m_layoutCacheHitCount);
    self->setProperty("antCheckBoxLayoutBuildCount", m_layoutBuildCount);
    self->setProperty("antCheckBoxIndicatorScopedUpdateCount", m_indicatorScopedUpdateCount);
}
