#include "AntNotificationStyle.h"

#include <QEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QStyleOption>

#include "AntTypographyStyle.h"
#include "widgets/AntFeedbackOverlay_p.h"
#include "widgets/AntNotification.h"

namespace
{
void drawTypeIcon(QPainter& painter, const QRectF& rect, Ant::MessageType type, const QColor& accentColor)
{
    Ant::IconType iconType = Ant::IconType::InfoCircle;
    switch (type)
    {
    case Ant::MessageType::Success:
        iconType = Ant::IconType::CheckCircle;
        break;
    case Ant::MessageType::Warning:
        iconType = Ant::IconType::ExclamationCircle;
        break;
    case Ant::MessageType::Error:
        iconType = Ant::IconType::CloseCircle;
        break;
    case Ant::MessageType::Info:
    default:
        break;
    }
    AntFeedbackOverlay::drawIcon(painter, iconType, rect, accentColor, Ant::IconTheme::Filled);
}
} // namespace

AntNotificationStyle::AntNotificationStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntNotificationStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntNotification>(widget);
}

void AntNotificationStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntNotification>(widget);
    AntStyleBase::unpolish(widget);
}

void AntNotificationStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntNotification*>(widget))
    {
        drawNotification(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntNotificationStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntNotificationStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* notification = qobject_cast<AntNotification*>(widget);
    if (!notification)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(notification);
    option.rect = event->rect();
    QPainter painter(notification);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, notification);

    return true;
}

void AntNotificationStyle::drawNotification(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* notification = qobject_cast<const AntNotification*>(widget);
    if (!notification || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    Q_UNUSED(option)
    const auto& layout = notification->notificationLayout();
    const Ant::MessageType notificationType = notification->notificationType();
    const bool closable = notification->isClosable();
    const bool iconVisible = notification->iconVisible();
    const bool showProgress = notification->showProgress();
    const bool closeHovered = notification->m_closeHovered;
    const QColor accent = layout.accentColor;
    const QRectF card = layout.cardRect;

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    // Shadow
    if (notification->displayMode() == AntNotification::DisplayMode::Popup)
        painter->drawPixmap(QPoint(0, 0), notification->cachedShadowPixmap());

    // Card background
    AntStyleBase::drawCrispRoundedRect(painter, card.toRect(),
        Qt::NoPen,
        token.colorBgElevated,
        layout.radius,
        layout.radius);

    if (iconVisible)
    {
        if (notificationType == Ant::MessageType::Loading)
        {
            notification->drawLoadingIcon(*painter, layout.iconRect);
        }
        else
        {
            drawTypeIcon(*painter, layout.iconRect, notificationType, accent);
        }
    }

    // Close button
    if (closable)
    {
        const QRectF closeRect = layout.closeRect;
        AntStyleBase::drawCrispRoundedRect(painter, closeRect.toRect(),
            Qt::NoPen, closeHovered ? token.colorFillTertiary : Qt::transparent,
            token.borderRadiusSM, token.borderRadiusSM);
        QRectF icon(0, 0, token.fontSize, token.fontSize);
        icon.moveCenter(closeRect.center());
        AntFeedbackOverlay::drawIcon(*painter, Ant::IconType::Close, icon,
                                 closeHovered ? token.colorText : token.colorTextTertiary);
    }

    // Title
    if (!notification->title().isEmpty())
    {
        const QFont titleFont = AntStyleBase::withPixelSize(painter->font(), token.fontSizeLG, QFont::Normal);
        painter->setPen(token.colorText);
        AntTypographyStyle::layoutParagraph(notification->title(), titleFont, layout.titleRect,
                                             token.controlHeightSM, Qt::AlignLeft, painter);
    }

    // Description
    const QFont descFont = AntStyleBase::withPixelSize(painter->font(), token.fontSize, QFont::Normal);
    painter->setPen(token.colorText);
    AntTypographyStyle::layoutParagraph(notification->description(), descFont, layout.descriptionRect,
                                         qRound(token.fontSize * token.lineHeight), Qt::AlignLeft, painter);

    // Progress bar
    if (showProgress &&
        (notification->progressMode() == AntNotification::ProgressMode::Manual ||
         notification->duration() > 0))
    {
        const QRectF track = layout.progressTrackRect;
        painter->setPen(Qt::NoPen);
        painter->setBrush(token.colorFillQuaternary);
        painter->drawRect(track);
        QLinearGradient progress(track.topLeft(), track.topRight());
        progress.setColorAt(0, token.colorPrimaryHover);
        progress.setColorAt(1, token.colorPrimary);
        painter->setBrush(notification->progressMode() == AntNotification::ProgressMode::Manual
                          ? QBrush(accent) : QBrush(progress));
        painter->drawRect(QRectF(track.left(), track.top(), track.width() * notification->progressRatio(), track.height()));
    }

    painter->restore();
}
