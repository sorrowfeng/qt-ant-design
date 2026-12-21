#include "AntTimelineStyle.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include "widgets/AntTimeline.h"

AntTimelineStyle::AntTimelineStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTimeline>();
}

void AntTimelineStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntTimeline>(widget);
}

void AntTimelineStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTimeline>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTimelineStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTimeline*>(widget))
    {
        drawTimeline(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntTimelineStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntTimelineStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* timeline = qobject_cast<AntTimeline*>(widget);
    if (!timeline)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(timeline);
    option.rect = timeline->rect();
    QPainter painter(timeline);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, timeline);

    return true;
}

void AntTimelineStyle::onThemeUpdate(QWidget* widget)
{
    if (auto* timeline = qobject_cast<AntTimeline*>(widget))
    {
        timeline->invalidateLayoutCache();
        timeline->invalidateColorCache();
    }
    AntStyleBase::onThemeUpdate(widget);
}

namespace
{
struct TimelineMetrics
{
    int dotSize = 10;
    int dotBorderWidth = 2;
    int lineWidth = 2;
    int gap = 16;
    int itemSpacing = 24;
    int rowHeight = 24;
    int titleFontSize = 14;
    int contentFontSize = 14;
    int sideMargin = 0;
};

TimelineMetrics timelineMetrics()
{
    TimelineMetrics m;
    const auto& token = antTheme->tokens();
    m.titleFontSize = token.fontSize;
    m.contentFontSize = token.fontSize;
    m.gap = token.margin;
    m.itemSpacing = token.marginLG;
    m.rowHeight = qMax(token.controlHeightSM, qRound(token.fontSize * token.lineHeight));
    return m;
}

QColor timelineDotColor(const QString& color)
{
    const auto& token = antTheme->tokens();
    if (color.isEmpty() || color == QStringLiteral("blue"))
    {
        return token.colorPrimary;
    }
    if (color == QStringLiteral("red"))
    {
        return token.colorError;
    }
    if (color == QStringLiteral("green"))
    {
        return token.colorSuccess;
    }
    if (color == QStringLiteral("gray"))
    {
        return token.colorBorder;
    }
    const QColor c(color);
    if (c.isValid())
    {
        return c;
    }
    return token.colorPrimary;
}

int verticalDotX(const AntTimeline* timeline, int widgetWidth, const TimelineMetrics& m)
{
    if (timeline->mode() == Ant::TimelineMode::Start)
        return 0;
    if (timeline->mode() == Ant::TimelineMode::End)
        return widgetWidth - m.dotSize;
    return (widgetWidth - m.dotSize) / 2;
}

int horizontalDotY(const AntTimeline* timeline, int widgetHeight, const TimelineMetrics& m)
{
    if (timeline->mode() == Ant::TimelineMode::Start)
        return 0;
    if (timeline->mode() == Ant::TimelineMode::End)
        return widgetHeight - m.dotSize;
    return (widgetHeight - m.dotSize) / 2;
}

int textWidthFor(const AntTimeline* timeline, int widgetWidth, const TimelineMetrics& m)
{
    const int width = widgetWidth - m.dotSize;
    return qMax(1, (timeline->mode() == Ant::TimelineMode::Alternate ? width / 2 : width) - m.gap);
}

} // namespace

QVector<int> AntTimelineStyle::verticalHeights(const AntTimeline* timeline, int width)
{
    const TimelineMetrics m = timelineMetrics();
    const QFontMetrics fm(AntStyleBase::withPixelSize(timeline->font(), m.contentFontSize, QFont::Normal));
    const int textWidth = textWidthFor(timeline, width, m);
    QVector<int> heights;
    heights.reserve(timeline->count());
    for (int i = 0; i < timeline->count(); ++i)
    {
        const auto& item = timeline->m_items.at(timeline->isReverse() ? timeline->count() - i - 1 : i);
        int height = item.title.isEmpty() ? 0 : m.rowHeight;
        if (!item.content.isEmpty())
        {
            const QRect bounds = fm.boundingRect(QRect(0, 0, textWidth, 10000), Qt::TextWordWrap, item.content);
            height += qMax(m.rowHeight, bounds.height());
        }
        heights.append(qMax(height, m.rowHeight) + m.itemSpacing);
    }
    return heights;
}

