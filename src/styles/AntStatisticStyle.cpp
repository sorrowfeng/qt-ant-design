#include "AntStatisticStyle.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include "widgets/AntStatistic.h"

AntStatisticStyle::AntStatisticStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntStatistic>();
}

void AntStatisticStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntStatistic>(widget);
}

void AntStatisticStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntStatistic>(widget);
    AntStyleBase::unpolish(widget);
}

void AntStatisticStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntStatistic*>(widget))
    {
        drawStatistic(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntStatisticStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntStatisticStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* stat = qobject_cast<AntStatistic*>(widget);
    if (!stat)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(stat);
    option.rect = stat->rect();
    QPainter painter(stat);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, stat);

    return true;
}

void AntStatisticStyle::drawStatistic(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* stat = qobject_cast<const AntStatistic*>(widget);
    if (!stat || !painter || !option)
    {
        return;
    }

    const auto m = stat->metrics();
    const auto& token = antTheme->tokens();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const QString title = stat->title();
    const QString prefix = stat->prefix();
    const QString suffix = stat->suffix();
    const QFont widgetFont = stat->font();

    if (!title.isEmpty())
    {
        const QFont titleFont = AntStyleBase::withPixelSize(widgetFont, m.titleFontSize);
        painter->setFont(titleFont);
        painter->setPen(token.colorTextTertiary);
        painter->drawText(stat->titleRect(), Qt::AlignLeft | Qt::AlignVCenter, title);
    }

    const QRect vr = stat->valueRect();

    const QFont valueFont = AntStyleBase::withPixelSize(widgetFont, m.valueFontSize, QFont::Normal);
    QFontMetrics valueFm(valueFont);

    const QString formatted = stat->formattedValue();
    int x = vr.left();
    const int centerY = vr.top() + vr.height() / 2;

    if (!prefix.isEmpty())
    {
        const QFont prefixFont = AntStyleBase::withPixelSize(widgetFont, m.prefixFontSize, QFont::Normal);
        painter->setFont(prefixFont);
        painter->setPen(token.colorText);
        QFontMetrics prefixFm(prefixFont);
        const int prefixBaseline = centerY + prefixFm.ascent() / 2 - prefixFm.descent() / 2;
        painter->drawText(x, prefixBaseline, prefix);
        x += prefixFm.horizontalAdvance(prefix) + m.spacing;
    }

    painter->setFont(valueFont);
    painter->setPen(token.colorText);
    const int valueBaseline = centerY + valueFm.ascent() / 2 - valueFm.descent() / 2;
    painter->drawText(x, valueBaseline, formatted);
    x += valueFm.horizontalAdvance(formatted);

    if (!suffix.isEmpty())
    {
        x += m.spacing;
        const QFont suffixFont = AntStyleBase::withPixelSize(widgetFont, m.suffixFontSize, QFont::Normal);
        painter->setFont(suffixFont);
        painter->setPen(token.colorText);
        QFontMetrics suffixFm(suffixFont);
        const int suffixBaseline = centerY + suffixFm.ascent() / 2 - suffixFm.descent() / 2;
        painter->drawText(x, suffixBaseline, suffix);
    }

    painter->restore();
}
