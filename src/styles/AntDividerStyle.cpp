#include "AntDividerStyle.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "widgets/AntDivider.h"

AntDividerStyle::AntDividerStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntDivider>();
}

void AntDividerStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntDivider>(widget);
}

void AntDividerStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntDivider>(widget);
    AntStyleBase::unpolish(widget);
}

void AntDividerStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntDivider*>(widget))
    {
        drawDivider(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntDividerStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntDividerStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* divider = qobject_cast<AntDivider*>(widget);
    if (!divider)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(divider);
    option.rect = divider->rect();
    QPainter painter(divider);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, divider);

    return true;
}

void AntDividerStyle::drawDivider(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* divider = qobject_cast<const AntDivider*>(widget);
    if (!divider || !painter || !option)
    {
        return;
    }

    const auto& cache = divider->paintCache(option->rect);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);

    if (cache.horizontal)
    {
        painter->setPen(cache.linePen);
        if (!cache.hasTitle)
        {
            painter->drawLine(cache.firstLine);
        }
        else
        {
            painter->drawLine(cache.firstLine);
            painter->drawLine(cache.secondLine);

            painter->setPen(cache.textColor);
            painter->setFont(cache.titleFont);
            painter->drawText(cache.textRect, Qt::AlignCenter, cache.text);
        }
    }
    else
    {
        painter->setPen(cache.linePen);
        painter->drawLine(cache.firstLine);
    }

    painter->restore();
}
