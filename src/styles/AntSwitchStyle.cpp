#include "AntSwitchStyle.h"

#include <QEvent>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QStyleOption>
#include <QtMath>

#include "styles/AntPalette.h"
#include "widgets/AntIcon.h"
#include "widgets/AntSwitch.h"

#include "core/AntSpinner.h"

namespace
{
constexpr qreal loadingOpacity = 0.65;

void drawHandleShadow(QPainter* painter, const QRectF& handle)
{
    // Approximate the Switch handleShadow token (0 2px 4px rgba(0,35,11,.2)).
    const QRectF shadow = handle.translated(0, 2);
    for (int spread = 4; spread >= -2; --spread)
    {
        const qreal radius = handle.height() / 2 + spread;
        const qreal weight = qExp(-spread * spread / 8.0);
        painter->setBrush(QColor(0, 35, 11, qRound(12 * weight)));
        painter->drawRoundedRect(shadow.adjusted(-spread, -spread, spread, spread), radius, radius);
    }
}
}

AntSwitchStyle::AntSwitchStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntSwitchStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntSwitch>(widget);
}

void AntSwitchStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntSwitch>(widget);
    AntStyleBase::unpolish(widget);
}

void AntSwitchStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntSwitch*>(widget))
    {
        drawSwitch(option, painter, widget);
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

bool AntSwitchStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* sw = qobject_cast<AntSwitch*>(widget);
    if (!sw)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(sw);
    option.rect = sw->rect();
    if (sw->isChecked())
    {
        option.state |= QStyle::State_On;
    }
    else
    {
        option.state |= QStyle::State_Off;
    }
    if (sw->isHoveredState())
    {
        option.state |= QStyle::State_MouseOver;
    }
    if (sw->isPressedState())
    {
        option.state |= QStyle::State_Sunken;
    }

    QPainter painter(sw);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, sw);

    return false;
}

void AntSwitchStyle::drawSwitch(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* sw = qobject_cast<const AntSwitch*>(widget);
    if (!sw || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto& cache = sw->layoutCache();
    const auto& metrics = cache.metrics;
    const QRectF track = cache.trackRect;
    const QRectF handle = cache.handleRect;
    const bool disabled = !option->state.testFlag(QStyle::State_Enabled) || sw->isLoading();
    const qreal progress = sw->handleProgress();
    const qreal hover = disabled ? 0.0 : sw->m_hoverAnimation->currentValue().toReal();
    const qreal radius = track.height() / 2.0;

    // CSS opacity applies once to the whole group, including the white handle.
    // Compositing each part separately would tint the handle with the track.
    QImage layer;
    QPainter layerPainter;
    QPainter* const target = painter;
    const QRect bounds = track.adjusted(-4, -4, 4, 4).toAlignedRect().intersected(sw->rect());
    const qreal dpr = painter->device()->devicePixelRatioF();
    if (disabled)
    {
        layer = QImage(QSize(qCeil(bounds.width() * dpr), qCeil(bounds.height() * dpr)),
                       QImage::Format_ARGB32_Premultiplied);
        layer.setDevicePixelRatio(dpr);
        layer.fill(Qt::transparent);
        if (layerPainter.begin(&layer))
        {
            layerPainter.translate(-bounds.topLeft());
            painter = &layerPainter;
        }
    }

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    painter->setPen(Qt::NoPen);
    // The global text tokens are flattened on colorBgBase. Keep the original
    // quaternary/tertiary alpha here so custom and dark surfaces show through.
    const QColor off = AntPalette::alpha(antTheme->isDarkMode() ? Qt::white : Qt::black, 0.25 + 0.20 * hover);
    const QColor on = AntPalette::mix(token.colorPrimary, token.colorPrimaryHover, hover);
    const qreal alpha = off.alphaF() * (1.0 - progress) + progress;
    painter->setBrush(AntPalette::alpha(AntPalette::mix(off, on, progress / alpha), alpha));
    painter->drawRoundedRect(track, radius, radius);

    if (!sw->checkedText().isEmpty() || !sw->uncheckedText().isEmpty())
    {
        painter->save();
        QPainterPath clip;
        clip.addRoundedRect(track, radius, radius);
        painter->setClipPath(clip, Qt::IntersectClip);
        painter->setFont(AntStyleBase::withPixelSize(sw->font(), metrics.fontSize));
        painter->setPen(token.colorTextLightSolid);
        const qreal textWidth = track.width() - metrics.innerMaxMargin - metrics.innerMinMargin;
        const qreal distance = track.width() - metrics.trackHeight;
        const qreal shift = sw->handleStretch() * metrics.trackPadding
            * (sw->size() == Ant::Size::Small ? 1 : 2);
        const auto drawLabel = [&](const QString& label, qreal start) {
            const qreal x = sw->isRightToLeft() ? track.right() - start - textWidth : track.left() + start;
            painter->drawText(QRectF(x, track.top(), textWidth, track.height()), Qt::AlignCenter, label);
        };
        drawLabel(sw->checkedText(), metrics.innerMinMargin - distance * (1.0 - progress) - shift);
        drawLabel(sw->uncheckedText(), metrics.innerMaxMargin + distance * progress + shift);
        painter->restore();
    }

    drawHandleShadow(painter, handle);
    painter->setBrush(token.colorTextLightSolid);
    painter->drawRoundedRect(handle, handle.height() / 2.0, handle.height() / 2.0);

    if (sw->isLoading())
    {
        const qreal size = sw->size() == Ant::Size::Small ? metrics.fontSize * 0.75 : token.fontSize;
        const QColor color = sw->isChecked() ? token.colorPrimary : QColor(Qt::black);
        const QPixmap icon = AntIcon::renderPixmap(QStringLiteral("Loading"), qCeil(size * dpr), color);
        painter->save();
        painter->translate(handle.center());
        painter->setOpacity(sw->isChecked() ? 1.0 : loadingOpacity);
        const QRectF iconRect(-size / 2, -size / 2, size, size);
        if (icon.isNull())
        {
            AntSpinner::drawArc(painter, iconRect.adjusted(1, 1, -1, -1), color, -sw->loadingAngle(), 100, 1.2);
        }
        else
        {
            painter->rotate(sw->loadingAngle());
            painter->drawPixmap(iconRect, icon, icon.rect());
        }
        painter->restore();
    }

    // Standalone windows have no parent surface for the sibling focus frame.
    if (sw->isWindow() && sw->m_focusVisible && option->state.testFlag(QStyle::State_HasFocus) && !disabled)
    {
        const qreal width = token.lineWidthFocus;
        const qreal offset = sw->rect().contains(track.adjusted(-width - 1, -width - 1, width + 1, width + 1).toAlignedRect())
            ? width / 2 + 1 : -width / 2;
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(token.colorPrimaryBorder, width));
        painter->drawRoundedRect(track.adjusted(-offset, -offset, offset, offset), radius + offset, radius + offset);
    }

    painter->restore();
    if (layerPainter.isActive())
    {
        layerPainter.end();
        target->save();
        target->setOpacity(target->opacity() * loadingOpacity);
        target->drawImage(bounds.topLeft(), layer);
        target->restore();
    }
}
