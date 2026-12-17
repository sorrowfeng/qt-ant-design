#pragma once

#include "AntFieldStyle_p.h"
#include "AntIconPainter.h"
#include "core/AntFocusRing_p.h"
#include "core/AntPopupMotion.h"
#include <QScreen>

// InputNumber and the two date/time pickers share Input's frame rules.
// Cascader and TreeSelect follow Select, including its disabled surfaces.
namespace AntPickerStyle
{
inline int radius(Ant::Size size)
{
    const auto& t = antTheme->tokens();
    return size == Ant::Size::Large ? t.borderRadiusLG
        : size == Ant::Size::Small ? t.borderRadiusSM : t.borderRadius;
}

inline void sync(QWidget* owner, QVariantAnimation& motion, QPointer<AntFocusRing>& ring,
                 Ant::Size size, Ant::Status status, Ant::Variant variant, bool hovered, bool focused)
{
    AntFieldStyle::transition(motion, owner, hovered, focused);
    const auto& t = antTheme->tokens();
    const QColor fill = status == Ant::Status::Error ? t.colorErrorBg
        : status == Ant::Status::Warning ? t.colorWarningBg : t.colorPrimaryBg;
    AntFocusRing::sync(ring, owner, focused && variant == Ant::Variant::Outlined, radius(size), fill);
}

enum class Family { Input, Select };

inline void draw(QPainter* painter, const QRectF& rect, const QVariantAnimation& motion,
                 Ant::Size size, Ant::Status status, Ant::Variant variant, bool enabled,
                 bool hovered, bool focused, Family family)
{
    const auto& t = antTheme->tokens();
    const bool underlined = variant == Ant::Variant::Underlined;
    const bool borderless = variant == Ant::Variant::Borderless;
    const bool input = family == Family::Input;
    const auto borderFor = [&](bool hover, bool focus) {
        if (!enabled && status != Ant::Status::Normal && (underlined || (input && variant == Ant::Variant::Outlined)))
            return AntFieldStyle::borderColor(status, true, false, false);
        return AntFieldStyle::borderColor(status, enabled, hover, focus);
    };
    const auto fillFor = [&](bool hover, bool focus) {
        if (input && !enabled && (borderless || underlined))
            return borderless ? QColor(Qt::transparent) : t.colorBgContainer;
        return AntFieldStyle::backgroundColor(variant, status, enabled, hover, focus);
    };
    const QColor border = AntFieldStyle::animated(motion, borderFor(hovered, focused), borderFor);
    const QColor fill = AntFieldStyle::animated(motion, fillFor(hovered, focused), fillFor);
    if (underlined)
    {
        painter->fillRect(rect, fill);
        painter->fillRect(QRectF(rect.left(), rect.bottom() - t.lineWidth, rect.width(), t.lineWidth), border);
        return;
    }
    const bool showBorder = variant == Ant::Variant::Outlined || (!enabled && variant == Ant::Variant::Filled)
        || (enabled && focused && (!borderless || t.lineWidthFocus > 0));
    const QPen pen = showBorder ? QPen(border, t.lineWidth) : QPen(Qt::NoPen);
    AntStyleBase::drawCrispRoundedRect(painter, rect.toRect(), pen, fill, radius(size), radius(size));
}

inline void icon(QPainter& painter, Ant::IconType type, const QRectF& target, const QColor& color)
{
    const Ant::IconTheme theme = type == Ant::IconType::CloseCircle ? Ant::IconTheme::Filled : Ant::IconTheme::Outlined;
    const int pixels = qMax(1, qRound(target.width() * painter.device()->devicePixelRatioF()));
    const auto image = AntIcon::renderPixmap(AntIcon::iconNameForType(type), pixels, color, {}, theme);
    if (image.isNull())
    {
        AntIconPainter::drawIcon(painter, type, target, color, theme);
        return;
    }
    painter.drawPixmap(target, image, QRectF(image.rect()));
}

// Constrain the panel, not the surrounding transparent shadow, to the screen.
inline QPoint popupPosition(QWidget* owner, const QSize& size, int margin, int gap, int topMargin = -1)
{
    const QPoint anchor = owner->mapToGlobal(QPoint(0, 0));
    const QRect screen = owner->screen()->availableGeometry();
    const int panelWidth = size.width() - 2 * margin;
    if (topMargin < 0)
        topMargin = margin;
    const int panelHeight = size.height() - margin - topMargin;
    const int maxX = qMax(screen.left(), screen.right() + 1 - panelWidth);
    const int maxY = qMax(screen.top(), screen.bottom() + 1 - panelHeight);
    int y = anchor.y() + owner->height() + gap;
    if (y > maxY && anchor.y() - gap - panelHeight >= screen.top())
        y = anchor.y() - gap - panelHeight;
    return QPoint(qBound(screen.left(), anchor.x(), maxX) - margin, qBound(screen.top(), y, maxY) - topMargin);
}

inline AntPopupMotion::Placement popupPlacement(const QWidget* owner, const QWidget* popup)
{
    return popup->geometry().center().y() < owner->mapToGlobal(QPoint()).y()
        ? AntPopupMotion::Placement::Top : AntPopupMotion::Placement::Bottom;
}
} // namespace AntPickerStyle
