#include "AntDatePickerStyle.h"
#include "AntPickerStyle_p.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntDatePicker.h"

AntDatePickerStyle::AntDatePickerStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntDatePicker>();
}

void AntDatePickerStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntDatePicker>(widget);
}

void AntDatePickerStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntDatePicker>(widget);
    AntStyleBase::unpolish(widget);
}

void AntDatePickerStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntDatePicker*>(widget))
    {
        drawDatePicker(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntDatePickerStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntDatePickerStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* picker = qobject_cast<AntDatePicker*>(widget);
    if (!picker)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(picker);
    option.rect = picker->rect();
    QPainter painter(picker);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, picker);

    return true;
}

void AntDatePickerStyle::drawDatePicker(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* picker = qobject_cast<const AntDatePicker*>(widget);
    if (!picker || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto m = picker->metrics();
    const QRectF control = picker->controlRect();
    const bool focused = picker->hasFocus() || picker->isOpen();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    AntPickerStyle::draw(painter, control, picker->m_frameTransition, picker->size(),
        picker->status(), picker->variant(), picker->isEnabled(), picker->isHoveredState(), focused,
        AntPickerStyle::Family::Input);

    // Text
    const QFont f = AntStyleBase::withPixelSize(painter->font(), m.fontSize);
    painter->setFont(f);

    const QRectF textArea = control.adjusted(m.paddingX, 0, -(m.iconWidth + m.paddingX), 0);
    if (picker->isRangeMode())
    {
        const QColor placeholderColor = AntFieldStyle::mutedText();
        const QColor valueColor = picker->isEnabled() ? token.colorText : AntFieldStyle::mutedText();
        const qreal arrowWidth = 24;
        const qreal fieldWidth = (textArea.width() - arrowWidth) / 2.0;
        const QRectF startRect(textArea.left(), textArea.top(), fieldWidth, textArea.height());
        const QRectF arrowRect(startRect.right(), textArea.top(), arrowWidth, textArea.height());
        const QRectF endRect(arrowRect.right(), textArea.top(), fieldWidth, textArea.height());
        const QString startText = picker->startDate().isValid()
            ? picker->startDate().toString(picker->displayFormat())
            : QStringLiteral("Start date");
        const QString endText = picker->endDate().isValid()
            ? picker->endDate().toString(picker->displayFormat())
            : QStringLiteral("End date");

        painter->setPen(picker->startDate().isValid() ? valueColor : placeholderColor);
        painter->drawText(startRect, Qt::AlignVCenter | Qt::AlignLeft, startText);
        painter->setPen(picker->endDate().isValid() ? valueColor : placeholderColor);
        painter->drawText(endRect, Qt::AlignVCenter | Qt::AlignLeft, endText);
        AntIconPainter::drawIcon(*painter,
                                 Ant::IconType::Right,
                                 arrowRect.adjusted(4, 4, -4, -4),
                                 AntFieldStyle::mutedText());
    }
    else
    {
        const QString text = picker->hasSelectedDate() ? picker->dateString() : picker->placeholderText();
        QColor textColor = picker->hasSelectedDate() ? token.colorText : AntFieldStyle::mutedText();
        if (!picker->isEnabled())
        {
            textColor = AntFieldStyle::mutedText();
        }
        painter->setPen(textColor);
        painter->drawText(textArea, Qt::AlignVCenter | Qt::AlignLeft, text);
    }

    const QRectF icon = picker->iconRect(m);
    if (picker->canClear())
        AntPickerStyle::icon(*painter, Ant::IconType::CloseCircle, icon, AntFieldStyle::mutedText());
    else
    {
        const auto status = picker->isEnabled() ? picker->status() : Ant::Status::Normal;
        const QColor color = status == Ant::Status::Error ? token.colorError
            : status == Ant::Status::Warning ? token.colorWarning : AntFieldStyle::mutedText();
        AntPickerStyle::icon(*painter, Ant::IconType::Calendar, icon, color);
    }
    painter->restore();
}
