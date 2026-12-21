#include "AntTypographyStyle.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QTextLayout>
#include <QtMath>

#include "styles/AntPalette.h"
#include "styles/AntIconSvgRenderer.h"
#include "widgets/AntTypography.h"

namespace
{

QColor textColorForType(const AntTypography* typo, const QStyleOption* option)
{
    const auto& token = antTheme->tokens();
    if (typo->isDisabled())
    {
        return token.colorTextDisabled;
    }
    switch (typo->type())
    {
    case Ant::TypographyType::Secondary:
        // Description text blends with its actual card or table surface.
        return antTheme->isDarkMode() ? AntPalette::alpha(token.colorTextLightSolid, 0.45)
                                      : token.colorTextTertiary;
    case Ant::TypographyType::Success:
        return token.colorSuccess;
    case Ant::TypographyType::Warning:
        return token.colorWarning;
    case Ant::TypographyType::Danger:
        if (!typo->href().isEmpty())
        {
            if (typo->isPressed() || (option->state & QStyle::State_Sunken))
            {
                return token.colorErrorActive;
            }
            if (option->state & QStyle::State_MouseOver)
            {
                return token.colorErrorHover;
            }
        }
        return token.colorError;
    case Ant::TypographyType::LightSolid:
        return token.colorTextLightSolid;
    case Ant::TypographyType::Link:
        if (typo->isPressed() || (option->state & QStyle::State_Sunken))
        {
            return token.colorLinkActive;
        }
        if (option->state & QStyle::State_MouseOver)
        {
            return token.colorLinkHover;
        }
        return token.colorLink;
    case Ant::TypographyType::Default:
    default:
        return token.colorText;
    }
}

QRect typographyAlignedRect(const QRect& bounds, const QSize& requestedSize, Qt::Alignment alignment);

Qt::Alignment normalizedAlignment(Qt::Alignment alignment)
{
    const Qt::Alignment horizontal = alignment & Qt::AlignHorizontal_Mask;
    const Qt::Alignment vertical = alignment & Qt::AlignVertical_Mask;
    return (horizontal == 0 ? Qt::AlignLeft : horizontal) |
           (vertical == 0 ? Qt::AlignVCenter : vertical);
}

QRect typographyAlignedRect(const QRect& bounds, const QSize& requestedSize, Qt::Alignment alignment)
{
    const QSize size(qMin(bounds.width(), requestedSize.width()),
                     qMin(bounds.height(), requestedSize.height()));
    int x = bounds.left();
    if (alignment & Qt::AlignRight)
    {
        x = bounds.right() - size.width() + 1;
    }
    else if (alignment & Qt::AlignHCenter)
    {
        x = bounds.left() + (bounds.width() - size.width()) / 2;
    }

    int y = bounds.top();
    if (alignment & Qt::AlignBottom)
    {
        y = bounds.bottom() - size.height() + 1;
    }
    else if (alignment & Qt::AlignVCenter)
    {
        y = bounds.top() + (bounds.height() - size.height()) / 2;
    }

    return QRect(QPoint(x, y), size);
}

} // namespace

AntTypographyStyle::AntTypographyStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTypography>();
}

void AntTypographyStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    if (auto* typo = qobject_cast<AntTypography*>(widget))
    {
        installPaintFilter<AntTypography>(widget);
        widget->setMouseTracking(true);
        widget->setCursor(typo->isDisabled()
                              ? Qt::ForbiddenCursor
                              : typo->type() == Ant::TypographyType::Link
                              ? Qt::PointingHandCursor
                              : Qt::ArrowCursor);
    }
}

void AntTypographyStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTypography>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTypographyStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTypography*>(widget))
    {
        drawTypography(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntTypographyStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntTypographyStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* typo = qobject_cast<AntTypography*>(widget);
    if (!typo)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(typo);
    option.rect = typo->rect();
    QPainter painter(typo);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, typo);

    return true;
}

