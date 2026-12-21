#pragma once

#include <QPainter>
#include <QPixmapCache>
#include <QVector>
#include <QtWidgets/qdrawutil.h>
#include <cmath>

#include "core/AntTheme.h"

namespace AntPopupShadow
{
inline constexpr int Margin = 32;
struct Layer { int offset, blur, spread; qreal opacity; };
inline constexpr Layer Layers[] = {{6, 16, 0, 0.08}, {3, 6, -4, 0.12}, {9, 28, 8, 0.05}};

// Symmetric popup hosts reserve space for painting only. Anchor, constrain
// and hit-test the visible panel, not the transparent window around it.
inline QRect panelRect(const QRect& frame)
{
    return frame.adjusted(Margin, Margin, -Margin, -Margin);
}

inline QRect fitToScreen(QRect frame, const QRect& screen, int gap = 4)
{
    const QRect panel = panelRect(frame);
    const QRect area = screen.adjusted(gap, gap, -gap, -gap);
    const int x = qBound(area.left(), panel.left(), qMax(area.left(), area.right() + 1 - panel.width()));
    const int y = qBound(area.top(), panel.top(), qMax(area.top(), area.bottom() + 1 - panel.height()));
    frame.moveTopLeft(QPoint(x - Margin, y - Margin));
    return frame;
}

// Integrate a Gaussian along each axis of the panel. This approximates the
// rounded corners with a box, while keeping CSS offsets, spread and falloff
// along straight edges. The mask is smooth enough to scale from logical pixels.
inline QVector<qreal> coverage(int count, int margin, int offset, int spread, int blur)
{
    QVector<qreal> values(count);
    const qreal start = margin + offset - spread;
    const qreal end = count - margin + offset + spread;
    if (end <= start)
        return values; // A negative spread can collapse a very small surface.
    const qreal scale = std::sqrt(2.0) / blur;
    for (int i = 0; i < count; ++i)
    {
        const qreal x = i + 0.5;
        values[i] = 0.5 * (std::erf((x - start) * scale) - std::erf((x - end) * scale));
    }
    return values;
}

// Use the visible surface as the anchor even when the host reserves less
// room on the trigger side (e.g. DatePicker and editable Select).
inline void drawForPanel(QPainter& painter, const QRectF& panel, const QRectF& clip = {})
{
    if (panel.isEmpty())
        return;
    const QColor shadow = antTheme->tokens().colorShadow;
    const QRect bounds = panel.toRect().adjusted(-Margin, -Margin, Margin, Margin);
    // On large surfaces only stretch the uniform middle. Keep the Gaussian
    // falloff at every edge and bound both cache size and rasterization cost.
    constexpr int maxExtent = 512;
    const int w = qMin(bounds.width(), maxExtent);
    const int h = qMin(bounds.height(), maxExtent);
    const QString key = QStringLiteral("antPopupShadow:%1:%2:%3").arg(w).arg(h).arg(shadow.rgba());
    QPixmap mask;
    if (!QPixmapCache::find(key, &mask))
    {
        QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        for (const auto& layer : Layers)
        {
            const auto horizontal = coverage(w, Margin, 0, layer.spread, layer.blur);
            const auto vertical = coverage(h, Margin, layer.offset, layer.spread, layer.blur);
            for (int y = 0; y < h; ++y)
            {
                auto* row = reinterpret_cast<QRgb*>(image.scanLine(y));
                const qreal strength = shadow.alpha() * layer.opacity * vertical[y];
                for (int x = 0; x < w; ++x)
                {
                    const int alpha = qAlpha(row[x]);
                    const int added = qRound((1.0 - alpha / 255.0) * strength * horizontal[x]);
                    row[x] = qPremultiply(qRgba(shadow.red(), shadow.green(), shadow.blue(), alpha + added));
                }
            }
        }
        mask = QPixmap::fromImage(image);
        QPixmapCache::insert(key, mask);
    }
    painter.save();
    // At 1x, filtering the stretched middle introduces rounding on the
    // perpendicular, unscaled edge. Interpolate only for device scaling.
    painter.setRenderHint(QPainter::SmoothPixmapTransform, painter.deviceTransform().isScaling());
    if (bounds.size() == mask.size())
        painter.drawPixmap(bounds, mask);
    else
    {
        constexpr int fixedEdge = Margin + 64;
        const int x = w < bounds.width() ? fixedEdge : 0;
        const int y = h < bounds.height() ? fixedEdge : 0;
        qDrawBorderPixmap(&painter, bounds, QMargins(x, y, x, y), mask);
    }
    // Only standalone transparent hosts pass a clip. Where a trigger or a
    // neighbouring message limits the gutter, fade the last 4 logical pixels.
    if (!clip.isEmpty())
    {
        painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        const auto fade = [&](qreal inset, const QPointF& start, const QPointF& direction) {
            if (inset <= 0 || inset >= Margin)
                return;
            QLinearGradient gradient(start, start + direction * qMin<qreal>(inset, 4));
            gradient.setColorAt(0, Qt::transparent);
            gradient.setColorAt(1, Qt::black);
            painter.fillRect(clip, gradient);
        };
        fade(panel.left() - clip.left(), clip.topLeft(), QPointF(1, 0));
        fade(panel.top() - clip.top(), clip.topLeft(), QPointF(0, 1));
        fade(clip.right() - panel.right(), clip.bottomRight(), QPointF(-1, 0));
        fade(clip.bottom() - panel.bottom(), clip.bottomRight(), QPointF(0, -1));
    }
    painter.restore();
}

inline void drawSurface(QPainter& painter, const QRectF& panel, const QRectF& clip = {})
{
    const auto& token = antTheme->tokens();
    drawForPanel(painter, panel, clip);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(token.colorBgElevated);
    painter.drawRoundedRect(panel, token.borderRadiusLG, token.borderRadiusLG);
}
} // namespace AntPopupShadow
