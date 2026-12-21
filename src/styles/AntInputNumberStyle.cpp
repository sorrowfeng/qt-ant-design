#include "AntInputNumberStyle.h"
#include "AntFieldStyle_p.h"
#include "AntPickerStyle_p.h"

#include <QApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionSpinBox>

#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntInputNumber.h"

namespace
{
struct InputNumberMetrics
{
    int height = 32;
    int fontSize = 14;
    int radius = 6;
    int paddingX = 11;
    int handlerWidth = 22;
};

InputNumberMetrics metricsFor(const AntInputNumber* input)
{
    const auto& token = antTheme->tokens();
    InputNumberMetrics metrics;
    metrics.height = token.controlHeight;
    metrics.fontSize = token.fontSize;
    metrics.radius = token.borderRadius;
    metrics.paddingX = token.paddingSM;
    metrics.handlerWidth = token.controlHeightSM - 2 * token.lineWidth;

    if (!input)
    {
        return metrics;
    }

    switch (input->inputSize())
    {
    case Ant::Size::Large:
        metrics.height = token.controlHeightLG;
        metrics.fontSize = token.fontSizeLG;
        metrics.radius = token.borderRadiusLG;
        break;
    case Ant::Size::Small:
        metrics.height = token.controlHeightSM;
        metrics.fontSize = token.fontSize;
        metrics.radius = token.borderRadiusSM;
        metrics.paddingX = token.paddingXS;
        break;
    case Ant::Size::Middle:
        break;
    }

    return metrics;
}

QRectF controlRectFor(const AntInputNumber* input, const QRect& rect)
{
    const InputNumberMetrics metrics = metricsFor(input);
    return QRectF(0, (rect.height() - metrics.height) / 2.0, rect.width(), metrics.height);
}

bool focusedFor(const AntInputNumber* input)
{
    if (!input)
    {
        return false;
    }
    if (input->hasFocus())
    {
        return true;
    }
    const QWidget* focusWidget = QApplication::focusWidget();
    return focusWidget && input->isAncestorOf(focusWidget);
}

bool handlersVisibleFor(const AntInputNumber* input)
{
    return input && !input->isReadOnly() && input->controlsVisible() && input->isEnabled() && input->controlsProgress() > 0.01;
}

int handlerWidthFor(const AntInputNumber* input, const InputNumberMetrics& metrics)
{
    if (!handlersVisibleFor(input))
    {
        return 0;
    }
    return qRound(metrics.handlerWidth * input->controlsProgress());
}

int addonAfterWidthFor(const AntInputNumber* input, const InputNumberMetrics& metrics)
{
    if (!input || input->addonAfterText().isEmpty())
    {
        return 0;
    }
    const QFont font = AntStyleBase::withPixelSize(input->font(), metrics.fontSize);
    return QFontMetrics(font).horizontalAdvance(input->addonAfterText()) + metrics.paddingX * 2;
}
}

AntInputNumberStyle::AntInputNumberStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntInputNumberStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntInputNumber>(widget);
}

void AntInputNumberStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntInputNumber>(widget);
    AntStyleBase::unpolish(widget);
}

