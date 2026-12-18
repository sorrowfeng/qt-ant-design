#include "AntCascaderStyle.h"
#include "AntPickerStyle_p.h"

#include <QtMath>
#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include <algorithm>

#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntCascader.h"



AntCascaderStyle::AntCascaderStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntCascader>();
}

void AntCascaderStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntCascader>(widget);
}

void AntCascaderStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntCascader>(widget);
    AntStyleBase::unpolish(widget);
}

void AntCascaderStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntCascader*>(widget))
    {
        drawCascader(option, painter, widget);
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

bool AntCascaderStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* cascader = qobject_cast<AntCascader*>(widget);
    if (!cascader)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(cascader);
    option.rect = cascader->rect();
    if (cascader->isHoveredState())
    {
        option.state |= QStyle::State_MouseOver;
    }
    if (cascader->isPressedState())
    {
        option.state |= QStyle::State_Sunken;
    }
    if (cascader->isOpen())
    {
        option.state |= QStyle::State_On;
    }

    QPainter painter(cascader);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, cascader);

    return true;
}

void AntCascaderStyle::drawCascader(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* cascader = qobject_cast<const AntCascader*>(widget);
    if (!cascader || !painter || !option)
    {
        return;
    }

    const auto* select = cascader;
    const auto m = select->metrics();
    const auto& token = antTheme->tokens();
    const QRectF control = select->controlRect();
    const bool disabled = !select->isEnabled();
    const bool focused = select->hasFocus() || select->isOpen();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    AntPickerStyle::draw(painter, control, select->m_frameTransition, select->size(),
        select->status(), select->variant(), !disabled, select->m_hovered, focused,
        AntPickerStyle::Family::Select);

    const bool hasValue = !select->value().isEmpty();
    const QString text = hasValue ? select->displayText() : select->placeholder();
    QColor textColor = hasValue ? token.colorText : AntFieldStyle::mutedText();
    if (disabled)
    {
        textColor = AntFieldStyle::mutedText();
    }

    const QFont font = AntStyleBase::withPixelSize(painter->font(), m.fontSize);
    painter->setFont(font);
    painter->setPen(textColor);
    const QRectF textRect = control.adjusted(m.paddingX, 0, -(m.arrowWidth + m.paddingX), 0);
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, painter->fontMetrics().elidedText(text, Qt::ElideRight, qFloor(textRect.width())));

    const QRectF arrow = select->clearButtonRect(m);
    if (select->canClear())
        AntPickerStyle::icon(*painter, Ant::IconType::CloseCircle, arrow, AntFieldStyle::mutedText());
    else
    {
        painter->translate(arrow.center());
        painter->rotate(select->arrowRotation());
        painter->translate(-arrow.center());
        AntPickerStyle::icon(*painter, Ant::IconType::Down, arrow, AntFieldStyle::mutedText());
    }
    painter->restore();
}
