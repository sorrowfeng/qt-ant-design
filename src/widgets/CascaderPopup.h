#pragma once

#include <QApplication>
#include <QFrame>
#include <QKeyEvent>
#include <QWheelEvent>
#include "styles/AntPopupShadow_p.h"
#include "styles/AntPickerStyle_p.h"
#include <QHideEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScreen>

#include <algorithm>

#include "AntCascader.h"
#include "core/AntTheme.h"
#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"

namespace
{
constexpr int kColumnWidth = 112;
constexpr int kMaxVisibleItems = 8;
constexpr int kPopupHPadding = 4;
constexpr int kPopupVPadding = 4;
constexpr int kPopupShadowMargin = 32;
constexpr int kMinPopupPanelHeight = 180;
constexpr int kOptionHPadding = 12;
constexpr int kArrowSize = 16;

struct ColumnState
{
    const QVector<AntCascaderOption>* options = nullptr;
    int highlightedIndex = -1;
    int selectedIndex = -1;
    int offset = 0;
};

struct CascaderPopupMetrics
{
    QRect panelRect;
    QRect contentRect;
    int optionHeight = 32;
    int fontSize = 14;
};
} // namespace

class CascaderPopup : public QFrame
{
public:
    explicit CascaderPopup(AntCascader* owner)
        : QFrame(owner, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint),
          m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setObjectName(QStringLiteral("CascaderPopup"));
        setMouseTracking(true);
    }

    void rebuildColumns()
    {
        if (m_columnCacheValid &&
            m_builtOptionsRevision == m_owner->m_optionsRevision &&
            m_builtValue == m_owner->m_value)
        {
            ++m_owner->m_popupColumnCacheHitCount;
            m_owner->syncCascaderPerfCounters();
            return;
        }

        m_columns.clear();
        m_hoveredColumn = -1;
        m_hoveredRow = -1;

        const QVector<AntCascaderOption>* current = &m_owner->m_options;
        const QStringList& valPath = m_owner->m_value;

        for (int depth = 0; depth <= valPath.size(); ++depth)
        {
            if (!current || current->isEmpty())
            {
                break;
            }

            ColumnState col;
            col.options = current;
            col.highlightedIndex = -1;
            col.selectedIndex = -1;

            if (depth < valPath.size())
            {
                for (int i = 0; i < current->size(); ++i)
                {
                    if (current->at(i).value.toString() == valPath.at(depth))
                    {
                        col.selectedIndex = i;
                        break;
                    }
                }
            }

            col.offset = qMax(0, col.selectedIndex - kMaxVisibleItems + 1);
            m_columns.push_back(col);

            if (depth < valPath.size() && col.selectedIndex >= 0)
            {
                current = &current->at(col.selectedIndex).children;
            }
            else
            {
                current = nullptr;
            }
        }

        m_builtOptionsRevision = m_owner->m_optionsRevision;
        m_builtValue = m_owner->m_value;
        m_columnCacheValid = true;
        ++m_owner->m_popupColumnBuildCount;
        m_owner->syncCascaderPerfCounters();
    }

    void updateSizeAndPosition()
    {
        const int columnCount = std::max(1, static_cast<int>(m_columns.size()));
        int maxItemsInAnyCol = 0;
        for (const auto& col : m_columns)
        {
            if (col.options)
            {
                maxItemsInAnyCol = std::max(maxItemsInAnyCol, static_cast<int>(col.options->size()));
            }
        }
        maxItemsInAnyCol = std::min(std::max(1, maxItemsInAnyCol), kMaxVisibleItems);

        const auto& token = antTheme->tokens();
        int optionHeight = token.controlHeight;
        if (m_owner->cascaderSize() == Ant::Size::Large)
        {
            optionHeight = token.controlHeightLG;
        }
        else if (m_owner->cascaderSize() == Ant::Size::Small)
        {
            optionHeight = token.controlHeightSM;
        }

        const int popupWidth = columnCount * kColumnWidth + kPopupHPadding * 2 + kPopupShadowMargin * 2;
        const int popupHeight = std::max(kMinPopupPanelHeight, maxItemsInAnyCol * optionHeight + kPopupVPadding * 2)
            + kPopupShadowMargin * 2;

        const QPoint globalPos = AntPickerStyle::popupPosition(m_owner, QSize(popupWidth, popupHeight),
            kPopupShadowMargin, kPopupVPadding);
        const QRect target(globalPos.x(), globalPos.y(), popupWidth, popupHeight);
        if (geometry() == target)
        {
            ++m_owner->m_popupGeometrySkipCount;
            m_owner->syncCascaderPerfCounters();
            return;
        }

        ++m_owner->m_popupGeometryApplyCount;
        m_owner->syncCascaderPerfCounters();
        if (isVisible() && !AntPopupMotion::isClosing(this))
            AntPopupMotion::stop(this);
        setGeometry(target);
    }

    void setHoveredCell(int col, int row)
    {
        if (m_hoveredColumn == col && m_hoveredRow == row)
        {
            return;
        }

        const int previousColumn = m_hoveredColumn;
        const int previousRow = m_hoveredRow;
        if (previousColumn >= 0 && previousColumn < m_columns.size())
        {
            m_columns[previousColumn].highlightedIndex = -1;
        }

        if (col >= 0 && col < m_columns.size() && row >= 0 && m_columns[col].options && row < m_columns[col].options->size())
        {
            m_columns[col].highlightedIndex = row;
        }

        m_hoveredColumn = col;
        m_hoveredRow = row;

        QRect dirty = rowRect(previousColumn, previousRow).united(rowRect(col, row)).adjusted(-2, -2, 2, 2).intersected(rect());
        if (dirty.isNull())
        {
            update();
            return;
        }
        ++m_owner->m_popupScopedRowUpdateCount;
        m_owner->syncCascaderPerfCounters();
        update(dirty);
    }

    void invalidateCaches()
    {
        m_columnCacheValid = false;
        m_metricsCacheValid = false;
        m_builtValue.clear();
        m_columns.clear();
    }

    bool navigate(int key)
    {
        if (key == Qt::Key_Escape)
        {
            m_owner->setOpen(false);
            return true;
        }
        if (m_columns.isEmpty())
            return false;
        int column = m_hoveredColumn >= 0 && m_hoveredColumn < m_columns.size()
            ? m_hoveredColumn : static_cast<int>(m_columns.size()) - 1;
        if (key == Qt::Key_Left)
        {
            if (column > 0)
            {
                m_columns.resize(column);
                m_columnCacheValid = false;
                --column;
                setHoveredCell(column, m_columns.at(column).selectedIndex);
                updateSizeAndPosition();
                update();
            }
            return true;
        }
        const auto& col = m_columns.at(column);
        int row = col.highlightedIndex >= 0 ? col.highlightedIndex : col.selectedIndex;
        if (key == Qt::Key_Right || key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space)
        {
            if (row < 0 || row >= col.options->size())
                return navigate(Qt::Key_Down);
            const auto& item = col.options->at(row);
            if (item.disabled)
                return true;
            const bool leaf = item.children.isEmpty();
            if (leaf && key == Qt::Key_Right)
                return true;
            handleColumnClick(column, row, false);
            if (!leaf)
            {
                setHoveredCell(-1, -1);
                navigate(Qt::Key_Down);
            }
            return true;
        }
        if (key != Qt::Key_Up && key != Qt::Key_Down && key != Qt::Key_Home && key != Qt::Key_End)
            return false;
        const int count = static_cast<int>(col.options->size());
        const bool up = key == Qt::Key_Up || key == Qt::Key_End;
        if (key == Qt::Key_Home || key == Qt::Key_End || row < 0)
            row = up ? 0 : -1;
        for (int n = 0; n < count; ++n)
        {
            row = (row + (up ? -1 : 1) + count) % count;
            if (!col.options->at(row).disabled)
            {
                auto& offset = m_columns[column].offset;
                const int next = qBound(qMax(0, row - kMaxVisibleItems + 1), offset, row);
                if (offset != next)
                {
                    offset = next;
                    update();
                }
                setHoveredCell(column, row);
                break;
            }
        }
        return true;
    }

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        if (navigate(event->key()))
            event->accept();
        else
            QFrame::keyPressEvent(event);
    }

    void wheelEvent(QWheelEvent* event) override
    {
        const auto metrics = popupMetrics();
        const auto point = antEventPosition(event).toPoint();
        const int column = (point.x() - metrics.contentRect.left()) / kColumnWidth;
        if (metrics.contentRect.contains(point) && column >= 0 && column < m_columns.size())
        {
            auto& col = m_columns[column];
            const int maxOffset = qMax(0, static_cast<int>(col.options->size()) - kMaxVisibleItems);
            const int delta = event->pixelDelta().isNull() ? event->angleDelta().y() : event->pixelDelta().y();
            if (maxOffset && delta)
            {
                col.offset = qBound(0, col.offset + (delta < 0 ? 1 : -1), maxOffset);
                setHoveredCell(-1, -1);
                update();
                event->accept();
                return;
            }
        }
        QFrame::wheelEvent(event);
    }

    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)

        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);

        const CascaderPopupMetrics metrics = popupMetrics();
        QRect panelRect = metrics.panelRect;
        AntPopupShadow::draw(painter, rect(), kPopupShadowMargin);

        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorBgElevated);
        painter.drawRoundedRect(panelRect, token.borderRadiusLG, token.borderRadiusLG);

        QRect contentRect = metrics.contentRect;

        int colX = contentRect.left();
        for (int colIdx = 0; colIdx < m_columns.size(); ++colIdx)
        {
            const ColumnState& col = m_columns.at(colIdx);
            if (!col.options || col.options->isEmpty())
            {
                break;
            }

            int colRight = colX + kColumnWidth;

            if (colIdx > 0)
            {
                painter.setPen(QPen(token.colorSplit, token.lineWidth));
                painter.drawLine(QPointF(colX - 0.5, contentRect.top()),
                                 QPointF(colX - 0.5, contentRect.bottom()));
            }

            for (int rowIdx = col.offset; rowIdx < col.options->size() && rowIdx < col.offset + kMaxVisibleItems; ++rowIdx)
            {
                const AntCascaderOption& opt = col.options->at(rowIdx);
                QRect itemRect(colX, contentRect.top() + (rowIdx - col.offset) * metrics.optionHeight, kColumnWidth, metrics.optionHeight);

                bool isSelected = col.selectedIndex == rowIdx;
                bool isHighlighted = col.highlightedIndex == rowIdx;
                bool isDisabled = opt.disabled;

                QRectF bgRect = QRectF(itemRect).adjusted(4, 2, -4, -2);

                if (isSelected)
                {
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(token.colorPrimaryBg);
                    painter.drawRoundedRect(bgRect, token.borderRadiusSM, token.borderRadiusSM);
                }
                else if (isHighlighted && !isDisabled)
                {
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(token.colorFillTertiary);
                    painter.drawRoundedRect(bgRect, token.borderRadiusSM, token.borderRadiusSM);
                }

                QFont f = painter.font();
                f.setPixelSize(metrics.fontSize);
                f.setWeight(isSelected ? QFont::DemiBold : QFont::Normal);
                painter.setFont(f);

                QColor textColor = isDisabled ? token.colorTextDisabled : token.colorText;
                painter.setPen(textColor);

                bool hasChildren = !opt.isLeaf && !opt.children.isEmpty();
                int rightPad = kOptionHPadding;
                if (hasChildren)
                {
                    rightPad = kArrowSize + kOptionHPadding;
                }

                QRect textRect = itemRect.adjusted(kOptionHPadding, 0, -rightPad, 0);
                painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, opt.label);

                if (hasChildren)
                {
                    const QRectF arrowRect(itemRect.right() - kOptionHPadding - kArrowSize,
                                           itemRect.center().y() - kArrowSize / 2.0,
                                           kArrowSize,
                                           kArrowSize);
                    AntIconPainter::drawIcon(painter,
                                             Ant::IconType::Right,
                                             arrowRect,
                                             isDisabled ? token.colorTextDisabled : token.colorTextTertiary);
                }
            }

            colX = colRight;
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        const CascaderPopupMetrics metrics = popupMetrics();
        QRect contentRect = metrics.contentRect;
        QPoint pos = event->pos();

        if (!contentRect.contains(pos))
        {
            setHoveredCell(-1, -1);
            return;
        }

        int relX = pos.x() - contentRect.left();
        int relY = pos.y() - contentRect.top();
        int colIdx = relX / kColumnWidth;
        int rowIdx = relY / metrics.optionHeight;

        if (colIdx < 0 || colIdx >= m_columns.size())
        {
            setHoveredCell(-1, -1);
            return;
        }

        const ColumnState& col = m_columns.at(colIdx);
        rowIdx += col.offset;
        if (!col.options || rowIdx < 0 || rowIdx >= col.options->size())
        {
            setHoveredCell(-1, -1);
            return;
        }

        setHoveredCell(colIdx, rowIdx);

        if (m_owner->expandTrigger() == Ant::Trigger::Hover)
        {
            handleColumnExpand(colIdx, rowIdx);
        }

        QFrame::mouseMoveEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() != Qt::LeftButton)
        {
            QFrame::mousePressEvent(event);
            return;
        }

        const CascaderPopupMetrics metrics = popupMetrics();
        QRect contentRect = metrics.contentRect;
        QPoint pos = event->pos();
        if (!contentRect.contains(pos))
        {
            return;
        }

        int relX = pos.x() - contentRect.left();
        int relY = pos.y() - contentRect.top();
        int colIdx = relX / kColumnWidth;
        int rowIdx = relY / metrics.optionHeight;

        if (colIdx < 0 || colIdx >= m_columns.size())
        {
            return;
        }

        const ColumnState& col = m_columns.at(colIdx);
        rowIdx += col.offset;
        if (!col.options || rowIdx < 0 || rowIdx >= col.options->size())
        {
            return;
        }

        const AntCascaderOption& opt = col.options->at(rowIdx);
        if (opt.disabled)
        {
            return;
        }

        handleColumnClick(colIdx, rowIdx);
        event->accept();
    }

    void hideEvent(QHideEvent* event) override
    {
        if (m_owner && m_owner->isOpen())
        {
            m_owner->setOpen(false);
        }
        QFrame::hideEvent(event);
    }

    void resizeEvent(QResizeEvent* event) override
    {
        m_metricsCacheValid = false;
        QFrame::resizeEvent(event);
    }