void AntInputNumberStyle::drawComplexControl(ComplexControl control,
                                             const QStyleOptionComplex* option,
                                             QPainter* painter,
                                             const QWidget* widget) const
{
    if (control == QStyle::CC_SpinBox && qobject_cast<const AntInputNumber*>(widget))
    {
        drawSpinBox(option, painter, widget);
        return;
    }

    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QRect AntInputNumberStyle::subControlRect(ComplexControl control,
                                          const QStyleOptionComplex* option,
                                          SubControl subControl,
                                          const QWidget* widget) const
{
    if (control == QStyle::CC_SpinBox)
    {
        const auto* input = qobject_cast<const AntInputNumber*>(widget);
        const auto& token = antTheme->tokens();
        const InputNumberMetrics metrics = metricsFor(input);
        const QRectF controlRect = controlRectFor(input, option ? option->rect : QRect());
        const int handlerWidth = handlerWidthFor(input, metrics);
        const int addonAfterWidth = addonAfterWidthFor(input, metrics);

        if (subControl == SC_SpinBoxEditField)
        {
            const bool sides = input && (input->variant() == Ant::Variant::Outlined || input->variant() == Ant::Variant::Filled);
            const int margin = metrics.paddingX - (sides ? 0 : token.lineWidth) - 2;
            return controlRect.adjusted(margin, token.lineWidth, -(margin + handlerWidth + addonAfterWidth),
                                        -token.lineWidth).toRect();
        }
        if (subControl == SC_SpinBoxUp || subControl == SC_SpinBoxDown)
        {
            if (handlerWidth <= 0)
                return {};
            const int h = (controlRect.height() - 2 * token.lineWidth) / 2;
            return QRect(controlRect.right() - handlerWidth - token.lineWidth - addonAfterWidth,
                         controlRect.top() + token.lineWidth + (subControl == SC_SpinBoxDown ? h : 0),
                         handlerWidth, h);
        }
        if (subControl == SC_SpinBoxFrame)
        {
            return controlRect.toRect();
        }
    }

    return QProxyStyle::subControlRect(control, option, subControl, widget);
}

QSize AntInputNumberStyle::sizeFromContents(ContentsType type,
                                            const QStyleOption* option,
                                            const QSize& contentsSize,
                                            const QWidget* widget) const
{
    if (type == CT_SpinBox && qobject_cast<const AntInputNumber*>(widget))
    {
        const auto* input = qobject_cast<const AntInputNumber*>(widget);
        const InputNumberMetrics metrics = metricsFor(input);
        return QSize(qMax(contentsSize.width(), 90), metrics.height);
    }

    return QProxyStyle::sizeFromContents(type, option, contentsSize, widget);
}

bool AntInputNumberStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* input = qobject_cast<AntInputNumber*>(widget);
    if (!input)
    {
        return false;
    }

    QStyleOptionSpinBox option;
    option.initFrom(input);
    option.rect = input->rect();
    option.subControls = SC_SpinBoxFrame | SC_SpinBoxEditField;
    if (input->controlsVisible())
    {
        option.subControls |= SC_SpinBoxUp | SC_SpinBoxDown;
    }
    if (input->isHoveredState())
    {
        option.state |= State_MouseOver;
    }
    if (focusedFor(input))
    {
        option.state |= State_HasFocus;
    }
    option.activeSubControls = input->activeSubControl();
    if (input->isStepPressed())
    {
        option.state |= State_Sunken;
    }
    option.stepEnabled = QAbstractSpinBox::StepNone;
    if (input->stepEnabledFlags().testFlag(QAbstractSpinBox::StepUpEnabled))
    {
        option.stepEnabled |= QAbstractSpinBox::StepUpEnabled;
    }
    if (input->stepEnabledFlags().testFlag(QAbstractSpinBox::StepDownEnabled))
    {
        option.stepEnabled |= QAbstractSpinBox::StepDownEnabled;
    }

    QPainter painter(input);
    drawComplexControl(CC_SpinBox, &option, &painter, input);

    return true;
}

void AntInputNumberStyle::drawSpinBox(const QStyleOptionComplex* option, QPainter* painter, const QWidget* widget) const
{
    const auto* input = qobject_cast<const AntInputNumber*>(widget);
    if (!input || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const InputNumberMetrics metrics = metricsFor(input);
    const QRectF control = controlRectFor(input, option->rect);
    const int addonAfterWidth = addonAfterWidthFor(input, metrics);
    const bool disabled = !input->isEnabled();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    AntPickerStyle::draw(painter, control, input->m_frameTransition, input->size(),
        input->status(), input->variant(), !disabled, input->isHoveredState(), focusedFor(input),
        AntPickerStyle::Family::Input);

    if (addonAfterWidth > 0)
    {
        const QRectF addonRect(control.right() - addonAfterWidth, control.top(), addonAfterWidth, control.height());
        QPainterPath clip;
        clip.addRoundedRect(control, metrics.radius, metrics.radius);
        painter->save();
        painter->setClipPath(clip);
        painter->setPen(Qt::NoPen);
        painter->setBrush(disabled ? token.colorBgContainerDisabled : token.colorFillQuaternary);
        painter->drawRect(addonRect.adjusted(0, 1, 0, -1));
        painter->restore();

        painter->setPen(QPen(disabled ? token.colorBorderDisabled : token.colorSplit, token.lineWidth));
        painter->drawLine(QPointF(addonRect.left(), control.top()), QPointF(addonRect.left(), control.bottom()));

        const QFont addonFont = AntStyleBase::withPixelSize(painter->font(), metrics.fontSize);
        painter->setFont(addonFont);
        painter->setPen(disabled ? AntFieldStyle::mutedText() : token.colorText);
        painter->drawText(addonRect, Qt::AlignCenter, input->addonAfterText());
    }

    painter->restore();
}
