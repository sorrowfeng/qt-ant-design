#include "AntListStyle.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "core/AntStyleBase.h"
#include "styles/AntPalette.h"
#include "widgets/AntList.h"

AntListStyle::AntListStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntList>();
}

void AntListStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntList>(widget);
}

void AntListStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntList>(widget);
    AntStyleBase::unpolish(widget);
}

void AntListStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntList*>(widget))
    {
        drawList(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntListStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntListStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* list = qobject_cast<AntList*>(widget);
    if (!list)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(list);
    option.rect = list->rect();
    QPainter painter(list);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, list);

    return true;
}

void AntListStyle::drawList(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* list = qobject_cast<const AntList*>(widget);
    if (!list || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    if (list->isBordered())
    {
        AntStyleBase::drawCrispRoundedRect(painter, option->rect,
            QPen(token.colorBorder, token.lineWidth), Qt::NoBrush, token.borderRadiusLG, token.borderRadiusLG);
    }

    if (list->isSplit())
    {
        const QRect content = list->contentRect();
        auto divider = [&](int y) {
            painter->fillRect(QRect(content.left(), y, content.width(), token.lineWidth), token.colorSplit);
        };
        if (list->headerWidget())
            divider(content.top() - token.lineWidth);
        painter->setClipRect(content);
        bool hasNext = list->footerWidget() != nullptr;
        for (int i = list->itemCount() - 1; i >= 0; --i)
        {
            const auto* item = list->itemAt(i);
            if (!item || item->isHidden())
                continue;
            if (hasNext && content.intersects(item->geometry()))
                divider(item->geometry().bottom() + 1 - token.lineWidth);
            hasNext = true;
        }
    }

    painter->restore();
}
