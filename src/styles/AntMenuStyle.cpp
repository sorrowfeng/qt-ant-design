#include "AntMenuStyle.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>

#include "styles/AntPalette.h"
#include "widgets/AntMenu.h"

AntMenuStyle::AntMenuStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntMenuStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    if (qobject_cast<AntMenu*>(widget))
    {
        widget->installEventFilter(this);
        widget->setAttribute(Qt::WA_Hover);
    }
}

void AntMenuStyle::unpolish(QWidget* widget)
{
    if (qobject_cast<AntMenu*>(widget))
    {
        widget->removeEventFilter(this);
    }
    AntStyleBase::unpolish(widget);
}

void AntMenuStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntMenu*>(widget))
    {
        drawMenu(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntMenuStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

void AntMenuStyle::drawMenu(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* menu = qobject_cast<const AntMenu*>(widget);
    if (!menu || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    const Ant::MenuMode mode = menu->mode();
    const Ant::MenuTheme menuTheme = menu->menuTheme();

    // Background
    // A compact menu sits inside the popup's padded surface.
    QColor bgColor = menu->isCompact() ? token.colorBgElevated : token.colorBgContainer;
    if (menuTheme == Ant::MenuTheme::Dark)
    {
        const QColor custom = menu->darkItemColors().background;
        if (custom.isValid())
            bgColor = custom;
        else if (!menu->isCompact() || !antTheme->isDarkMode())
            bgColor = token.colorBgMenuDark;
    }
    painter->fillRect(option->rect, bgColor);

    // Border line
    if (menu->isBordered() && !menu->isCompact() && menuTheme != Ant::MenuTheme::Dark)
    {
        QRect border = option->rect;
        if (mode == Ant::MenuMode::Horizontal)
            border.setTop(border.bottom() + 1 - token.lineWidth);
        else
            border.setLeft(border.right() + 1 - token.lineWidth);
        painter->fillRect(border, token.colorSplit);
    }

    painter->restore();
}