private:
    CascaderPopupMetrics popupMetrics()
    {
        if (m_metricsCacheValid &&
            m_metricsCacheSize == size() &&
            m_metricsCacheCascaderSize == m_owner->cascaderSize())
        {
            ++m_owner->m_popupMetricsCacheHitCount;
            m_owner->syncCascaderPerfCounters();
            return m_metricsCache;
        }

        const auto& token = antTheme->tokens();
        CascaderPopupMetrics metrics;
        metrics.panelRect = rect().adjusted(kPopupShadowMargin,
                                            kPopupShadowMargin,
                                            -kPopupShadowMargin,
                                            -kPopupShadowMargin);
        metrics.contentRect = metrics.panelRect.adjusted(kPopupHPadding,
                                                         kPopupVPadding,
                                                         -kPopupHPadding,
                                                         -kPopupVPadding);
        metrics.optionHeight = token.controlHeight;
        metrics.fontSize = token.fontSize;
        if (m_owner->cascaderSize() == Ant::Size::Large)
        {
            metrics.optionHeight = token.controlHeightLG;
            metrics.fontSize = token.fontSizeLG;
        }
        else if (m_owner->cascaderSize() == Ant::Size::Small)
        {
            metrics.optionHeight = token.controlHeightSM;
            metrics.fontSize = token.fontSizeSM;
        }

        m_metricsCache = metrics;
        m_metricsCacheSize = size();
        m_metricsCacheCascaderSize = m_owner->cascaderSize();
        m_metricsCacheValid = true;
        ++m_owner->m_popupMetricsBuildCount;
        m_owner->syncCascaderPerfCounters();
        return m_metricsCache;
    }

    QRect rowRect(int colIdx, int rowIdx)
    {
        if (colIdx < 0 || rowIdx < 0 || colIdx >= m_columns.size())
        {
            return {};
        }
        const ColumnState& col = m_columns.at(colIdx);
        if (!col.options || rowIdx >= col.options->size())
        {
            return {};
        }
        const CascaderPopupMetrics metrics = popupMetrics();
        return QRect(metrics.contentRect.left() + colIdx * kColumnWidth,
                     metrics.contentRect.top() + (rowIdx - col.offset) * metrics.optionHeight,
                     kColumnWidth,
                     metrics.optionHeight);
    }

    QRect columnsDirtyRect(int firstColumn)
    {
        if (firstColumn < 0 || firstColumn >= m_columns.size())
        {
            return {};
        }
        const CascaderPopupMetrics metrics = popupMetrics();
        const int left = metrics.contentRect.left() + firstColumn * kColumnWidth;
        return QRect(left,
                     metrics.contentRect.top(),
                     metrics.contentRect.right() - left + 1,
                     metrics.contentRect.height()).adjusted(-2, -2, 2, 2).intersected(rect());
    }

    void handleColumnClick(int colIdx, int rowIdx, bool commitParent = true)
    {
        if (colIdx < 0 || colIdx >= m_columns.size())
        {
            return;
        }

        const ColumnState& col = m_columns.at(colIdx);
        if (!col.options || rowIdx < 0 || rowIdx >= col.options->size())
        {
            return;
        }

        const AntCascaderOption& opt = col.options->at(rowIdx);

        QStringList newPath;
        for (int i = 0; i < colIdx; ++i)
        {
            const ColumnState& prevCol = m_columns.at(i);
            if (prevCol.selectedIndex >= 0 && prevCol.options)
            {
                newPath.push_back(prevCol.options->at(prevCol.selectedIndex).value.toString());
            }
        }
        newPath.push_back(opt.value.toString());

        if (opt.isLeaf || opt.children.isEmpty())
        {
            QPointer<AntCascader> owner(m_owner);
            owner->setValue(newPath);
            if (owner)
                owner->setOpen(false);
        }
        else
        {
            const int oldColumnCount = m_columns.size();
            const QRect oldTailDirty = columnsDirtyRect(colIdx);
            m_columns.resize(colIdx + 1);
            m_columns[colIdx].selectedIndex = rowIdx;
            m_columns[colIdx].highlightedIndex = -1;

            ColumnState newCol;
            newCol.options = &opt.children;
            newCol.highlightedIndex = -1;
            newCol.selectedIndex = -1;
            m_columns.push_back(newCol);

            m_columnCacheValid = false;

            updateSizeAndPosition();
            const QRect newTailDirty = columnsDirtyRect(colIdx);
            const QRect dirty = oldTailDirty.united(newTailDirty).intersected(rect());
            if (!dirty.isNull() && oldColumnCount == m_columns.size())
            {
                ++m_owner->m_popupScopedColumnUpdateCount;
                m_owner->syncCascaderPerfCounters();
                update(dirty);
            }
            else
            {
                ++m_owner->m_popupScopedColumnUpdateCount;
                m_owner->syncCascaderPerfCounters();
                update();
            }
            if (commitParent)
                m_owner->setValue(newPath);
        }
    }

    void handleColumnExpand(int colIdx, int rowIdx)
    {
        if (colIdx < 0 || colIdx >= m_columns.size())
        {
            return;
        }

        const ColumnState& col = m_columns.at(colIdx);
        if (!col.options || rowIdx < 0 || rowIdx >= col.options->size())
        {
            return;
        }

        if (col.selectedIndex == rowIdx)
        {
            return;
        }

        const AntCascaderOption& opt = col.options->at(rowIdx);
        if (opt.disabled || opt.isLeaf || opt.children.isEmpty())
        {
            return;
        }

        handleColumnClick(colIdx, rowIdx, false);
    }

    AntCascader* m_owner = nullptr;
    QVector<ColumnState> m_columns;
    int m_hoveredColumn = -1;
    int m_hoveredRow = -1;
    bool m_columnCacheValid = false;
    quint64 m_builtOptionsRevision = 0;
    QStringList m_builtValue;
    bool m_metricsCacheValid = false;
    QSize m_metricsCacheSize;
    Ant::Size m_metricsCacheCascaderSize = Ant::Size::Middle;
    CascaderPopupMetrics m_metricsCache;
};
