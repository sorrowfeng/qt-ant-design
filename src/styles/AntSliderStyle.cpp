#include "AntSliderStyle.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include <algorithm>

#include "styles/AntPalette.h"
#include "widgets/AntSlider.h"

AntSliderStyle::AntSliderStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntSliderStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntSlider>(widget);
}

void AntSliderStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntSlider>(widget);
    AntStyleBase::unpolish(widget);
}

void AntSliderStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntSlider*>(widget))
    {
        drawSlider(option, painter, widget);
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

bool AntSliderStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* slider = qobject_cast<AntSlider*>(widget);
    if (!slider)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(slider);
    option.rect = slider->rect();
    if (slider->isHoveredState())
    {
        option.state |= QStyle::State_MouseOver;
    }
    if (slider->isPressedState())
    {
        option.state |= QStyle::State_Sunken;
    }

    QPainter painter(slider);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, slider);

    return false;
}

void AntSliderStyle::drawSlider(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* slider = qobject_cast<const AntSlider*>(widget);
    if (!slider || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto& cache = slider->layoutCache();
    const auto& metrics = cache.metrics;
    const QRectF groove = cache.grooveRect;
    const QRectF track = cache.trackRect;
    const QRectF handle = cache.valueHandleRect;
    const QRectF activeHandle = slider->isRangeMode()
        ? slider->cachedHandleRectForValue(cache, slider->activeDisplayValue())
        : handle;
    const bool interactive = option->state.testFlag(QStyle::State_Enabled);
    const bool hovered = interactive && (slider->isHoveredState() || slider->isPressedState());
    const QColor railColor = hovered ? token.colorFillSecondary : token.colorFillTertiary;
    const QColor hoverBorder = token.colorPrimaryBorderHover;
    // Disabled track composites another layer of colorFillTertiary over the rail.
    const QColor ink = antTheme->isDarkMode() ? Qt::white : Qt::black;
    const QColor trackColor = !interactive
        ? AntPalette::mix(railColor, ink, qRound(255 * (antTheme->isDarkMode() ? 0.08 : 0.04)) / 255.0)
        : hovered ? hoverBorder : token.colorPrimaryBorder;

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);

    AntStyleBase::drawCrispRoundedRect(painter, groove.toRect(),
        Qt::NoPen, railColor, metrics.railSize / 2.0, metrics.railSize / 2.0);

    if (slider->included())
    {
        AntStyleBase::drawCrispRoundedRect(painter, track.toRect(),
            Qt::NoPen, trackColor, metrics.railSize / 2.0, metrics.railSize / 2.0);
    }

    if (slider->dots())
    {
        const int count = cache.dotCenters.size() - 1;
        if (count > 0)
        {
            const QColor dotBorder = slider->isEnabled() ? token.colorBorderSecondary : token.colorBorderDisabled;
            const QColor activeBorder = slider->isEnabled() ? token.colorPrimaryBorder : token.colorTextDisabled;
            const qreal ratio = slider->valueRatio();
            painter->save();
            painter->setBrush(token.colorBgElevated);
            for (int index = 0; index < cache.dotCenters.size(); ++index)
            {
                const qreal stepRatio = index / static_cast<qreal>(count);
                const auto a = slider->ratioForValue(slider->rangeStart());
                const auto b = slider->ratioForValue(slider->rangeEnd());
                const bool dotActive = slider->isRangeMode()
                    ? stepRatio >= qMin(a, b) && stepRatio <= qMax(a, b)
                    : slider->isReverse() ? stepRatio >= ratio : stepRatio <= ratio;
                painter->setPen(QPen(dotActive ? activeBorder : dotBorder, 1.5));
                painter->drawEllipse(cache.dotCenters.at(index), metrics.dotSize / 2.0, metrics.dotSize / 2.0);
            }
            painter->restore();
        }
    }
    if (!cache.markLayouts.isEmpty())
    {
        const QFont markFont = AntStyleBase::withPixelSize(painter->font(), token.fontSizeSM);
        painter->setFont(markFont);
        for (const auto& mark : cache.markLayouts)
        {
            const bool markActive = slider->isRangeMode()
                ? mark.value >= slider->rangeStart() && mark.value <= slider->rangeEnd()
                : mark.value <= slider->sliderPosition();
            painter->setPen(QPen(markActive ? token.colorPrimaryBorder : token.colorBorderSecondary, 1.5));
            painter->setBrush(token.colorBgElevated);
            painter->drawEllipse(mark.center, metrics.dotSize / 2.0, metrics.dotSize / 2.0);
            painter->setPen(token.colorTextTertiary);
            painter->drawText(mark.textRect, Qt::AlignCenter, mark.text);
        }
    }

    if (slider->focusProgress() > 0.0 && interactive)
    {
        const qreal outer = 6 * slider->focusProgress();
        painter->setPen(Qt::NoPen);
        painter->setBrush(AntPalette::alpha(token.colorPrimary, 0.2 * slider->focusProgress()));
        painter->drawEllipse(activeHandle.adjusted(-outer, -outer, outer, outer));
    }

    auto drawHandle = [&](QRectF rect, int index) {
        const bool focused = slider->hasFocus() && (!slider->isRangeMode() || slider->m_activeRangeHandle == index);
        const bool active = interactive && (focused || slider->m_hoveredHandle == index);
        if (!active)
        {
            const QPointF center = rect.center();
            rect.setSize(QSizeF(metrics.handleSize, metrics.handleSize));
            rect.moveCenter(center);
        }
        // CSS box-shadow spreads outwards. A centered pen would shrink the handle.
        const qreal spread = active ? 2.5 : 2.0;
        painter->setPen(Qt::NoPen);
        painter->setBrush(!interactive ? AntPalette::mix(token.colorBgContainer, ink, 0.25)
                                       : active ? token.colorPrimary : trackColor);
        painter->drawEllipse(rect.adjusted(-spread, -spread, spread, spread));
        painter->setBrush(token.colorBgElevated);
        painter->drawEllipse(rect);
    };
    if (slider->isRangeMode())
    {
        drawHandle(cache.rangeStartHandleRect, 0);
        drawHandle(cache.rangeEndHandleRect, 1);
    }
    else
        drawHandle(handle, 0);

    painter->restore();
}
