#include "AntTagStyle.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconSvgRenderer.h"
#include "widgets/AntTag.h"

AntTagStyle::AntTagStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTag>();
}

void AntTagStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntTag>(widget);
}

void AntTagStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTag>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTagStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTag*>(widget))
    {
        drawTag(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntTagStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntTagStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* tag = qobject_cast<AntTag*>(widget);
    if (!tag)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(tag);
    option.rect = tag->rect();
    QPainter painter(tag);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, tag);

    return true;
}

void AntTagStyle::onThemeUpdate(QWidget* widget)
{
    if (auto* tag = qobject_cast<AntTag*>(widget))
    {
        tag->invalidateSizeHintCache();
        tag->invalidateColorCache();
        tag->updateInteraction();
    }
    AntStyleBase::onThemeUpdate(widget);
}

void AntTagStyle::drawTag(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* tag = qobject_cast<const AntTag*>(widget);
    if (!tag || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const QColor border = tag->borderColor();
    AntStyleBase::drawCrispRoundedRect(painter, option->rect,
        border.alpha() ? QPen(border, token.lineWidth) : QPen(Qt::NoPen),
        tag->backgroundColor(), token.borderRadiusSM, token.borderRadiusSM);

    const QFont f = AntStyleBase::withPixelSize(tag->font(), token.fontSizeSM,
                                              tag->isStrong() ? QFont::DemiBold : QFont::Normal);
    painter->setFont(f);
    painter->setPen(tag->textColor());
    const auto visual = [tag, option](const QRect& rect) {
        return QStyle::visualRect(tag->layoutDirection(), option->rect, rect);
    };
    int x = token.paddingXS;
    if (!tag->iconName().isEmpty() || !tag->iconText().isEmpty())
    {
        const QRect icon = visual(QRect(x, 0, token.fontSizeSM, option->rect.height()));
        if (tag->iconName().isEmpty())
            painter->drawText(icon, Qt::AlignCenter, tag->iconText().left(2));
        else
            AntIconSvgRenderer::drawIcon(*painter, tag->iconName(),
                QRect(icon.x(), (icon.height() - icon.width()) / 2, icon.width(), icon.width()), tag->textColor());
        x += token.fontSizeSM + token.paddingXXS + token.lineWidth;
    }
    const int closeWidth = tag->isClosable() ? tag->closeRect().width() + token.paddingXXS - token.lineWidth : 0;
    painter->drawText(visual(QRect(x, 0, option->rect.width() - x - closeWidth - token.paddingXS, option->rect.height())),
                      (tag->isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, tag->text());

    if (tag->isClosable())
    {
        if (tag->m_keyboardFocus && !tag->isCheckable() && tag->isEnabled())
        {
            // The close action has its own inline outline above the tag fill.
            const int inset = token.lineWidth;
            const QRect outline = tag->closeRect().adjusted(-inset, -inset, inset, inset);
            const QColor focus = antTheme->tokens(Ant::ThemeMode::Default).colorPrimaryActive;
            AntStyleBase::drawCrispRoundedRect(painter, outline, QPen(focus, inset), Qt::NoBrush,
                                                token.borderRadiusXS, token.borderRadiusXS);
        }
        const QColor closeColor = !tag->isEnabled() ? token.colorTextDisabled
            : tag->isCloseHoveredState() ? token.colorText : token.colorTextTertiary;
        AntIconSvgRenderer::drawIcon(*painter, QStringLiteral("CloseOutlined"), tag->closeRect(), closeColor);
    }
    painter->restore();
}
