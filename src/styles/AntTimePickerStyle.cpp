#include "AntTimePickerStyle.h"
#include "AntPickerStyle_p.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntTimePicker.h"

AntTimePickerStyle::AntTimePickerStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTimePicker>();
}

void AntTimePickerStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntTimePicker>(widget);
}

void AntTimePickerStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTimePicker>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTimePickerStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTimePicker*>(widget))
    {
        drawTimePicker(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntTimePickerStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntTimePickerStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* picker = qobject_cast<AntTimePicker*>(widget);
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

void AntTimePickerStyle::drawTimePicker(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* picker = qobject_cast<const AntTimePicker*>(widget);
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

    if (picker->isRangeMode())
    {
        const QRectF textArea = control.adjusted(m.paddingX, 0, -(m.iconWidth + m.paddingX), 0);
        const qreal arrowWidth = 24;
        const qreal fieldWidth = (textArea.width() - arrowWidth) / 2.0;
        const QRectF startRect(textArea.left(), textArea.top(), fieldWidth, textArea.height());
        const QRectF arrowRect(startRect.right(), textArea.top(), arrowWidth, textArea.height());
        const QRectF endRect(arrowRect.right(), textArea.top(), fieldWidth, textArea.height());
        const QString startText = picker->startTime().isValid()
            ? picker->startTime().toString(picker->displayFormat())
            : QStringLiteral("Start time");
        const QString endText = picker->endTime().isValid()
            ? picker->endTime().toString(picker->displayFormat())
            : QStringLiteral("End time");
        QColor startColor = picker->startTime().isValid() ? token.colorText : AntFieldStyle::mutedText();
        QColor endColor = picker->endTime().isValid() ? token.colorText : AntFieldStyle::mutedText();
        if (!picker->isEnabled())
        {
            startColor = AntFieldStyle::mutedText();
            endColor = AntFieldStyle::mutedText();
        }

        painter->setPen(startColor);
        painter->drawText(startRect, Qt::AlignVCenter | Qt::AlignLeft, startText);

        AntIconPainter::drawIcon(*painter,
                                 Ant::IconType::Right,
                                 arrowRect.adjusted(4, 4, -4, -4),
                                 token.colorTextTertiary);

        painter->setPen(endColor);
        painter->drawText(endRect, Qt::AlignVCenter | Qt::AlignLeft, endText);
    }
    else
    {
        const QString text = picker->hasSelectedTime() ? picker->timeString() : picker->placeholderText();
        QColor textColor = picker->hasSelectedTime() ? token.colorText : AntFieldStyle::mutedText();
        if (!picker->isEnabled())
        {
            textColor = AntFieldStyle::mutedText();
        }
        painter->setPen(textColor);
        painter->drawText(control.adjusted(m.paddingX, 0, -(m.iconWidth + m.paddingX), 0),
                         Qt::AlignVCenter | Qt::AlignLeft, text);
    }

    const QRectF icon = picker->iconRect(m);
    if (picker->canClear())
        AntPickerStyle::icon(*painter, Ant::IconType::CloseCircle, icon, AntFieldStyle::mutedText());
    else
    {
        const auto status = picker->isEnabled() ? picker->status() : Ant::Status::Normal;
        const QColor color = status == Ant::Status::Error ? token.colorError
            : status == Ant::Status::Warning ? token.colorWarning : AntFieldStyle::mutedText();
        AntPickerStyle::icon(*painter, Ant::IconType::ClockCircle, icon, color);
    }
    painter->restore();
}
