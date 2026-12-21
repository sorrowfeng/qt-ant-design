#include "AntWidget.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyle>

#include "core/AntTheme.h"

AntWidget::AntWidget(QWidget* parent)
    : QWidget(parent)
{
    refreshThemeCache();
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        handleThemeChanged(antTheme->themeMode());
    });
}

const AntThemeTokens& AntWidget::tokens() const
{
    return antTheme->tokens();
}

Ant::ThemeMode AntWidget::currentTheme() const
{
    return antTheme->themeMode();
}

void AntWidget::setBackgroundBrush(const QBrush& brush)
{
    if (m_background == brush)
        return;
    m_background = brush;
    update();
}

void AntWidget::setCornerRadius(int radius)
{
    radius = qMax(0, radius);
    if (m_radius == radius)
        return;
    m_radius = radius;
    if (m_clipChildren)
        updateClip();
    update();
}

void AntWidget::setClipChildren(bool clip)
{
    if (m_clipChildren == clip)
        return;
    m_clipChildren = clip;
    updateClip();
}

void AntWidget::updateClip()
{
    if (!m_clipChildren || !m_radius)
    {
        clearMask();
        return;
    }
    QPainterPath path;
    path.addRoundedRect(rect(), m_radius, m_radius);
    setMask(QRegion(path.toFillPolygon().toPolygon()));
}

void AntWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_clipChildren && m_radius)
        updateClip();
}

void AntWidget::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    if (m_background.style() == Qt::NoBrush)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_background);
    painter.drawRoundedRect(rect(), m_radius, m_radius);
}

void AntWidget::onThemeChanged(Ant::ThemeMode mode)
{
    Q_UNUSED(mode)
}

void AntWidget::handleThemeChanged(Ant::ThemeMode mode)
{
    ++m_themeChangeCount;

    const bool styleOrPaletteChanged = style() != m_cachedStyle || palette().cacheKey() != m_cachedPaletteKey;
    if (styleOrPaletteChanged)
    {
        style()->unpolish(this);
        style()->polish(this);
        ++m_repolishCount;
    }

    if (refreshCachedHints())
    {
        updateGeometry();
        ++m_updateGeometryCount;
    }

    update();
    ++m_surfaceUpdateCount;
    refreshThemeCache();
    syncPerfCounters();
    onThemeChanged(mode);
}

bool AntWidget::refreshCachedHints()
{
    const QSize currentSizeHint = sizeHint();
    const QSize currentMinimumSizeHint = minimumSizeHint();
    const bool changed = currentSizeHint != m_cachedSizeHint || currentMinimumSizeHint != m_cachedMinimumSizeHint;
    m_cachedSizeHint = currentSizeHint;
    m_cachedMinimumSizeHint = currentMinimumSizeHint;
    return changed;
}

void AntWidget::refreshThemeCache()
{
    m_cachedStyle = style();
    m_cachedPaletteKey = palette().cacheKey();
    refreshCachedHints();
    syncPerfCounters();
}

void AntWidget::syncPerfCounters() const
{
    auto* self = const_cast<AntWidget*>(this);
    self->setProperty("antWidgetThemeChangeCount", m_themeChangeCount);
    self->setProperty("antWidgetThemeRepolishCount", m_repolishCount);
    self->setProperty("antWidgetUpdateGeometryCount", m_updateGeometryCount);
    self->setProperty("antWidgetSurfaceUpdateCount", m_surfaceUpdateCount);
    self->setProperty("antWidgetCachedSizeHint", m_cachedSizeHint);
    self->setProperty("antWidgetCachedMinimumSizeHint", m_cachedMinimumSizeHint);
}
