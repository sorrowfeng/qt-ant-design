#include "AntRadioStyle.h"
#include "AntFieldStyle_p.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOptionButton>

#include "widgets/AntRadio.h"
#include "styles/AntPalette.h"

AntRadioStyle::AntRadioStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntRadioStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntRadio>(widget);
}

void AntRadioStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntRadio>(widget);
    AntStyleBase::unpolish(widget);
}

void AntRadioStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::CE_RadioButton)
    {
        const auto* radio = qobject_cast<const AntRadio*>(widget);
        const auto* bopt = qstyleoption_cast<const QStyleOptionButton*>(option);
        if (!radio || !bopt || !painter)
        {
            return;
        }

        const auto& token = antTheme->tokens();
        const bool enabled = bopt->state.testFlag(QStyle::State_Enabled);
        const bool hovered = bopt->state.testFlag(QStyle::State_MouseOver);
        const bool pressed = bopt->state.testFlag(QStyle::State_Sunken);
        if (radio->isButtonStyle())
        {
            const QRectF frame = radio->buttonFrameRect();
            const QPainterPath& path = radio->buttonSegmentPath();
            QColor border = token.colorBorder;
            QColor bg = token.colorBgContainer;
            QColor text = token.colorText;
            if (!enabled)
            {
                border = token.colorBorderDisabled;
                bg = token.colorBgContainerDisabled;
                text = AntFieldStyle::mutedText();
            }
            else if (radio->isChecked())
            {
                border = token.colorPrimary;
                bg = pressed ? token.colorPrimaryActive : (hovered ? token.colorPrimaryHover : token.colorPrimary);
                text = token.colorTextLightSolid;
            }
            else if (hovered)
            {
                border = token.colorPrimary;
                text = token.colorPrimary;
            }

            painter->save();
            painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
            painter->setPen(QPen(border, token.lineWidth));
            painter->setBrush(bg);
            painter->drawPath(path);

            painter->setFont(radio->radioFont());
            painter->setPen(text);
            painter->drawText(frame, Qt::AlignCenter, radio->text());
            painter->restore();
            return;
        }

        const QRectF circle = radio->indicatorRect();

        const QColor border = radio->indicatorBorderColor();
        const QColor background = radio->indicatorBackgroundColor();
        painter->save();
        painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter->setPen(QPen(border, token.lineWidth));
        painter->setBrush(background);
        const qreal halfLine = token.lineWidth / 2.0;
        painter->drawEllipse(circle.adjusted(halfLine, halfLine, -halfLine, -halfLine));

        const qreal progress = radio->m_markAnimation.state() == QAbstractAnimation::Running
            ? radio->m_markAnimation.currentValue().toReal() : (radio->isChecked() ? 1.0 : 0.0);
        if (progress > 0)
        {
            const qreal dotSize = qMax(0, token.fontSizeLG - (token.paddingXXS + token.lineWidth) * 2) * progress;
            painter->setPen(Qt::NoPen);
            painter->setBrush(enabled ? token.colorTextLightSolid : AntFieldStyle::mutedText());
            painter->drawEllipse(circle.center(), dotSize / 2, dotSize / 2);
        }

        if (!radio->text().isEmpty())
        {
            painter->setFont(radio->radioFont());
            painter->setPen(enabled ? token.colorText : AntFieldStyle::mutedText());
            painter->drawText(radio->textRect(), (radio->isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, radio->text());
        }
        painter->restore();
        return;
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

int AntRadioStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    if (qobject_cast<const AntRadio*>(widget))
    {
        switch (metric)
        {
        case QStyle::PM_ExclusiveIndicatorWidth:
        case QStyle::PM_ExclusiveIndicatorHeight:
            return antTheme->tokens().fontSizeLG;
        case QStyle::PM_RadioButtonLabelSpacing:
            return antTheme->tokens().paddingXS;
        default:
            break;
        }
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

bool AntRadioStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* radio = qobject_cast<AntRadio*>(widget);
    if (!radio)
    {
        return false;
    }

    QStyleOptionButton option;
    option.initFrom(radio);
    option.rect = radio->rect();
    option.text = radio->text();
    option.state |= radio->isChecked() ? QStyle::State_On : QStyle::State_Off;
    if (radio->isHoveredState())
    {
        option.state |= QStyle::State_MouseOver;
    }
    if (radio->isPressedState())
    {
        option.state |= QStyle::State_Sunken;
    }

    QPainter painter(radio);
    drawControl(QStyle::CE_RadioButton, &option, &painter, radio);

    return false;
}
