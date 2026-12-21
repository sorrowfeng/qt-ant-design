#include "AntSegmentedStyle.h"
#include "AntFieldStyle_p.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconSvgRenderer.h"
#include "styles/AntPalette.h"
#include "widgets/AntSegmented.h"

namespace
{
void drawSegmentedThumbShadow(QPainter* painter, const QRectF& rect, qreal radius)
{
    painter->save();
    painter->setPen(Qt::NoPen);
    // Floating thumb shadow stays black in both themes (same as antd).
    painter->setBrush(AntPalette::alpha(Qt::black, 0.03f));
    painter->drawRoundedRect(rect.translated(0, 1), radius, radius);
    painter->setBrush(AntPalette::alpha(Qt::black, 0.02f));
    painter->drawRoundedRect(rect.adjusted(-1, 0, 1, 2), radius, radius);
    painter->setBrush(AntPalette::alpha(Qt::black, 0.02f));
    painter->drawRoundedRect(rect.translated(0, 2), radius, radius);
    painter->restore();
}

QColor itemOverlayColor(bool pressed)
{
    // CSS compositing happens over the track, which is black in dark mode.
    const bool dark = antTheme->isDarkMode();
    QColor color(dark ? Qt::white : Qt::black);
    color.setAlphaF(pressed ? (dark ? 0.18 : 0.15) : (dark ? 0.12 : 0.06));
    return color;
}

void drawSegmentedIcon(QPainter* painter, QString name, const QRectF& rect, const QColor& color)
{
    if (name.isEmpty()) return;
    name[0] = name.at(0).toUpper();
    if (!name.endsWith(QStringLiteral("Outlined")) && !name.endsWith(QStringLiteral("Filled"))
        && !name.endsWith(QStringLiteral("TwoTone")))
        name += QStringLiteral("Outlined");
    AntIconSvgRenderer::drawIcon(*painter, name, rect, color);
}

} // namespace

AntSegmentedStyle::AntSegmentedStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntSegmentedStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntSegmented>(widget);
}

void AntSegmentedStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntSegmented>(widget);
    AntStyleBase::unpolish(widget);
}

void AntSegmentedStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntSegmented*>(widget))
    {
        drawSegmented(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntSegmentedStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntSegmentedStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* seg = qobject_cast<AntSegmented*>(widget);
    if (!seg)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(seg);
    option.rect = seg->rect();
    QPainter painter(seg);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, seg);

    return true;
}

void AntSegmentedStyle::drawSegmented(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* seg = qobject_cast<const AntSegmented*>(widget);
    if (!seg || !painter || !option) return;

    const auto& token = antTheme->tokens();
    const auto& options = seg->optionList();
    if (options.isEmpty()) return;
    const auto& cache = seg->layoutCache();
    const auto& itemLayouts = cache.segments;
    if (itemLayouts.size() != options.size()) return;

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const int r = cache.trackRadius;
    const int itemR = cache.itemRadius;
    const bool enabled = option->state & QStyle::State_Enabled;
    const int selIdx = seg->selectedIndex();
    const int pressedIdx = seg->pressedIndex();

    // Track background
    AntStyleBase::drawCrispRoundedRect(painter, option->rect,
        Qt::NoPen, token.colorBgLayout, r, r);

    for (int i = 0; i < options.size(); ++i)
    {
        if (!enabled || options[i].disabled || i == selIdx)
        {
            continue;
        }

        const bool isPressed = i == pressedIdx;
        const bool isHovered = i == seg->hoveredIndex();
        if (!isPressed && !isHovered)
        {
            continue;
        }

        AntStyleBase::drawCrispRoundedRect(painter, itemLayouts.at(i).rect.toRect(),
            Qt::NoPen, itemOverlayColor(isPressed), itemR, itemR);
    }

    // Thumb
    const QRectF thumb = seg->thumbRect();
    if (!thumb.isEmpty())
    {
        drawSegmentedThumbShadow(painter, thumb, itemR);
        const bool outline = enabled && seg->hasFocus() && seg->m_keyboardFocus;
        AntStyleBase::drawCrispRoundedRect(painter, thumb.toRect(),
            outline ? QPen(token.colorPrimary, token.controlOutlineWidth) : QPen(Qt::NoPen),
            token.colorBgElevated, itemR, itemR);
    }

    // Labels
    QFont selectedFont = cache.font;
    if (seg->isSelectedStrong())
        selectedFont.setWeight(QFont::DemiBold);

    for (int i = 0; i < options.size(); ++i)
    {
        const auto& item = itemLayouts.at(i);
        const bool isSel = (i == selIdx);
        const bool isHovered = (i == seg->hoveredIndex());
        const bool isDisabled = options[i].disabled;

        // Text color
        QColor textCol;
        if (!enabled || isDisabled)
        {
            textCol = AntFieldStyle::mutedText();
        }
        else if (isSel)
        {
            textCol = token.colorText;
        }
        else if (isHovered)
        {
            textCol = token.colorText;
        }
        else
        {
            textCol = token.colorTextSecondary;
        }

        painter->setFont(isSel ? selectedFont : cache.font);
        painter->setPen(textCol);
        if (item.hasIcon)
        {
            drawSegmentedIcon(painter, options[i].icon, item.iconRect, textCol);
            painter->drawText(item.textRect, Qt::AlignVCenter | Qt::AlignLeft, options[i].label);
        }
        else
        {
            painter->drawText(item.textRect, Qt::AlignCenter, options[i].label);
        }
    }

    painter->restore();
}
