#include "AntToolButtonStyle.h"

#include <algorithm>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOptionComplex>
#include <QStyleOptionToolButton>

#include "styles/AntIconPainter.h"
#include "widgets/AntToolButton.h"

namespace
{
struct ToolButtonColors
{
    QColor background;
    QColor border;
    QColor text;
    Qt::PenStyle borderStyle = Qt::SolidLine;
};

QColor semanticColorFor(const AntToolButton* btn)
{
    return btn && btn->isDanger() ? antTheme->tokens().colorError : antTheme->tokens().colorPrimary;
}

QColor loadingColor(const QColor& color)
{
    QColor result = color;
    result.setAlphaF(result.alphaF() * 0.65);
    return result;
}

ToolButtonColors computeColors(const AntToolButton* btn, bool hovered, bool pressed, bool enabled)
{
    const auto& token = antTheme->tokens();
    const QColor accent = semanticColorFor(btn);
    const QColor accentHover = btn && btn->isDanger() ? token.colorErrorHover : token.colorPrimaryHover;
    const QColor accentActive = btn && btn->isDanger() ? token.colorErrorActive : token.colorPrimaryActive;

    ToolButtonColors c;
    const bool plainType = btn && (btn->buttonType() == Ant::ButtonType::Text || btn->buttonType() == Ant::ButtonType::Link);
    c.background = plainType ? QColor(Qt::transparent) : token.colorBgContainer;
    c.border = plainType ? QColor(Qt::transparent) : token.colorBorder;
    c.text = token.colorText;

    if (btn && btn->buttonType() == Ant::ButtonType::Primary)
    {
        c.background = accent;
        c.border = QColor(Qt::transparent);
        c.text = token.colorTextLightSolid;
        if (hovered)
        {
            c.background = accentHover;
        }
        if (pressed)
        {
            c.background = accentActive;
        }
    }
    else if (btn && (btn->buttonType() == Ant::ButtonType::Default || btn->buttonType() == Ant::ButtonType::Dashed))
    {
        c.borderStyle = btn->buttonType() == Ant::ButtonType::Dashed ? Qt::DashLine : Qt::SolidLine;
        if (btn->isDanger())
        {
            c.text = c.border = token.colorError;
        }
        if (hovered)
        {
            c.text = c.border = btn->isDanger() ? token.colorErrorHover : token.colorPrimaryHover;
        }
        if (pressed)
        {
            c.text = c.border = btn->isDanger() ? token.colorErrorActive : token.colorPrimaryActive;
        }
    }
    else if (btn && btn->buttonType() == Ant::ButtonType::Text)
    {
        c.text = btn->isDanger() ? token.colorError : token.colorText;
        if (hovered)
        {
            c.background = token.colorFillTertiary;
        }
        if (pressed)
        {
            c.background = token.colorFill;
        }
    }
    else if (btn && btn->buttonType() == Ant::ButtonType::Link)
    {
        c.text = btn->isDanger() ? token.colorError : token.colorLink;
        if (hovered)
        {
            c.text = btn->isDanger() ? token.colorErrorHover : token.colorLinkHover;
        }
        if (pressed)
        {
            c.text = btn->isDanger() ? token.colorErrorActive : token.colorLinkActive;
        }
    }

    if (btn && btn->isLoading())
    {
        c.background = loadingColor(c.background);
        c.border = loadingColor(c.border);
        c.text = loadingColor(c.text);
    }

    if (!enabled)
    {
        c.background = plainType ? QColor(Qt::transparent) : token.colorBgContainerDisabled;
        c.border = plainType ? QColor(Qt::transparent) : token.colorBorderDisabled;
        c.text = token.colorTextDisabled;
    }
    return c;
}

void drawArrow(QPainter* painter, const QRectF& rect, const QColor& color, qreal rotation)
{
    painter->save();
    painter->translate(rect.center());
    painter->rotate(rotation);
    painter->translate(-rect.center());
    AntIconPainter::drawIcon(*painter, Ant::IconType::Down, rect, color);
    painter->restore();
}
} // namespace

