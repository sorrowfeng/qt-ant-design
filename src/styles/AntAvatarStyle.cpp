#include "AntAvatarStyle.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>

#include <algorithm>

#include "widgets/AntAvatar.h"

namespace
{

int avatarIconFontSize(const AntAvatar* avatar)
{
    const auto& token = antTheme->tokens();
    if (avatar->avatarSize() == Ant::Size::Large || avatar->customSize() >= token.controlHeightLG)
    {
        return token.fontSizeXL;
    }
    if (avatar->avatarSize() == Ant::Size::Small && avatar->customSize() == 0)
    {
        return token.fontSize;
    }
    return (token.fontSizeLG + token.fontSizeXL) / 2;
}

QPainterPath avatarClipPath(const AntAvatar* avatar, const QRectF& rect)
{
    QPainterPath path;
    if (avatar->shape() == Ant::AvatarShape::Circle)
    {
        path.addEllipse(rect);
    }
    else
    {
        path.addRoundedRect(rect, antTheme->tokens().borderRadius, antTheme->tokens().borderRadius);
    }
    return path;
}

void drawAvatarUserIcon(QPainter* painter, const QRectF& rect, const QColor& color)
{
    const qreal size = qMin(rect.width(), rect.height()) * 0.72;
    const QPointF center = rect.center();
    painter->save();
    painter->setPen(QPen(color, qMax<qreal>(1.7, size / 16.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(QRectF(center.x() - size * 0.16, center.y() - size * 0.30, size * 0.32, size * 0.32));

    QPainterPath shoulders;
    shoulders.moveTo(center.x() - size * 0.28, center.y() + size * 0.24);
    shoulders.cubicTo(center.x() - size * 0.24, center.y() + size * 0.02,
                      center.x() + size * 0.24, center.y() + size * 0.02,
                      center.x() + size * 0.28, center.y() + size * 0.24);
    painter->drawPath(shoulders);
    painter->restore();
}

void drawAvatarBellIcon(QPainter* painter, const QRectF& rect, const QColor& color)
{
    const qreal size = qMin(rect.width(), rect.height()) * 0.72;
    const QPointF center = rect.center();
    painter->save();
    painter->setPen(QPen(color, qMax<qreal>(1.5, size / 18.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    QPainterPath bell;
    bell.moveTo(center.x() - size * 0.26, center.y() + size * 0.12);
    bell.lineTo(center.x() + size * 0.26, center.y() + size * 0.12);
    bell.cubicTo(center.x() + size * 0.18, center.y() - size * 0.02,
                 center.x() + size * 0.20, center.y() - size * 0.28,
                 center.x(), center.y() - size * 0.28);
    bell.cubicTo(center.x() - size * 0.20, center.y() - size * 0.28,
                 center.x() - size * 0.18, center.y() - size * 0.02,
                 center.x() - size * 0.26, center.y() + size * 0.12);
    painter->drawPath(bell);
    painter->drawLine(QPointF(center.x() - size * 0.10, center.y() + size * 0.22),
                      QPointF(center.x() + size * 0.10, center.y() + size * 0.22));
    painter->restore();
}

} // namespace

AntAvatarStyle::AntAvatarStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntAvatarStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntAvatar>(widget);
}

void AntAvatarStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntAvatar>(widget);
    AntStyleBase::unpolish(widget);
}

void AntAvatarStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntAvatar*>(widget))
    {
        drawAvatar(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntAvatarStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntAvatarStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* avatar = qobject_cast<AntAvatar*>(widget);
    if (!avatar)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(avatar);
    option.rect = avatar->rect();
    QPainter painter(avatar);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, avatar);

    return true;
}

void AntAvatarStyle::drawAvatar(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* avatar = qobject_cast<const AntAvatar*>(widget);
    if (!avatar || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const QRectF avatarRect = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    const QPainterPath path = avatarClipPath(avatar, avatarRect);
    if (qobject_cast<const AntAvatarGroup*>(avatar->parentWidget()))
    {
        painter->setPen(QPen(token.colorBgContainer, token.lineWidth * 2));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(path);
    }

    const QPixmap pixmap = avatar->cachedImagePixmap(widget->devicePixelRatioF(), avatarRect.size());
    if (!pixmap.isNull())
    {
        painter->drawPixmap(avatarRect.topLeft(), pixmap);
        painter->restore();
        return;
    }

    const bool enabled = option->state & QStyle::State_Enabled;
    QBrush avatarBg = avatar->backgroundBrush();
    if (avatarBg.style() == Qt::NoBrush)
    {
        QColor fill = antTheme->isDarkMode() ? token.colorTextLightSolid : QColor(Qt::black);
        fill.setAlphaF(0.25);
        avatarBg = fill;
    }
    painter->setPen(Qt::NoPen);
    painter->setBrush(enabled ? avatarBg : QBrush(token.colorBgContainerDisabled));
    painter->drawPath(path);

    const QString iconText = avatar->iconText();
    const QString text = avatar->text();
    const QString content = !iconText.isEmpty() ? iconText : text;
    if (content.isEmpty())
    {
        painter->restore();
        return;
    }

    QFont f = painter->font();
    f.setPixelSize(!iconText.isEmpty() ? avatarIconFontSize(avatar) : token.fontSize);
    f.setWeight(QFont::Normal);
    if (iconText.isEmpty() && avatar->customSize() > 0)
        f.setPixelSize(qMax(token.fontSize, qRound(avatar->customSize() * 0.4)));
    if (iconText.isEmpty())
    {
        const int gap = avatar->gap();
        const int available = std::max(1, option->rect.width() - gap * 2);
        const int textWidth = QFontMetrics(f).horizontalAdvance(content);
        if (textWidth > available)
        {
            const qreal scale = static_cast<qreal>(available) / textWidth;
            f.setPixelSize(std::max(8, static_cast<int>(f.pixelSize() * scale)));
        }
    }

    painter->setFont(f);
    const QColor foreground = avatar->textColor().isValid() ? avatar->textColor() : token.colorTextLightSolid;
    painter->setPen(enabled ? foreground : token.colorTextDisabled);
    if (!iconText.isEmpty() && iconText.compare(QStringLiteral("user"), Qt::CaseInsensitive) == 0)
    {
        drawAvatarUserIcon(painter, avatarRect, enabled ? token.colorTextLightSolid : token.colorTextDisabled);
        painter->restore();
        return;
    }
    if (!iconText.isEmpty() && iconText.compare(QStringLiteral("bell"), Qt::CaseInsensitive) == 0)
    {
        drawAvatarBellIcon(painter, avatarRect, enabled ? token.colorTextLightSolid : token.colorTextDisabled);
        painter->restore();
        return;
    }
    painter->drawText(avatarRect, Qt::AlignCenter, content.left(4));

    painter->restore();
}
