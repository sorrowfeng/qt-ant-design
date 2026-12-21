#include "AntPopoverStyle.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>

#include "styles/AntPopupShadow_p.h"
#include "styles/AntIconSvgRenderer.h"
#include "widgets/AntIcon.h"
#include "widgets/AntPopover.h"

namespace
{
QColor titleIconColor(Ant::IconType iconType)
{
    const auto& token = antTheme->tokens();
    switch (iconType)
    {
    case Ant::IconType::CheckCircle:
        return token.colorSuccess;
    case Ant::IconType::ExclamationCircle:
        return token.colorWarning;
    case Ant::IconType::CloseCircle:
        return token.colorError;
    case Ant::IconType::InfoCircle:
        return token.colorPrimary;
    default:
        return token.colorTextTertiary;
    }
}

QPainterPath popoverSurfacePath(const QRect& bubble, const QPolygonF& arrow, int radius)
{
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    path.addRoundedRect(QRectF(bubble), radius, radius);
    if (!arrow.isEmpty())
    {
        QPainterPath arrowPath;
        arrowPath.addPolygon(arrow);
        arrowPath.closeSubpath();
        path = path.united(arrowPath);
    }
    return path;
}

void drawTitleIcon(QPainter& painter, const QRectF& rect, Ant::IconType iconType)
{
    if (iconType == Ant::IconType::None)
    {
        return;
    }

    const QString name = AntIcon::iconNameForType(iconType) + QStringLiteral("Filled");
    if (AntIconSvgRenderer::drawIcon(painter, name, rect, titleIconColor(iconType)))
        return;
    const AntIcon::IconPaths paths = AntIcon::builtinPaths(iconType, Ant::IconTheme::Filled);
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(titleIconColor(iconType));
    painter.drawPath(AntIcon::transformPath(paths.primary, rect));
    if (!paths.secondary.isEmpty())
    {
        painter.setBrush(antTheme->tokens().colorTextLightSolid);
        painter.drawPath(AntIcon::transformPath(paths.secondary, rect));
    }
    painter.restore();
}
} // namespace

AntPopoverStyle::AntPopoverStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntPopoverStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntPopover>(widget);
}

void AntPopoverStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntPopover>(widget);
    AntStyleBase::unpolish(widget);
}

void AntPopoverStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntPopover*>(widget))
    {
        drawPopover(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntPopoverStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntPopoverStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* popover = qobject_cast<AntPopover*>(widget);
    if (!popover)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(popover);
    option.rect = popover->rect();
    QPainter painter(popover);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, popover);

    return true;
}

void AntPopoverStyle::drawPopover(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* popover = qobject_cast<const AntPopover*>(widget);
    if (!popover || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto& layout = popover->popoverLayout();
    const QRect bubble = layout.bubbleRect;
    const QPolygonF& arrow = layout.arrowPolygon;
    const QPainterPath surface = popoverSurfacePath(bubble, arrow, token.borderRadiusLG);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    // Shadow and bubble
    if (popover->isWindow())
        AntPopupShadow::drawForPanel(*painter, bubble, popover->rect());
    painter->setPen(Qt::NoPen);
    painter->setBrush(token.colorBgElevated);
    painter->drawPath(surface);

    // Header
    const bool hasTitleIcon = !popover->title().isEmpty() && popover->titleIconType() != Ant::IconType::None;
    const QRect header = layout.headerRect;
    if (!popover->title().isEmpty())
    {
        QRect titleRect = header;
        if (hasTitleIcon)
        {
            const int size = token.fontSize;
            const QRectF iconRect(header.left(), header.top() + qMax(0, (header.height() - size) / 2), size, size);
            drawTitleIcon(*painter, iconRect, popover->titleIconType());
            titleRect.adjust(size + token.marginXS, 0, 0, 0);
        }
        const bool simpleConfirmation = hasTitleIcon && popover->actionWidget() && popover->content().isEmpty();
        const QFont titleFont = AntStyleBase::withPixelSize(painter->font(), token.fontSize,
                                                           simpleConfirmation ? QFont::Normal : QFont::DemiBold);
        painter->setFont(titleFont);
        painter->setPen(token.colorText);
        painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, popover->title());
    }

    // Body
    const QFont bodyFont = AntStyleBase::withPixelSize(painter->font(), token.fontSize, QFont::Normal);
    painter->setFont(bodyFont);
    painter->setPen(token.colorText);
    painter->drawText(layout.bodyRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, popover->content());

    painter->restore();
}