void AntTimelineStyle::drawTimeline(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* timeline = qobject_cast<const AntTimeline*>(widget);
    if (!timeline || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const TimelineMetrics m = timelineMetrics();
    const int count = timeline->count();
    if (count == 0)
    {
        return;
    }

    const int widgetWidth = option->rect.width();
    const int widgetHeight = option->rect.height();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    const QFont titleFont = AntStyleBase::withPixelSize(painter->font(), m.titleFontSize, QFont::Normal);

    const QFont contentFont = AntStyleBase::withPixelSize(painter->font(), m.contentFontSize, QFont::Normal);

    const bool colorCacheHit = !timeline->m_dotColorCacheDirty
        && timeline->m_cachedDotColors.size() == count;
    if (!colorCacheHit)
    {
        timeline->m_cachedDotColors.clear();
        timeline->m_cachedDotColors.reserve(count);
        for (int i = 0; i < count; ++i)
        {
            timeline->m_cachedDotColors.push_back(timelineDotColor(timeline->itemAt(i).color));
        }
        timeline->m_dotColorCacheDirty = false;
    }
    if (timeline->orientation() == Ant::TimelineOrientation::Vertical)
    {
        const bool layoutCacheHit = !timeline->m_verticalLayoutCacheDirty
            && timeline->m_cachedVerticalWidth == widgetWidth
            && timeline->m_cachedTitleFontSize == m.titleFontSize
            && timeline->m_cachedContentFontSize == m.contentFontSize
            && timeline->m_cachedItemSpacing == m.itemSpacing
            && timeline->m_cachedDotSize == m.dotSize
            && timeline->m_cachedReverse == timeline->isReverse()
            && timeline->m_cachedVerticalItemHeights.size() == count;
        if (!layoutCacheHit)
        {
            timeline->m_cachedVerticalItemHeights = verticalHeights(timeline, widgetWidth);
            timeline->m_cachedVerticalWidth = widgetWidth;
            timeline->m_cachedTitleFontSize = m.titleFontSize;
            timeline->m_cachedContentFontSize = m.contentFontSize;
            timeline->m_cachedItemSpacing = m.itemSpacing;
            timeline->m_cachedDotSize = m.dotSize;
            timeline->m_cachedReverse = timeline->isReverse();
            timeline->m_verticalLayoutCacheDirty = false;
        }
        auto* mutableTimeline = const_cast<AntTimeline*>(timeline);
        mutableTimeline->setProperty("antTimelineLayoutCacheHit", layoutCacheHit);
        mutableTimeline->setProperty("antTimelineColorCacheHit", colorCacheHit);
        mutableTimeline->setProperty("antTimelineCachedItemCount", count);
        const QVector<int>& itemHeights = timeline->m_cachedVerticalItemHeights;

        int y = m.sideMargin;
        for (int i = 0; i < count; ++i)
        {
            const int displayIndex = timeline->isReverse() ? (count - 1 - i) : i;
            const AntTimelineItem item = timeline->itemAt(displayIndex);
            const QColor dotColor = timeline->m_cachedDotColors.at(displayIndex);
            const int currentHeight = itemHeights.at(i);

            const int dotX = verticalDotX(timeline, widgetWidth, m);
            const int dotCenterX = dotX + m.dotSize / 2;
            const int dotTopY = y + (m.rowHeight - m.dotSize) / 2;

            // Draw tail line connecting to next dot
            if (i < count - 1)
            {
                const int lineY1 = dotTopY + m.dotSize;
                const int lineY2 = dotTopY + currentHeight;

                if (item.loading)
                {
                    painter->setPen(QPen(token.colorSplit, m.lineWidth, Qt::DashLine));
                }
                else
                {
                    painter->setPen(QPen(token.colorSplit, m.lineWidth, Qt::SolidLine, Qt::RoundCap));
                }
                painter->drawLine(dotCenterX, lineY1, dotCenterX, lineY2);
            }

            // Draw dot
            if (timeline->dotVariant() == Ant::TimelineDotVariant::Filled)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(dotColor);
                painter->drawEllipse(dotX, dotTopY, m.dotSize, m.dotSize);
            }
            else
            {
                painter->setPen(QPen(dotColor, m.dotBorderWidth));
                painter->setBrush(token.colorBgContainer);
                const qreal inset = m.dotBorderWidth / 2.0;
                painter->drawEllipse(QRectF(dotX, dotTopY, m.dotSize, m.dotSize)
                                         .adjusted(inset, inset, -inset, -inset));
            }

            // Loading indicator inside dot
            if (item.loading)
            {
                painter->setPen(QPen(dotColor, 1, Qt::SolidLine, Qt::RoundCap));
                painter->setBrush(Qt::NoBrush);
                const QRectF arcRect(dotX + 1, dotTopY + 1, m.dotSize - 2, m.dotSize - 2);
                painter->drawArc(arcRect, 0, 270 * 16);
            }

            const bool before = timeline->mode() == Ant::TimelineMode::End ||
                (timeline->mode() == Ant::TimelineMode::Alternate && i % 2 == 1);
            const int textW = textWidthFor(timeline, widgetWidth, m);
            const int textX = before ? dotX - m.gap - textW : dotX + m.dotSize + m.gap;
            const int alignment = (before ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter;
            const int titleHeight = item.title.isEmpty() ? 0 : m.rowHeight;
            painter->setPen(token.colorText);
            if (!item.title.isEmpty())
            {
                painter->setFont(titleFont);
                const QString title = painter->fontMetrics().elidedText(item.title, Qt::ElideRight, textW);
                painter->drawText(QRect(textX, y, textW, titleHeight), alignment, title);
            }
            if (!item.content.isEmpty())
            {
                painter->setFont(contentFont);
                const QRect contentRect(textX, y + titleHeight, textW, currentHeight - titleHeight - m.itemSpacing);
                painter->drawText(contentRect, alignment | Qt::TextWordWrap, item.content);
            }

            y += currentHeight;
        }
    }
    else // Horizontal
    {
        auto* mutableTimeline = const_cast<AntTimeline*>(timeline);
        mutableTimeline->setProperty("antTimelineLayoutCacheHit", false);
        mutableTimeline->setProperty("antTimelineColorCacheHit", colorCacheHit);
        mutableTimeline->setProperty("antTimelineCachedItemCount", count);
        const int itemWidth = qMax(1, widgetWidth / count);

        int x = m.sideMargin;
        for (int i = 0; i < count; ++i)
        {
            const int displayIndex = timeline->isReverse() ? (count - 1 - i) : i;
            const AntTimelineItem item = timeline->itemAt(displayIndex);
            const QColor dotColor = timeline->m_cachedDotColors.at(displayIndex);

            const int dotY = horizontalDotY(timeline, widgetHeight, m);
            const int dotX = x;
            const int dotCenterY = dotY + m.dotSize / 2;

            // Draw tail line connecting to next dot
            if (i < count - 1)
            {
                const int lineX1 = dotX + m.dotSize;
                const int lineX2 = x + itemWidth;

                if (item.loading)
                {
                    painter->setPen(QPen(token.colorSplit, m.lineWidth, Qt::DashLine));
                }
                else
                {
                    painter->setPen(QPen(token.colorSplit, m.lineWidth, Qt::SolidLine, Qt::RoundCap));
                }
                painter->drawLine(lineX1, dotCenterY, lineX2, dotCenterY);
            }

            // Draw dot
            if (timeline->dotVariant() == Ant::TimelineDotVariant::Filled)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(dotColor);
                painter->drawEllipse(dotX, dotY, m.dotSize, m.dotSize);
            }
            else
            {
                painter->setPen(QPen(dotColor, m.dotBorderWidth));
                painter->setBrush(token.colorBgContainer);
                const qreal inset = m.dotBorderWidth / 2.0;
                painter->drawEllipse(QRectF(dotX, dotY, m.dotSize, m.dotSize)
                                         .adjusted(inset, inset, -inset, -inset));
            }

            // Loading indicator inside dot
            if (item.loading)
            {
                painter->setPen(QPen(dotColor, 1, Qt::SolidLine, Qt::RoundCap));
                painter->setBrush(Qt::NoBrush);
                const QRectF arcRect(dotX + 1, dotY + 1, m.dotSize - 2, m.dotSize - 2);
                painter->drawArc(arcRect, 0, 270 * 16);
            }

            // Calculate text area
            int textY;
            int textH;
            if (timeline->mode() == Ant::TimelineMode::Start)
            {
                textY = dotY + m.dotSize + m.gap;
                textH = widgetHeight - textY - m.sideMargin;
            }
            else if (timeline->mode() == Ant::TimelineMode::End)
            {
                textY = m.sideMargin;
                textH = dotY - m.gap - m.sideMargin;
            }
            else
            {
                if (i % 2 == 0)
                {
                    textY = dotY + m.dotSize + m.gap;
                    textH = widgetHeight - textY - m.sideMargin;
                }
                else
                {
                    textY = m.sideMargin;
                    textH = dotY - m.gap - m.sideMargin;
                }
            }

            // Draw title
            painter->setFont(titleFont);
            painter->setPen(token.colorText);
            const int titleHeight = item.title.isEmpty() ? 0 : m.rowHeight;
            const QRect titleRect(dotX, textY, itemWidth, titleHeight);
            painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignTop, item.title);

            // Draw content
            if (!item.content.isEmpty())
            {
                painter->setFont(contentFont);
                painter->setPen(token.colorText);
                const QRect contentRect(dotX, textY + titleHeight, itemWidth,
                                        qMax(0, textH - titleHeight));
                painter->drawText(contentRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, item.content);
            }

            x += itemWidth;
        }
    }

    painter->restore();
}
