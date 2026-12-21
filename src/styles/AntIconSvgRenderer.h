#pragma once

#include "core/QtAntDesignExport.h"

#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QRectF>
#include <QString>

namespace AntIconSvgRenderer
{
QT_ANT_DESIGN_EXPORT bool drawIcon(QPainter& painter,
              const QString& iconName,
              const QRectF& iconRect,
              const QColor& primaryColor,
              const QColor& secondaryColor = QColor());

QT_ANT_DESIGN_EXPORT QPixmap renderIconPixmap(const QString& iconName,
                         qreal iconSize,
                         const QColor& primaryColor,
                         qreal devicePixelRatio,
                         const QColor& secondaryColor = QColor());
} // namespace AntIconSvgRenderer
