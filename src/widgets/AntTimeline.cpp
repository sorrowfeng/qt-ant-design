#include "AntTimeline.h"

#include <QEvent>
#include <QMouseEvent>
#include <QSizePolicy>

#include "../styles/AntTimelineStyle.h"
#include "core/AntTheme.h"

AntTimeline::AntTimeline(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntTimelineStyle>(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

Ant::TimelineMode AntTimeline::mode() const { return m_mode; }

void AntTimeline::setMode(Ant::TimelineMode mode)
{
    if (m_mode == mode)
    {
        return;
    }
    m_mode = mode;
    invalidateLayoutCache();
    updateGeometry();
    update();
    Q_EMIT modeChanged(m_mode);
}

Ant::TimelineOrientation AntTimeline::orientation() const { return m_orientation; }

void AntTimeline::setOrientation(Ant::TimelineOrientation orientation)
{
    if (m_orientation == orientation)
    {
        return;
    }
    m_orientation = orientation;
    invalidateLayoutCache();
    updateGeometry();
    update();
    Q_EMIT orientationChanged(m_orientation);
}

Ant::TimelineDotVariant AntTimeline::dotVariant() const { return m_dotVariant; }

void AntTimeline::setDotVariant(Ant::TimelineDotVariant variant)
{
    if (m_dotVariant == variant)
    {
        return;
    }
    m_dotVariant = variant;
    update();
    Q_EMIT dotVariantChanged(m_dotVariant);
}

bool AntTimeline::isReverse() const { return m_reverse; }

void AntTimeline::setReverse(bool reverse)
{
    if (m_reverse == reverse)
    {
        return;
    }
    m_reverse = reverse;
    invalidateLayoutCache();
    update();
    Q_EMIT reverseChanged(m_reverse);
}

int AntTimeline::count() const { return m_items.size(); }

AntTimelineItem AntTimeline::itemAt(int index) const
{
    if (index < 0 || index >= m_items.size())
    {
        return {};
    }
    return m_items.at(index);
}

void AntTimeline::addItem(const AntTimelineItem& item)
{
    m_items.push_back(item);
    invalidateLayoutCache();
    invalidateColorCache();
    updateGeometry();
    update();
}

void AntTimeline::addItem(const QString& title, const QString& content,
                          const QString& color, bool loading)
{
    addItem({title, content, color, loading});
}

void AntTimeline::insertItem(int index, const AntTimelineItem& item)
{
    if (index < 0 || index > m_items.size())
    {
        return;
    }
    m_items.insert(index, item);
    invalidateLayoutCache();
    invalidateColorCache();
    updateGeometry();
    update();
}

void AntTimeline::removeItem(int index)
{
    if (index < 0 || index >= m_items.size())
    {
        return;
    }
    m_items.remove(index);
    invalidateLayoutCache();
    invalidateColorCache();
    updateGeometry();
    update();
}

void AntTimeline::clearItems()
{
    m_items.clear();
    invalidateLayoutCache();
    invalidateColorCache();
    updateGeometry();
    update();
}

bool AntTimeline::hasHeightForWidth() const
{
    return m_orientation == Ant::TimelineOrientation::Vertical;
}

int AntTimeline::heightForWidth(int width) const
{
    if (!hasHeightForWidth())
        return -1;
    const auto heights = AntTimelineStyle::verticalHeights(this, width);
    int total = 0;
    for (const int height : heights)
        total += height;
    return total;
}

QSize AntTimeline::sizeHint() const
{
    if (hasHeightForWidth())
        return QSize(320, heightForWidth(320));
    const int itemWidth = 120;
    return QSize(qMax(240, m_items.size() * itemWidth), 160);
}

QSize AntTimeline::minimumSizeHint() const
{
    return QSize(200, hasHeightForWidth() ? antTheme->tokens().controlHeightSM : 80);
}

void AntTimeline::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::FontChange
        || event->type() == QEvent::ApplicationFontChange
        || event->type() == QEvent::StyleChange)
    {
        invalidateLayoutCache();
        updateGeometry();
    }
    QWidget::changeEvent(event);
}

void AntTimeline::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntTimeline::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && !m_items.isEmpty())
    {
        int index = -1;
        if (m_orientation == Ant::TimelineOrientation::Vertical)
        {
            const auto heights = !m_verticalLayoutCacheDirty && m_cachedVerticalWidth == width()
                ? m_cachedVerticalItemHeights : AntTimelineStyle::verticalHeights(this, width());
            int y = event->pos().y();
            for (int row = 0; row < heights.size(); ++row)
            {
                if (y >= 0 && y < heights.at(row) - antTheme->tokens().marginLG)
                {
                    index = m_reverse ? (m_items.size() - 1 - row) : row;
                    break;
                }
                y -= heights.at(row);
            }
        }
        else
        {
            const int itemWidth = qMax(1, width() / count());
            const int col = event->pos().x() / itemWidth;
            if (col >= 0 && col < m_items.size())
            {
                index = m_reverse ? (m_items.size() - 1 - col) : col;
            }
        }

        if (index >= 0 && index < m_items.size())
        {
            Q_EMIT itemClicked(index);
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void AntTimeline::invalidateLayoutCache()
{
    m_verticalLayoutCacheDirty = true;
    m_cachedVerticalWidth = -1;
    m_cachedVerticalItemHeights.clear();
}

void AntTimeline::invalidateColorCache()
{
    m_dotColorCacheDirty = true;
    m_cachedDotColors.clear();
}
