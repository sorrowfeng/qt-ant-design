#include "AntDrawerStyle.h"

#include <QEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QStyleOption>

#include "styles/AntPopupShadow_p.h"
#include "widgets/AntFeedbackBackdrop_p.h"
#include "widgets/AntDrawer.h"

AntDrawerStyle::AntDrawerStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntDrawerStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntDrawer>(widget);
}

void AntDrawerStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntDrawer>(widget);
    AntStyleBase::unpolish(widget);
}

void AntDrawerStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntDrawer*>(widget))
    {
        drawDrawer(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntDrawerStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntDrawerStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* drawer = qobject_cast<AntDrawer*>(widget);
    if (!drawer)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(drawer);
    option.rect = event->rect();
    QPainter painter(drawer);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, drawer);

    return true;
}

void AntDrawerStyle::drawDrawer(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* drawer = qobject_cast<const AntDrawer*>(widget);
    if (!drawer || !painter || !option)
    {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    drawer->m_backdrop->paint(painter, drawer->rect(), drawer->maskProgress());
    painter->setOpacity(painter->opacity() * drawer->maskProgress());
    AntPopupShadow::drawForPanel(*painter, drawer->currentPanelGeometry());
    painter->restore();
}
