#pragma once

#include <QLayout>
#include <QStyle>
#include <QVariant>
#include <QVector>
#include <QWidget>

// Horizontal Flex and wrapping Space share line breaking and height-for-width.
class AntFlowLayout : public QLayout
{
public:
    explicit AntFlowLayout(QWidget* parent = nullptr)
        : QLayout(parent)
    {
    }

    ~AntFlowLayout() override
    {
        QLayoutItem* item = nullptr;
        while ((item = takeAt(0)) != nullptr)
        {
            delete item;
        }
    }

    void addItem(QLayoutItem* item) override
    {
        m_items.append(item);
        invalidate();
    }

    int count() const override
    {
        return m_items.size();
    }

    QLayoutItem* itemAt(int index) const override
    {
        return m_items.value(index);
    }

    QLayoutItem* takeAt(int index) override
    {
        if (index < 0 || index >= m_items.size())
        {
            return nullptr;
        }
        QLayoutItem* item = m_items.takeAt(index);
        invalidate();
        return item;
    }

    Qt::Orientations expandingDirections() const override
    {
        return {};
    }

    bool hasHeightForWidth() const override
    {
        return true;
    }

    int heightForWidth(int width) const override
    {
        return doLayout(QRect(0, 0, width, 0), true);
    }

    QSize sizeHint() const override
    {
        const QMargins margins = contentsMargins();
        if (m_sizeHintCache.valid &&
            m_sizeHintCache.spacing == spacing() &&
            m_sizeHintCache.margins == margins &&
            m_sizeHintCache.itemCount == m_items.size())
        {
            return m_sizeHintCache.size;
        }

        int width = margins.left() + margins.right();
        int height = 0;
        bool first = true;
        for (const QLayoutItem* item : m_items)
        {
            if (item->isEmpty())
                continue;
            const QSize itemSize = item->sizeHint();
            if (!first)
                width += spacing();
            first = false;
            width += itemSize.width();
            height = qMax(height, itemSize.height());
        }

        const int previousBuildCount = m_sizeHintCache.buildCount;
        m_sizeHintCache.valid = true;
        m_sizeHintCache.spacing = spacing();
        m_sizeHintCache.margins = margins;
        m_sizeHintCache.itemCount = m_items.size();
        m_sizeHintCache.size = QSize(width, height + margins.top() + margins.bottom());
        m_sizeHintCache.buildCount = previousBuildCount + 1;
        if (QWidget* owner = parentWidget())
        {
            owner->setProperty("antFlexSizeHintBuildCount", m_sizeHintCache.buildCount);
        }
        return m_sizeHintCache.size;
    }

    QSize minimumSize() const override
    {
        QSize size(0, 0);
        for (const QLayoutItem* item : m_items)
        {
            size = size.expandedTo(item->minimumSize());
        }
        const QMargins margins = contentsMargins();
        size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
        return size;
    }

    void setGeometry(const QRect& rect) override
    {
        QLayout::setGeometry(rect);
        doLayout(rect, false);
    }

    void invalidate() override
    {
        m_layoutCache.valid = false;
        m_sizeHintCache.valid = false;
        QLayout::invalidate();
    }

private:
    int doLayout(const QRect& rect, bool testOnly) const
    {
        if (!layoutCacheMatches(rect))
        {
            rebuildLayoutCache(rect);
        }

        if (!testOnly)
        {
            const int count = qMin(m_items.size(), m_layoutCache.itemRects.size());
            for (int i = 0; i < count; ++i)
            {
                const auto direction = parentWidget() ? parentWidget()->layoutDirection() : Qt::LeftToRight;
                m_items.at(i)->setGeometry(QStyle::visualRect(direction, rect, m_layoutCache.itemRects.at(i)));
            }
        }

        return m_layoutCache.height;
    }

    bool layoutCacheMatches(const QRect& rect) const
    {
        return m_layoutCache.valid &&
               m_layoutCache.rect == rect &&
               m_layoutCache.spacing == spacing() &&
               m_layoutCache.margins == contentsMargins() &&
               m_layoutCache.itemCount == m_items.size();
    }

    void rebuildLayoutCache(const QRect& rect) const
    {
        const QMargins margins = contentsMargins();
        const QRect effectiveRect = rect.adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
        int x = effectiveRect.x();
        int y = effectiveRect.y();
        int lineHeight = 0;
        int lineStart = 0;
        int stretches = 0;
        const auto alignLine = [&] {
            int remaining = qMax(0, effectiveRect.right() + 1 - x + spacing());
            int offset = 0;
            for (int i = lineStart; i < m_layoutCache.itemRects.size(); ++i)
            {
                QRect& r = m_layoutCache.itemRects[i];
                if (m_items.at(i)->spacerItem())
                {
                    const int extra = remaining / stretches--;
                    remaining -= extra;
                    offset += extra;
                    continue;
                }
                r.translate(offset, 0);
                const auto alignment = m_items.at(i)->alignment();
                if (alignment & Qt::AlignVCenter)
                    r.translate(0, (lineHeight - r.height()) / 2);
                else if (alignment & Qt::AlignBottom)
                    r.translate(0, lineHeight - r.height());
            }
            lineStart = m_layoutCache.itemRects.size();
        };

        const int previousBuildCount = m_layoutCache.buildCount;
        m_layoutCache = LayoutCache{};
        m_layoutCache.valid = true;
        m_layoutCache.rect = rect;
        m_layoutCache.spacing = spacing();
        m_layoutCache.margins = margins;
        m_layoutCache.itemCount = m_items.size();
        m_layoutCache.itemRects.reserve(m_items.size());
        m_layoutCache.buildCount = previousBuildCount + 1;

        for (QLayoutItem* item : m_items)
        {
            if (item->isEmpty())
            {
                if (item->spacerItem())
                    ++stretches;
                m_layoutCache.itemRects.append(QRect());
                continue;
            }
            const QSize itemSize = item->sizeHint();
            const int nextX = x + itemSize.width() + spacing();
            if (nextX - spacing() > effectiveRect.right() + 1 && lineHeight > 0)
            {
                alignLine();
                x = effectiveRect.x();
                y += lineHeight + spacing();
                lineHeight = 0;
            }

            m_layoutCache.itemRects.append(QRect(QPoint(x, y), itemSize));

            x += itemSize.width() + spacing();
            lineHeight = qMax(lineHeight, itemSize.height());
        }

        alignLine();
        m_layoutCache.height = y + lineHeight - rect.y() + margins.bottom();
        if (QWidget* owner = parentWidget())
        {
            owner->setProperty("antFlexLayoutBuildCount", m_layoutCache.buildCount);
        }
    }

    struct LayoutCache
    {
        bool valid = false;
        QRect rect;
        int spacing = -1;
        QMargins margins;
        int itemCount = 0;
        QVector<QRect> itemRects;
        int height = 0;
        int buildCount = 0;
    };

    struct SizeHintCache
    {
        bool valid = false;
        int spacing = -1;
        QMargins margins;
        int itemCount = 0;
        QSize size;
        int buildCount = 0;
    };

    QList<QLayoutItem*> m_items;
    mutable LayoutCache m_layoutCache;
    mutable SizeHintCache m_sizeHintCache;
};