QSize AntTypographyStyle::layoutParagraph(const QString& text, const QFont& font, const QRectF& rect,
                                           int lineHeight, Qt::Alignment alignment, QPainter* painter)
{
    // QTextLayout handles one paragraph at a time. Preserve explicit line
    // breaks within it using the Unicode line separator.
    QString content = text;
    content.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    content.replace(QLatin1Char('\n'), QChar::LineSeparator);
    QTextLayout layout(content, font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setAlignment(alignment & Qt::AlignHorizontal_Mask);
    layout.setTextOption(option);
    layout.beginLayout();
    int height = 0;
    qreal width = 0;
    for (;;)
    {
        auto line = layout.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(qMax<qreal>(1, rect.width()));
        line.setPosition(QPointF(0, height + (lineHeight - line.height()) / 2));
        height += lineHeight;
        width = qMax(width, line.naturalTextWidth());
    }
    layout.endLayout();
    if (painter)
    {
        QPointF origin = rect.topLeft();
        if (alignment & Qt::AlignVCenter)
            origin.ry() += (rect.height() - height) / 2;
        else if (alignment & Qt::AlignBottom)
            origin.ry() += rect.height() - height;
        painter->save();
        painter->setClipRect(rect, Qt::IntersectClip);
        layout.draw(painter, origin);
        painter->restore();
    }
    return QSize(qCeil(width), height);
}

void AntTypographyStyle::drawTypography(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* typo = qobject_cast<const AntTypography*>(widget);
    if (!typo || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const QString text = typo->text();

    if (typo->isEditing() || (text.isEmpty() && !typo->isEditable() && !typo->isCopyable()))
    {
        return;
    }

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    QFont font = typo->createFont();
    QFontMetrics fm(font);
    const QColor color = textColorForType(typo, option);
    Qt::Alignment align = normalizedAlignment(typo->alignment());
    if (!typo->hasHeightForWidth())
        align = (align & Qt::AlignHorizontal_Mask) | Qt::AlignVCenter;

    const bool hasCopyBtn = typo->isCopyable();
    QRect textRect = typo->textDrawRect();

    // Code mode: draw rounded rect background with monospace font
    if (typo->isCode())
    {
        const int codePadX = qMax(1, qRound(font.pixelSize() * 0.4));
        const int codePadTop = qMax(1, qRound(font.pixelSize() * 0.2));
        const int codePadBottom = qMax(1, qRound(font.pixelSize() * 0.1));
        const QSize codeSize(fm.horizontalAdvance(text) + codePadX * 2 + token.lineWidth * 2,
                             fm.height() + codePadTop + codePadBottom + token.lineWidth * 2);
        const int margin = qRound(font.pixelSize() * 0.2);
        QRect codeRect = typographyAlignedRect(textRect.adjusted(margin, 0, -margin, 0), codeSize, align);

        painter->setPen(QPen(AntPalette::alpha(QColor(100, 100, 100), 0.2), token.lineWidth));
        painter->setBrush(AntPalette::alpha(QColor(150, 150, 150), 0.1));
        painter->drawRoundedRect(QRectF(codeRect).adjusted(0.5, 0.5, -0.5, -0.5),
            token.borderRadiusXS + 1, token.borderRadiusXS + 1);

        painter->setFont(font);
        painter->setPen(color);
        QRect innerRect = codeRect.adjusted(codePadX + token.lineWidth,
                                            codePadTop + token.lineWidth,
                                            -(codePadX + token.lineWidth),
                                            -(codePadBottom + token.lineWidth));
        painter->drawText(innerRect, align, text);
    }
    // Mark mode: draw yellow highlight background
    else if (typo->isMark())
    {
        QRect markRect = fm.boundingRect(textRect, align | Qt::TextWordWrap, text);

        painter->setPen(Qt::NoPen);
        painter->setBrush(token.colorMarkBg);
        painter->drawRect(markRect);

        painter->setFont(font);
        painter->setPen(Qt::black);
        painter->drawText(textRect, align | Qt::TextWordWrap, text);
    }
    // Paragraph or ellipsis modes: word wrap
    else if (typo->isParagraph() || typo->isEllipsis())
    {
        int flags = align;

        if (typo->isEllipsis())
        {
            const int maxH = fm.height() * typo->ellipsisRows();
            QRect elideRect = typographyAlignedRect(textRect, QSize(textRect.width(), maxH), align);

            QString elidedText = fm.elidedText(text, Qt::ElideRight, textRect.width() * typo->ellipsisRows());

            painter->setFont(font);
            painter->setPen(color);

            if (typo->isDelete())
            {
                QRect br;
                painter->drawText(elideRect, flags | Qt::TextWordWrap, elidedText, &br);
                const int lineY = br.center().y();
                painter->setPen(QPen(color, 1));
                painter->drawLine(br.left(), lineY, br.right(), lineY);
            }
            else
            {
                painter->drawText(elideRect, flags | Qt::TextWordWrap, elidedText);
            }
        }
        else
        {
            font.setStrikeOut(typo->isDelete());
            painter->setPen(color);
            layoutParagraph(text, font, textRect, qMax(fm.height(), font.pixelSize() + token.paddingXS),
                            align, painter);
        }
    }
    // Single-line modes (default, title, text)
    else
    {
        painter->setFont(font);
        painter->setPen(color);

        // Delete: draw strikethrough line
        if (typo->isDelete())
        {
            QRect textBounds;
            painter->drawText(textRect, align | Qt::TextSingleLine, text, &textBounds);
            const int lineY = textBounds.center().y();
            painter->setPen(QPen(color, 1));
            painter->drawLine(textBounds.left(), lineY, textBounds.right(), lineY);
        }
        else
        {
            painter->drawText(textRect, align | Qt::TextSingleLine, text);
        }
    }

    if (typo->isEditable())
    {
        const QColor editColor = typo->isDisabled() ? token.colorTextDisabled
            : typo->m_editPressed ? token.colorLinkActive : typo->m_editHovered ? token.colorLinkHover : token.colorLink;
        AntIconSvgRenderer::drawIcon(*painter, QStringLiteral("EditOutlined"), typo->editButtonRect(), editColor);
    }
    // Draw copy icon
    if (hasCopyBtn)
    {
        QColor copyColor = token.colorLink;
        if (typo->isDisabled())
        {
            copyColor = token.colorTextDisabled;
        }
        else if (typo->isCopied())
        {
            copyColor = token.colorSuccess;
        }
        else if (typo->isCopyPressed())
        {
            copyColor = token.colorLinkActive;
        }
        else if (typo->isCopyHovered())
        {
            copyColor = token.colorLinkHover;
        }

        AntIconSvgRenderer::drawIcon(*painter, typo->isCopied() ? QStringLiteral("CheckOutlined")
                                                               : QStringLiteral("CopyOutlined"),
                                     typo->copyButtonRect(), copyColor);
    }
    painter->restore();
}
