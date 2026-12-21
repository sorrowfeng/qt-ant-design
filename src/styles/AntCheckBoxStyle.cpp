#include "AntCheckBoxStyle.h"
#include "AntFieldStyle_p.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOptionButton>

#include "styles/AntPalette.h"
#include "widgets/AntCheckBox.h"

AntCheckBoxStyle::AntCheckBoxStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntCheckBoxStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntCheckBox>(widget);
}

void AntCheckBoxStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntCheckBox>(widget);
    AntStyleBase::unpolish(widget);
}

void AntCheckBoxStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::CE_CheckBox)
    {
        const auto* checkbox = qobject_cast<const AntCheckBox*>(widget);
        const auto* bopt = qstyleoption_cast<const QStyleOptionButton*>(option);
        if (!checkbox || !bopt || !painter)
        {
            return;
        }

        const auto& token = antTheme->tokens();
        const bool enabled = bopt->state.testFlag(QStyle::State_Enabled);
        const auto& layout = checkbox->layoutData();
        const QRectF box = layout.indicatorRect;

        const QColor border = checkbox->indicatorBorderColor();
        const QColor background = checkbox->indicatorBackgroundColor();

        painter->save();
        painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        AntStyleBase::drawCrispRoundedRect(painter, box.toRect(),
            QPen(border, token.lineWidth), background, token.borderRadiusSM, token.borderRadiusSM);

        if (checkbox->isChecked() && !checkbox->isIndeterminate())
        {
            painter->save();
            if (checkbox->m_markAnimation.state() == QAbstractAnimation::Running)
            {
                const qreal t = checkbox->m_markAnimation.currentValue().toReal();
                const qreal scale = QEasingCurve(QEasingCurve::OutBack).valueForProgress(t);
                painter->translate(box.center());
                painter->scale(scale, scale);
                painter->translate(-box.center());
                painter->setOpacity(t);
            }
            painter->setPen(QPen(enabled ? token.colorTextLightSolid : AntFieldStyle::mutedText(),
                                  2.0,
                                  Qt::SolidLine,
                                  Qt::SquareCap,
                                  Qt::MiterJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(layout.checkPath);
            painter->restore();
        }
        else if (checkbox->isIndeterminate())
        {
            painter->fillRect(layout.indeterminateRect, enabled ? token.colorPrimary : AntFieldStyle::mutedText());
        }

        if (!checkbox->text().isEmpty())
        {
            const QFont f = AntStyleBase::withPixelSize(painter->font(), token.fontSize);
            painter->setFont(f);
            painter->setPen(enabled ? token.colorText : AntFieldStyle::mutedText());
            painter->drawText(layout.textRect, (checkbox->isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, checkbox->text());
        }
        painter->restore();
        return;
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

int AntCheckBoxStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    if (qobject_cast<const AntCheckBox*>(widget))
    {
        switch (metric)
        {
        case QStyle::PM_IndicatorWidth:
        case QStyle::PM_IndicatorHeight:
            return antTheme->tokens().controlHeight / 2;
        case QStyle::PM_CheckBoxLabelSpacing:
            return antTheme->tokens().paddingXS;
        default:
            break;
        }
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

bool AntCheckBoxStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* checkbox = qobject_cast<AntCheckBox*>(widget);
    if (!checkbox)
    {
        return false;
    }

    QStyleOptionButton option;
    option.initFrom(checkbox);
    option.rect = checkbox->rect();
    option.text = checkbox->text();
    if (checkbox->isChecked())
    {
        option.state |= QStyle::State_On;
    }
    else
    {
        option.state |= QStyle::State_Off;
    }
    if (checkbox->isIndeterminate())
    {
        option.state |= QStyle::State_NoChange;
    }
    if (checkbox->isHoveredState())
    {
        option.state |= QStyle::State_MouseOver;
    }
    if (checkbox->isPressedState())
    {
        option.state |= QStyle::State_Sunken;
    }

    QPainter painter(checkbox);
    drawControl(QStyle::CE_CheckBox, &option, &painter, checkbox);

    return false;
}
