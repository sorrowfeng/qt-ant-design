#include "AntBorderBeamStyle.h"

#include "../widgets/AntBorderBeam.h"
#include "core/AntTheme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>

#include <cmath>

AntBorderBeamStyle::AntBorderBeamStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntBorderBeam>();
}

void AntBorderBeamStyle::polish(QWidget* widget)
{
    QProxyStyle::polish(widget);
    installPaintFilter<AntBorderBeam>(widget);
}

void AntBorderBeamStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntBorderBeam>(widget);
    QProxyStyle::unpolish(widget);
}

bool AntBorderBeamStyle::drawWidget(QWidget* widget, QPaintEvent* /*event*/)
{
    auto* beam = qobject_cast<AntBorderBeam*>(widget);
    if (!beam)
    {
        return false;
    }

    const qreal lineWidth = beam->lineWidth();
    const qreal radius = beam->resolvedBorderRadius();
    const QRectF bounds(widget->rect());
    if (bounds.isEmpty())
        return true;

    // CSS mask-composite: exclude leaves just the ring between the two boxes.
    QPainterPath ring;
    ring.addRoundedRect(bounds, radius, radius);
    const QRectF inside = bounds.adjusted(lineWidth, lineWidth, -lineWidth, -lineWidth);
    const qreal innerRadius = qMax<qreal>(0, radius - lineWidth);
    if (!inside.isEmpty())
        ring.addRoundedRect(inside, innerRadius, innerRadius);

    // The moving gradient is a square anchored at 90% / 50% on the
    // rounded offset path. Travel by arc length, including around corners.
    const qreal size = beam->beamLength();
    const qreal curve = qMin(size, qMin(bounds.width(), bounds.height()) / 2);
    QPainterPath path;
    path.addRoundedRect(bounds, curve, curve);
    const qreal perimeter = path.length();
    if (perimeter <= 0)
        return true;

    QLinearGradient gradient(size * 0.1, 0, -size * 0.9, 0);
    gradient.setColorAt(0, beam->resolvedBeamColor());
    gradient.setColorAt(0.7, beam->color().isValid() ? beam->color() : antTheme->tokens().colorPrimaryHover);
    gradient.setColorAt(1, Qt::transparent);

    QPainter painter(widget);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(widget->isEnabled() ? 0.95 : 0.45);
    const int count = beam->count();
    for (int i = 0; i < count; ++i)
    {
        // Qt's rounded rect starts on the left, CSS starts on the top.
        const qreal length = (beam->phase() + qreal(i) / count) * perimeter + curve * std::acos(0.0);
        const qreal t = path.percentAtLength(std::fmod(length, perimeter));
        const QPointF point = path.pointAtPercent(t);
        QTransform transform;
        transform.translate(point.x(), point.y());
        transform.rotate(-path.angleAtPercent(t));
        painter.save();
        painter.setTransform(transform, true);
        painter.setClipRect(QRectF(-size * 0.9, -size * 0.5, size, size), Qt::IntersectClip);
        painter.fillPath(transform.inverted().map(ring), gradient);
        painter.restore();
    }
    return true;
}
