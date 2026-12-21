#include "AntButtonStyle.h"

#include <QPainter>
#include <QtMath>
#include <QStyleOption>

#include "widgets/AntButton.h"
#include "widgets/AntIcon.h"
#include "AntIconSvgRenderer.h"
#include "widgets/AntSpace.h"
#include "styles/AntPalette.h"

namespace
{
struct ButtonColors
{
    QColor background;
    QColor border;
    QColor text;
    Qt::PenStyle borderStyle = Qt::SolidLine;
};

QColor stateColor(QColor normal, QColor hovered, QColor active, const QPointF& state)
{
    const qreal interactive = state.x() + state.y();
    if (interactive <= 0)
        return normal;
    const QColor target = AntPalette::mix(hovered, active, state.y() / interactive);
    // 从透明背景过渡时仅改变 alpha，避免 RGB 插值产生黑边。
    if (normal.alpha() == 0)
        normal = AntPalette::alpha(target, 0);
    return AntPalette::mix(normal, target, interactive);
}

}

AntButtonStyle::AntButtonStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntButtonStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::CE_PushButton && qobject_cast<const AntButton*>(widget))
    {
        const auto* button = static_cast<const AntButton*>(widget);
        if (!button->isLoading() || !painter || !option || option->rect.isEmpty())
        {
            drawButton(option, painter, widget);
            return;
        }
        // CSS opacity 应用于整个合成结果，分别给背景、文字和图标降透明度会让主色透到白字上。
        const qreal dpr = painter->device()->devicePixelRatioF();
        QImage layer(QSize(qCeil(option->rect.width() * dpr), qCeil(option->rect.height() * dpr)),
                     QImage::Format_ARGB32_Premultiplied);
        if (layer.isNull())
        {
            drawButton(option, painter, widget);
            return;
        }
        layer.setDevicePixelRatio(dpr);
        layer.fill(Qt::transparent);
        QPainter content(&layer);
        content.translate(-option->rect.topLeft());
        drawButton(option, &content, widget);
        content.end();
        painter->save();
        painter->setOpacity(painter->opacity() * 0.65);
        painter->drawImage(option->rect.topLeft(), layer);
        painter->restore();
        return;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

int AntButtonStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    const auto* button = qobject_cast<const AntButton*>(widget);
    if (button)
    {
        const auto m = button->metrics();
        switch (metric)
        {
        case QStyle::PM_ButtonMargin:
            return m.paddingX;
        case QStyle::PM_ButtonDefaultIndicator:
            return 0;
        case QStyle::PM_DefaultFrameWidth:
            return antTheme->tokens().lineWidth;
        default:
            break;
        }
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

QSize AntButtonStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    const auto* button = qobject_cast<const AntButton*>(widget);
    if (type == QStyle::CT_PushButton && button)
    {
        const auto m = button->metrics();
        const QFont f = AntStyleBase::withPixelSize(button->font(), m.fontSize);
        const auto& token = antTheme->tokens();
        int width = QFontMetrics(f).horizontalAdvance(button->displayText()) + (m.paddingX + token.lineWidth) * 2;
        if (button->isLoading() || button->hasButtonIcon())
        {
            width = button->text().isEmpty() ? m.height : width + m.iconSize + token.marginXS;
        }
        if (button->buttonShape() == Ant::ButtonShape::Circle)
        {
            width = m.height;
        }
        return QSize(std::max(width, m.height), m.height);
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

void AntButtonStyle::drawButton(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* button = qobject_cast<const AntButton*>(widget);
    if (!button || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto m = button->metrics();
    const QRectF outer(option->rect);
    const int radius = button->cornerRadius(m);
    const bool enabled = option->state.testFlag(QStyle::State_Enabled);
    const bool focused = button->isFocusVisibleState();
    const bool plainType = button->buttonType() == Ant::ButtonType::Text || button->buttonType() == Ant::ButtonType::Link;
    const bool danger = button->isDanger();
    const QColor accent = danger ? token.colorError : token.colorPrimary;
    const QColor accentHover = danger ? token.colorErrorHover : token.colorPrimaryHover;
    const QColor accentActive = danger ? token.colorErrorActive : token.colorPrimaryActive;
    const QPointF state = button->m_transition.state() == QAbstractAnimation::Running
        ? button->m_transition.currentValue().toPointF()
        : (button->isDown() || option->state.testFlag(QStyle::State_Sunken)) ? QPointF(0, 1)
        : QPointF(button->m_hovered ? 1 : 0, 0);

    ButtonColors colors{Qt::transparent, Qt::transparent, token.colorText};
    if (button->buttonType() == Ant::ButtonType::Dashed)
        colors.borderStyle = Qt::DashLine;
    if (!enabled)
    {
        colors.text = token.colorTextDisabled;
        if (!plainType)
        {
            colors.background = token.colorBgContainerDisabled;
            colors.border = token.colorBorderDisabled;
        }
    }
    else if (button->buttonType() == Ant::ButtonType::Text)
    {
        if (danger)
        {
            colors.text = stateColor(accent, accentHover, accentActive, state);
            colors.background = stateColor(Qt::transparent, token.colorErrorBg,
                                           AntPalette::borderColor(token.colorError, antTheme->themeMode()), state);
        }
        else
            colors.background = stateColor(Qt::transparent, token.colorFillTertiary, token.colorFill, state);
    }
    else if (button->buttonType() == Ant::ButtonType::Link)
    {
        colors.text = danger ? stateColor(accent, accentHover, accentActive, state)
                             : stateColor(token.colorLink, token.colorLinkHover, token.colorLinkActive, state);
    }
    else if (button->buttonType() == Ant::ButtonType::Primary && !button->isGhost())
    {
        colors.background = stateColor(accent, accentHover, accentActive, state);
        colors.text = token.colorTextLightSolid;
    }
    else
    {
        const bool colored = danger || button->buttonType() == Ant::ButtonType::Primary;
        const QColor border = colored ? accent : button->isGhost() ? token.colorBgContainer : token.colorBorder;
        const QColor text = colored || button->isGhost() ? border : token.colorText;
        colors.border = stateColor(border, accentHover, accentActive, state);
        colors.text = stateColor(text, accentHover, accentActive, state);
        if (!button->isGhost())
            colors.background = token.colorBgContainer;
    }

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    // In Space.Compact adjacent buttons share a single seam. Extend the rounded
    // surface behind the neighbour and clip it at the button boundary.
    QRect surface = outer.toRect();
    QColor seam = colors.border;
    const auto* space = qobject_cast<const AntSpace*>(button->parentWidget());
    if (space && space->isCompact())
    {
        const QRect bounds = button->geometry();
        for (int i = 0; i < space->itemCount(); ++i)
        {
            const auto* other = space->itemAt(i);
            if (!other || other == button || other->isHidden()) continue;
            const QRect next = other->geometry();
            const bool sameRow = next.bottom() >= bounds.top() && next.top() <= bounds.bottom();
            const bool sameColumn = next.right() >= bounds.left() && next.left() <= bounds.right();
            const bool left = sameRow && next.right() + 1 == bounds.left();
            const bool above = sameColumn && next.bottom() + 1 == bounds.top();
            if (left) surface.setLeft(option->rect.left() - radius);
            if (above) surface.setTop(option->rect.top() - radius);
            if (sameRow && next.left() == bounds.right() + 1) surface.setRight(option->rect.right() + radius);
            if (sameColumn && next.top() == bounds.bottom() + 1) surface.setBottom(option->rect.bottom() + radius);
            // A selected outline must retain its trailing edge when the
            // adjacent, unselected button owns the shared border pixel.
            const auto* adjacent = qobject_cast<const AntButton*>(other);
            if ((left || above) && adjacent && adjacent->isGhost() && adjacent->isEnabled()
                && adjacent->buttonType() == Ant::ButtonType::Primary && seam == token.colorBorder)
                seam = adjacent->isDanger() ? token.colorError : token.colorPrimary;
        }
    }
    const QPen border = colors.border.alpha() == 0 ? QPen(Qt::NoPen)
        : QPen(colors.border, token.lineWidth, colors.borderStyle);
    painter->save();
    painter->setClipRect(option->rect, Qt::IntersectClip);
    AntStyleBase::drawCrispRoundedRect(painter, surface, border, colors.background, radius, radius);
    if (surface.left() < option->rect.left())
        painter->fillRect(QRect(option->rect.topLeft(), QSize(token.lineWidth, option->rect.height())), seam);
    if (surface.top() < option->rect.top())
        painter->fillRect(QRect(option->rect.topLeft(), QSize(option->rect.width(), token.lineWidth)), seam);
    painter->restore();

    if (focused && enabled && button->isWindow())
    {
        const int pad = AntStyleBase::focusPaddingFor();
        AntStyleBase::drawButtonFocusOutline(painter, outer.adjusted(pad, pad, -pad, -pad), radius);
    }

    QRectF textRect = outer;
    painter->setFont(button->font());
    painter->setPen(colors.text);
    if (button->isLoading())
    {
        const QRectF spinnerRect = button->iconRect(m, outer, &textRect);
        AntStyleBase::drawSpinner(painter, spinnerRect, colors.text, button->spinnerAngle());
    }
    else if (!button->buttonIconName().isEmpty())
    {
        const QRectF target = button->iconRect(m, outer, &textRect);
        const QColor color = !enabled ? token.colorTextDisabled
            : button->buttonIconColor().isValid() ? button->buttonIconColor() : colors.text;
        AntIconSvgRenderer::drawIcon(*painter, button->buttonIconName(), target, color);
    }
    else if (button->buttonIconType() != Ant::IconType::None)
    {
        const QRectF iconRect = button->iconRect(m, outer, &textRect);
        const AntIcon::IconPaths paths = AntIcon::builtinPaths(button->buttonIconType(), Ant::IconTheme::Outlined);
        const QPainterPath primaryPath = AntIcon::transformPath(paths.primary, iconRect);
        const QPainterPath secondaryPath = paths.secondary.isEmpty() ? QPainterPath() : AntIcon::transformPath(paths.secondary, iconRect);

        QColor iconColor = button->buttonIconColor().isValid() ? button->buttonIconColor() : colors.text;
        if (!enabled)
            iconColor = token.colorTextDisabled;

        painter->save();
        if (paths.useStroke)
        {
            QPen pen(iconColor, qMax<qreal>(1.6, iconRect.width() * 0.1), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter->setPen(pen);
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(primaryPath);
            if (!secondaryPath.isEmpty())
                painter->drawPath(secondaryPath);
        }
        else
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(iconColor);
            if (!secondaryPath.isEmpty())
                painter->drawPath(secondaryPath);
            painter->drawPath(primaryPath);
        }
        painter->restore();
    }
    if (!button->text().isEmpty())
    {
        painter->drawText(textRect, Qt::AlignCenter, button->displayText());
    }
    painter->restore();
}