AntToolButtonStyle::AntToolButtonStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntToolButtonStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                                            QPainter* painter, const QWidget* widget) const
{
    if (control == QStyle::CC_ToolButton && qobject_cast<const AntToolButton*>(widget))
    {
        drawToolButton(option, painter, widget);
        return;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

int AntToolButtonStyle::pixelMetric(PixelMetric metric, const QStyleOption* option,
                                    const QWidget* widget) const
{
    const auto* btn = qobject_cast<const AntToolButton*>(widget);
    if (btn)
    {
        const auto m = btn->metrics();
        switch (metric)
        {
        case QStyle::PM_ButtonMargin:
            return m.paddingX;
        case QStyle::PM_DefaultFrameWidth:
            return antTheme->tokens().lineWidth;
        default:
            break;
        }
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

QSize AntToolButtonStyle::sizeFromContents(ContentsType type, const QStyleOption* option,
                                           const QSize& size, const QWidget* widget) const
{
    const auto* btn = qobject_cast<const AntToolButton*>(widget);
    if (type == QStyle::CT_ToolButton && btn)
    {
        const auto m = btn->metrics();
        const auto& token = antTheme->tokens();
        const bool hasIcon = btn->isLoading() || !btn->icon().isNull();
        const bool hasArrow = btn->menu() || btn->popupMode() == QToolButton::MenuButtonPopup;
        if (hasIcon && btn->text().isEmpty() && !hasArrow)
            return QSize(m.height, m.height);

        const QFont f = AntStyleBase::withPixelSize(btn->font(), m.fontSize);
        int width = QFontMetrics(f).horizontalAdvance(btn->text()) + (m.paddingX + token.lineWidth) * 2;
        if (hasIcon)
            width += m.iconSize + (btn->text().isEmpty() ? 0 : token.marginXS);
        if (hasArrow)
            width += m.arrowSize + token.marginXS;
        return QSize(std::max(width, m.height), m.height);
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

void AntToolButtonStyle::drawToolButton(const QStyleOptionComplex* option, QPainter* painter,
                                        const QWidget* widget) const
{
    const auto* btn = qobject_cast<const AntToolButton*>(widget);
    const auto* bopt = qstyleoption_cast<const QStyleOptionToolButton*>(option);
    if (!btn || !bopt || !painter)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto m = btn->metrics();
    const int radius = m.radius;
    const bool enabled = bopt->state.testFlag(QStyle::State_Enabled);
    const bool hovered = enabled && bopt->state.testFlag(QStyle::State_MouseOver);
    const bool pressed = enabled && (bopt->state.testFlag(QStyle::State_Sunken) || btn->isDown());
    const ToolButtonColors colors = computeColors(btn, hovered, pressed, enabled);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    AntStyleBase::drawCrispRoundedRect(painter, bopt->rect,
        colors.border.alpha() == 0 ? Qt::NoPen : QPen(colors.border, token.lineWidth, colors.borderStyle),
        colors.background, radius, radius);

    const auto layout = btn->contentLayout(m, bopt->rect);
    painter->setFont(btn->font());
    painter->setPen(colors.text);
    if (btn->isLoading())
    {
        AntStyleBase::drawSpinner(painter, layout.icon, colors.text, btn->spinnerAngle());
    }
    else if (!btn->icon().isNull())
    {
        btn->icon().paint(painter,
                          layout.icon.toRect(),
                          Qt::AlignCenter,
                          enabled ? QIcon::Normal : QIcon::Disabled,
                          btn->isChecked() ? QIcon::On : QIcon::Off);
    }

    if (!btn->text().isEmpty())
    {
        painter->drawText(layout.text, Qt::AlignCenter, btn->text());
    }

    if (!layout.arrow.isEmpty())
    {
        drawArrow(painter, layout.arrow, colors.text, btn->arrowRotation());
    }

    painter->restore();
}
