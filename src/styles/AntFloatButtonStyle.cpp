#include "AntFloatButtonStyle.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconPainter.h"
#include "styles/AntPopupShadow_p.h"
#include "widgets/AntIcon.h"
#include "widgets/AntFloatButton.h"

namespace
{

int floatButtonRadius(const AntFloatButton* fb, const QRectF& rect)
{
    const auto& token = antTheme->tokens();
    if (fb->floatButtonShape() == Ant::FloatButtonShape::Circle)
    {
        return qRound(qMin(rect.width(), rect.height()) / 2.0);
    }
    return token.borderRadius;
}

QColor floatButtonBgColor(const AntFloatButton* fb, bool hovered, bool pressed)
{
    const auto& token = antTheme->tokens();
    if (fb->floatButtonType() == Ant::FloatButtonType::Primary)
    {
        if (pressed) return token.colorPrimaryActive;
        if (hovered) return token.colorPrimaryHover;
        return token.colorPrimary;
    }
    return token.colorBgContainer;
}

QColor floatButtonIconColor(const AntFloatButton* fb)
{
    const auto& token = antTheme->tokens();
    if (fb->floatButtonType() == Ant::FloatButtonType::Primary)
        return token.colorTextLightSolid;
    return token.colorText;
}

// A float button shares the popup elevation, but its shadow follows the
// circle. Never apply a destination-alpha fade to the parent's backing store.
void drawFloatShadow(QPainter& painter, const AntFloatButton* fb, const QRectF& button)
{
    const QColor ink = antTheme->tokens().colorShadow;
    const bool circle = fb->floatButtonShape() == Ant::FloatButtonShape::Circle;
    const qreal dpr = fb->devicePixelRatioF();
    const auto key = QStringLiteral("antFloatShadow:%1:%2:%3:%4:%5")
        .arg(fb->width()).arg(fb->height()).arg(dpr).arg(circle).arg(ink.rgba());
    QPixmap shadow;
    if (!QPixmapCache::find(key, &shadow))
    {
        shadow = QPixmap(fb->size() * dpr);
        shadow.setDevicePixelRatio(dpr);
        shadow.fill(Qt::transparent);
        QPainter mask(&shadow);
        if (circle)
        {
            const qreal radius = button.width() / 2.0;
            for (const auto& layer : AntPopupShadow::Layers)
            {
                const qreal extent = radius + layer.spread + layer.blur * 2;
                QRadialGradient gradient(button.center() + QPointF(0, layer.offset), extent);
                for (int i = 0; i <= 32; ++i)
                {
                    const qreal t = i / 32.0;
                    const qreal distance = extent * t - radius - layer.spread;
                    QColor color = ink;
                    color.setAlphaF(ink.alphaF() * layer.opacity * 0.5 *
                                    std::erfc(distance * std::sqrt(2.0) / layer.blur));
                    gradient.setColorAt(t, color);
                }
                mask.fillRect(fb->rect(), gradient);
            }
        }
        else
            AntPopupShadow::drawForPanel(mask, button, fb->rect());
        mask.end();
        QPixmapCache::insert(key, shadow);
    }
    painter.drawPixmap(0, 0, shadow);
}

void drawFloatButtonIcon(QPainter* painter, const QRectF& buttonRect, const QString& icon, const QColor& color)
{
    const QRectF iconRect(buttonRect.center().x() - 9, buttonRect.center().y() - 9, 18, 18);
    if (AntIconPainter::drawIconForKey(*painter, icon, iconRect, color))
    {
        return;
    }

    const auto pixmap = AntIcon::renderPixmap(icon, qRound(18 * painter->device()->devicePixelRatioF()), color);
    if (!pixmap.isNull())
    {
        painter->drawPixmap(iconRect, pixmap, pixmap.rect());
        return;
    }

    const QFont f = AntStyleBase::withPixelSize(painter->font(), 18);
    painter->setFont(f);
    painter->drawText(buttonRect, Qt::AlignCenter, icon.left(2));
}

void drawBadgeIndicator(QPainter* painter, const AntFloatButton* fb, const QRectF& buttonRect)
{
    const auto& token = antTheme->tokens();
    if (fb->badgeDot())
    {
        const qreal dotSize = 8;
        const QPointF topRight = buttonRect.topRight() + QPointF(-dotSize / 2, dotSize / 2);
        painter->setPen(QPen(token.colorBgContainer, 2));
        painter->setBrush(token.colorError);
        painter->drawEllipse(QRectF(topRight.x() - dotSize / 2, topRight.y() - dotSize / 2, dotSize, dotSize));
    }
    else if (fb->badgeCount() > 0)
    {
        const QString text = fb->badgeCount() > 99 ? QStringLiteral("99+") : QString::number(fb->badgeCount());
        const QFont f = AntStyleBase::withPixelSize(painter->font(), 10, QFont::Bold);
        QFontMetrics fm(f);
        const int textW = fm.horizontalAdvance(text);
        const int badgeW = qMax(16, textW + 8);
        const int badgeH = 16;
        const QPointF topRight = buttonRect.topRight();
        const QRectF badgeRect(topRight.x() - badgeW + 4, topRight.y() - 4, badgeW, badgeH);

        AntStyleBase::drawCrispRoundedRect(painter, badgeRect.toRect(),
            QPen(token.colorBgContainer, 2), token.colorError, badgeH / 2, badgeH / 2);

        painter->setFont(f);
        painter->setPen(token.colorTextLightSolid);
        painter->drawText(badgeRect, Qt::AlignCenter, text);
    }
}

} // namespace

