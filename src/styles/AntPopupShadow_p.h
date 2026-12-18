#pragma once

#include <QPainter>
#include <QPixmapCache>
#include <QVector>
#include <cmath>

#include "core/AntTheme.h"

namespace AntPopupShadow
{
// Integrate a Gaussian along each axis of the panel. This approximates the
// rounded corners with a box, while keeping CSS offsets, spread and falloff
// along straight edges. The mask is smooth enough to scale from logical pixels.
inline QVector<qreal> coverage(int count, int margin, int offset, int spread, int blur)
{
    QVector<qreal> values(count);
    const qreal start = margin + offset - spread;
    const qreal end = count - margin + offset + spread;
    const qreal scale = std::sqrt(2.0) / blur;
    for (int i = 0; i < count; ++i)
    {
        const qreal x = i + 0.5;
        values[i] = 0.5 * (std::erf((x - start) * scale) - std::erf((x - end) * scale));
    }
    return values;
}

inline void draw(QPainter& painter, const QRect& bounds, int margin)
{
    const QColor shadow = antTheme->tokens().colorShadow;
    const int w = bounds.width();
    const int h = bounds.height();
    if (w <= 2 * margin || h <= 2 * margin)
        return;
    if (qint64(w) * h > 1024 * 1024)
    {
        const auto& token = antTheme->tokens();
        antTheme->drawEffectShadow(&painter, bounds.adjusted(margin, margin, -margin, -margin),
                                   token.paddingLG, token.borderRadiusLG, 0.5 * shadow.alphaF());
        return;
    }
    const QString key = QStringLiteral("antPopupShadow:%1:%2:%3:%4").arg(w).arg(h).arg(margin).arg(shadow.rgba());
    QPixmap mask;
    if (!QPixmapCache::find(key, &mask))
    {
        struct Layer { int offset, blur, spread; qreal opacity; };
        const Layer layers[] = {{6, 16, 0, 0.08}, {3, 6, -4, 0.12}, {9, 28, 8, 0.05}};
        QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        for (const auto& layer : layers)
        {
            const auto horizontal = coverage(w, margin, 0, layer.spread, layer.blur);
            const auto vertical = coverage(h, margin, layer.offset, layer.spread, layer.blur);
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
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(bounds, mask);
    painter.restore();
}
}
