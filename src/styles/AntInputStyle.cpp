#include "AntInputStyle.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>

#include "widgets/AntInput.h"
#include "AntFieldStyle_p.h"

AntInputStyle::AntInputStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntInputStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntInput>(widget);
}

void AntInputStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntInput>(widget);
    AntStyleBase::unpolish(widget);
}

void AntInputStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if ((element == QStyle::PE_Widget || element == QStyle::PE_PanelLineEdit) && qobject_cast<const AntInput*>(widget))
    {
        drawInputFrame(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntInputStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    const auto* input = qobject_cast<const AntInput*>(widget);
    if (type == QStyle::CT_LineEdit && input)
    {
        const auto m = input->metrics();
        return QSize(std::max(size.width(), 220), m.height);
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntInputStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* input = qobject_cast<AntInput*>(widget);
    if (!input)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(input);
    QPainter painter(input);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, input);

    return false;
}

void AntInputStyle::drawInputFrame(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* input = qobject_cast<const AntInput*>(widget);
    if (!input || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto m = input->metrics();
    const QRectF frame(option->rect);
    const auto variant = input->variant();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const bool enabled = input->isEnabled();
    const bool focused = enabled && input->isInputFocused();
    const bool hovered = enabled && input->isInputHovered();
    const QColor border = AntFieldStyle::animated(input->m_frameTransition, input->borderColor(),
        [&](bool hover, bool focus) {
            return AntFieldStyle::borderColor(input->status(), enabled, hover, focus);
        });
    const QPen outline(border, token.lineWidth);
    switch (variant)
    {
    case Ant::Variant::Borderless:
        if (focused && token.lineWidthFocus > 0)
            drawCrispRoundedRect(painter, option->rect, outline, Qt::NoBrush, m.radius, m.radius);
        break;
    case Ant::Variant::Underlined:
        // Input keeps its container background even when disabled.
        painter->fillRect(frame, token.colorBgContainer);
        painter->fillRect(QRectF(frame.left(), frame.bottom() - token.lineWidth, frame.width(), token.lineWidth), border);
        break;
    case Ant::Variant::Filled:
    case Ant::Variant::Outlined:
    {
        const auto background = [&](bool hover, bool focus) {
            return AntFieldStyle::backgroundColor(variant, input->status(), enabled, hover, focus);
        };
        const QColor bg = AntFieldStyle::animated(input->m_frameTransition, background(hovered, focused), background);
        const bool hideBorder = variant == Ant::Variant::Filled && enabled && !focused;
        drawCrispRoundedRect(painter, option->rect, hideBorder ? QPen(Qt::NoPen) : outline, bg, m.radius, m.radius);
        break;
    }
    }

    // Addons and Input.Search suffix button only make sense on outlined; on other variants they'd look wrong
    if (variant == Ant::Variant::Outlined)
    {
        const QRect beforeRect = input->addonBeforeRect();
        const QRect afterRect = input->addonAfterRect();
        const QRect searchRect = input->searchButtonRect();
        const bool hasSegments = (beforeRect.isValid() && !beforeRect.isEmpty())
            || (afterRect.isValid() && !afterRect.isEmpty())
            || (searchRect.isValid() && !searchRect.isEmpty());

        if (hasSegments)
        {
            QPainterPath clip;
            clip.addRoundedRect(frame, m.radius, m.radius);
            painter->save();
            painter->setClipPath(clip);
            painter->setPen(Qt::NoPen);
            painter->setBrush(enabled ? token.colorFillQuaternary : token.colorBgContainerDisabled);
            if (beforeRect.isValid() && !beforeRect.isEmpty())
            {
                painter->drawRect(beforeRect);
            }
            if (afterRect.isValid() && !afterRect.isEmpty())
            {
                painter->drawRect(afterRect);
            }
            if (searchRect.isValid() && !searchRect.isEmpty())
            {
                painter->setBrush(enabled ? token.colorBgContainer : token.colorBgContainerDisabled);
                painter->drawRect(searchRect);
            }
            painter->restore();

            painter->setPen(QPen(border, token.lineWidth));
            auto drawDivider = [&](qreal x) {
                painter->drawLine(QPointF(x, frame.top()), QPointF(x, frame.bottom()));
            };
            if (beforeRect.isValid() && !beforeRect.isEmpty())
            {
                drawDivider(beforeRect.right() + 0.5);
            }
            if (afterRect.isValid() && !afterRect.isEmpty())
            {
                drawDivider(afterRect.left() - 0.5);
            }
            if (searchRect.isValid() && !searchRect.isEmpty())
            {
                drawDivider(searchRect.left() - 0.5);
            }

            AntStyleBase::drawCrispRoundedRect(painter, frame.toRect(), QPen(border, token.lineWidth),
                Qt::NoBrush, m.radius, m.radius);
        }
    }

    painter->restore();
}
