#pragma once

#include <QVariantAnimation>
#include <QWidget>

#include "core/AntTheme.h"
#include "AntPalette.h"

// Shared Input and Select colors. Components handle the cases where their
// disabled variants retain a status border or a different background.
namespace AntFieldStyle
{
// Preserve the foreground while selecting text. Use a translucent primary
// over the field surface so a focused selection stays legible in either mode.
inline QColor selectionBackground()
{
    const auto& t = antTheme->tokens();
    return AntPalette::mix(t.colorBgContainer, t.colorPrimary, 0.35);
}

// Keep the hover/focus weights independent of color values. A live theme
// change can then resolve every frame against the new palette immediately.
inline void initialize(QVariantAnimation& motion, QWidget* owner, int duration)
{
    motion.setDuration(duration);
    QEasingCurve ease(QEasingCurve::BezierSpline);
    ease.addCubicBezierSegment({0.25, 0.1}, {0.25, 1.0}, {1.0, 1.0});
    motion.setEasingCurve(ease);
    motion.setStartValue(QPointF());
    motion.setEndValue(QPointF());
    QObject::connect(&motion, &QVariantAnimation::valueChanged, owner, [owner]() { owner->update(); });
}

inline void transition(QVariantAnimation& motion, QWidget* owner, bool hovered, bool focused)
{
    const QPointF target = !owner->isEnabled() ? QPointF()
        : focused ? QPointF(0, 1) : hovered ? QPointF(1, 0) : QPointF();
    if (motion.endValue().toPointF() == target)
        return;
    const QPointF start = motion.currentValue().toPointF();
    motion.stop();
    motion.setStartValue(start);
    motion.setEndValue(target);
    if (owner->isVisible() && owner->isEnabled() && start != target)
        motion.start();
    else
        motion.setCurrentTime(motion.duration());
}

template<typename ColorForState>
QColor animated(const QVariantAnimation& motion, const QColor& target, ColorForState color)
{
    if (motion.state() != QAbstractAnimation::Running)
        return target;
    const QPointF weights = motion.currentValue().toPointF();
    const qreal active = weights.x() + weights.y();
    const QColor normal = color(false, false);
    if (active <= 0)
        return normal;
    const QColor interactive = AntPalette::mix(color(true, false), color(false, true), weights.y() / active);
    return AntPalette::mix(normal, interactive, active);
}

// Preserve alpha on disabled and elevated surfaces instead of flattening
// the foreground against the page background.
inline QColor mutedText()
{
    QColor color = antTheme->isDarkMode() ? Qt::white : Qt::black;
    color.setAlphaF(0.25);
    return color;
}

inline QColor borderColor(Ant::Status status, bool enabled, bool hovered, bool focused)
{
    const auto& token = antTheme->tokens();
    if (!enabled)
        return token.colorBorderDisabled;
    if (status == Ant::Status::Error)
        return hovered && !focused ? token.colorErrorBorderHover : token.colorError;
    if (status == Ant::Status::Warning)
        return hovered && !focused ? token.colorWarningHover : token.colorWarning;
    if (focused)
        return token.colorPrimary;
    return hovered ? token.colorPrimaryHover : token.colorBorder;
}

inline QColor backgroundColor(Ant::Variant variant, Ant::Status status, bool enabled, bool hovered, bool focused)
{
    const auto& token = antTheme->tokens();
    if (!enabled)
        return token.colorBgContainerDisabled;
    if (variant == Ant::Variant::Borderless)
        return Qt::transparent;
    if (variant != Ant::Variant::Filled || focused)
        return token.colorBgContainer;
    if (status == Ant::Status::Error)
        return hovered ? token.colorErrorBgHover : token.colorErrorBg;
    if (status == Ant::Status::Warning)
        return hovered ? token.colorWarningBgHover : token.colorWarningBg;
    return hovered ? token.colorFillSecondary : token.colorFillTertiary;
}
} // namespace AntFieldStyle
