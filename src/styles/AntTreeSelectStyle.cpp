#include "AntTreeSelectStyle.h"
#include "AntPickerStyle_p.h"

#include <QtMath>
#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntTreeSelect.h"

AntTreeSelectStyle::AntTreeSelectStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTreeSelect>();
}

void AntTreeSelectStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntTreeSelect>(widget);
}

void AntTreeSelectStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTreeSelect>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTreeSelectStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTreeSelect*>(widget))
    {
        drawTreeSelect(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntTreeSelectStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntTreeSelectStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* treeSelect = qobject_cast<AntTreeSelect*>(widget);
    if (!treeSelect)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(treeSelect);
    option.rect = treeSelect->rect();
    QPainter painter(treeSelect);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, treeSelect);

    return true;
}



void AntTreeSelectStyle::drawTreeSelect(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* select = qobject_cast<const AntTreeSelect*>(widget);
    if (!select || !painter || !option)
    {
        return;
    }

    const auto& m = select->triggerLayout();
    const auto& token = antTheme->tokens();
    const QRectF control = QRectF(m.triggerRect);
    const bool disabled = !select->isEnabled();
    const bool focused = select->hasFocus() || select->isOpen();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    AntPickerStyle::draw(painter, control, select->m_frameTransition, select->size(),
        select->status(), select->variant(), !disabled, select->m_hovered, focused,
        AntPickerStyle::Family::Select);

    const bool hasValue = !select->value().isEmpty();
    const QString displayText = hasValue ? select->displayText() : select->placeholder();
    QColor textColor = hasValue ? token.colorText : AntFieldStyle::mutedText();
    if (disabled)
    {
        textColor = AntFieldStyle::mutedText();
    }

    const QFont font = AntStyleBase::withPixelSize(painter->font(), m.fontSize);
    painter->setFont(font);
    painter->setPen(textColor);

    const QRectF textRect = control.adjusted(m.paddingX, 0, -(m.arrowWidth + m.paddingX), 0);

    if (select->isMultiple() && hasValue && !select->searching())
    {
        QStringList titles = select->displayText().split(QStringLiteral(", "));
        int x = textRect.left();
        int tagH = 22;
        int tagPadX = 8;
        int tagGap = 4;
        int y = textRect.center().y() - tagH / 2;

        const QFont tagFont = AntStyleBase::withPixelSize(QFont(), 12);
        QFontMetrics fm(tagFont);

        for (int i = 0; i < titles.size(); ++i)
        {
            const QString& title = titles[i];
            int textW = fm.horizontalAdvance(title);
            int tagW = textW + tagPadX * 2 + 16;

            if (x + tagW > textRect.right())
                break;

            QRectF tagRect(x, y, tagW, tagH);
            AntStyleBase::drawCrispRoundedRect(painter, tagRect.toRect(),
                Qt::NoPen, token.colorFillQuaternary, token.borderRadiusXS, token.borderRadiusXS);

            painter->setFont(tagFont);
            painter->setPen(token.colorText);
            painter->drawText(tagRect.adjusted(tagPadX, 0, -16, 0), Qt::AlignVCenter | Qt::AlignLeft, title);

            QPen xPen(token.colorTextTertiary, 1.5, Qt::SolidLine, Qt::RoundCap);
            painter->setPen(xPen);
            QPointF c(tagRect.right() - 10, tagRect.center().y());
            painter->drawLine(c + QPointF(-3, -3), c + QPointF(3, 3));
            painter->drawLine(c + QPointF(3, -3), c + QPointF(-3, 3));

            x += tagW + tagGap;
        }
    }
    else if (!select->searching())
    {
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, painter->fontMetrics().elidedText(displayText, Qt::ElideRight, qFloor(textRect.width())));
    }

    const QRectF arrow = m.arrowRect;
    if (hasValue && select->allowClear() && select->m_hovered && !disabled)
        AntPickerStyle::icon(*painter, Ant::IconType::CloseCircle, arrow, AntFieldStyle::mutedText());
    else
    {
        AntPickerStyle::icon(*painter, select->isShowSearch() && select->isOpen()
            ? Ant::IconType::Search : Ant::IconType::Down, arrow, AntFieldStyle::mutedText());
    }
    painter->restore();
}