AntFloatButtonStyle::AntFloatButtonStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntFloatButtonStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntFloatButton>(widget);
}

void AntFloatButtonStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntFloatButton>(widget);
    AntStyleBase::unpolish(widget);
}

void AntFloatButtonStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntFloatButton*>(widget))
    {
        drawFloatButton(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntFloatButtonStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntFloatButtonStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* fb = qobject_cast<AntFloatButton*>(widget);
    if (!fb)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(fb);
    option.rect = fb->rect();
    QPainter painter(fb);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, fb);

    return true;
}

void AntFloatButtonStyle::drawFloatButton(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* fb = qobject_cast<const AntFloatButton*>(widget);
    if (!fb || !painter || !option) return;

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    drawMainButton(option, painter, fb);

    painter->restore();
}

void AntFloatButtonStyle::drawMainButton(const QStyleOption* option, QPainter* painter, const AntFloatButton* fb) const
{
    const auto& token = antTheme->tokens();
    const QRectF button = fb->buttonRect();
    const qreal pressProgress = fb->pressProgress();
    const qreal pressInset = 1.6 * pressProgress;
    const QRectF r = button.adjusted(pressInset, pressInset, -pressInset, -pressInset);
    const int radius = floatButtonRadius(fb, r);
    const bool hovered = fb->isHoveredState();
    const bool pressed = fb->isPressedState() || pressProgress > 0.35;

    // Shadow
    drawFloatShadow(*painter, fb, button);
    const bool primary = fb->floatButtonType() == Ant::FloatButtonType::Primary;
    const QColor accent = pressed ? token.colorPrimaryActive : token.colorPrimaryHover;
    const QColor border = primary ? Qt::transparent : (hovered || pressed ? accent : token.colorBorder);

    // Background
    QColor bg = floatButtonBgColor(fb, hovered, pressed);
    if (fb->floatButtonShape() == Ant::FloatButtonShape::Circle)
    {
        painter->setPen(QPen(border, token.lineWidth));
        painter->setBrush(bg);
        painter->drawEllipse(primary ? r : r.adjusted(0.5, 0.5, -0.5, -0.5));
    }
    else
    {
        AntStyleBase::drawCrispRoundedRect(painter, r.toRect(),
            QPen(border, token.lineWidth), bg, radius, radius);
    }

    // Badge
    if (fb->badgeDot() || fb->badgeCount() > 0)
    {
        drawBadgeIndicator(painter, fb, r);
    }

    // Icon
    QColor iconColor = !primary && (hovered || pressed) ? accent : floatButtonIconColor(fb);
    painter->setPen(iconColor);

    QString icon = fb->icon();
    if (icon.isEmpty() && fb->isBackTop())
    {
        icon = QStringLiteral("up");
    }
    if (icon.isEmpty() && fb->content().isEmpty())
        icon = QStringLiteral("FileTextOutlined");
    if (fb->isOpen() && !fb->closeIcon().isEmpty())
    {
        icon = fb->closeIcon();
    }

    if (!icon.isEmpty())
    {
        drawFloatButtonIcon(painter, r, icon, iconColor);
    }

    // Content text (square shape)
    if (!fb->content().isEmpty())
    {
        const QFont f = AntStyleBase::withPixelSize(painter->font(), token.fontSizeSM);
        painter->setFont(f);
        const int iconW = icon.isEmpty() ? 0 : 22;
        QRectF textRect = r.adjusted(iconW, 0, -token.paddingXS, 0);
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, fb->content());
    }
}

void AntFloatButtonStyle::drawChildButton(const QStyleOption* option, QPainter* painter, const AntFloatButton* fb, int index) const
{
    Q_UNUSED(option)
    Q_UNUSED(painter)
    Q_UNUSED(fb)
    Q_UNUSED(index)
    // Child buttons are separate AntFloatButton widgets that render themselves
}
