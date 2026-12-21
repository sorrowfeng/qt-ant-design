#include "AntTabs.h"
#include "AntDropdown.h"

#include <QEvent>
#include <QFocusEvent>
#include <QPointer>
#include <QWheelEvent>
#include <QEasingCurve>
#include <QKeyEvent>
#include <QLayout>
#include <QMargins>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QStyle>

#include <algorithm>

#include "../styles/AntTabsStyle.h"
#include "core/AntTheme.h"
#include "core/AntCompat.h"
#include "core/AntStyleBase.h"
#include "styles/AntIconSvgRenderer.h"

namespace
{
QPainterPath cardTabPath(const QRectF& rect, Ant::TabsPlacement placement, qreal radius)
{
    QPainterPath path;
    if (placement == Ant::TabsPlacement::Top)
    {
        path.moveTo(rect.left(), rect.bottom());
        path.lineTo(rect.left(), rect.top() + radius);
        path.quadTo(rect.left(), rect.top(), rect.left() + radius, rect.top());
        path.lineTo(rect.right() - radius, rect.top());
        path.quadTo(rect.right(), rect.top(), rect.right(), rect.top() + radius);
        path.lineTo(rect.right(), rect.bottom());
        path.closeSubpath();
        return path;
    }
    if (placement == Ant::TabsPlacement::Bottom)
    {
        path.moveTo(rect.left(), rect.top());
        path.lineTo(rect.left(), rect.bottom() - radius);
        path.quadTo(rect.left(), rect.bottom(), rect.left() + radius, rect.bottom());
        path.lineTo(rect.right() - radius, rect.bottom());
        path.quadTo(rect.right(), rect.bottom(), rect.right(), rect.bottom() - radius);
        path.lineTo(rect.right(), rect.top());
        path.closeSubpath();
        return path;
    }
    path.addRoundedRect(rect, radius, radius);
    return path;
}

QMargins defaultLayoutMargins(QWidget* widget)
{
    if (!widget || !widget->style())
    {
        return {};
    }
    auto* style = widget->style();
    return QMargins(style->pixelMetric(QStyle::PM_LayoutLeftMargin, nullptr, widget),
                    style->pixelMetric(QStyle::PM_LayoutTopMargin, nullptr, widget),
                    style->pixelMetric(QStyle::PM_LayoutRightMargin, nullptr, widget),
                    style->pixelMetric(QStyle::PM_LayoutBottomMargin, nullptr, widget));
}

void clearDefaultPageLayoutMargins(QWidget* page)
{
    if (!page || !page->layout())
    {
        return;
    }

    QLayout* layout = page->layout();
    if (layout->contentsMargins() == defaultLayoutMargins(page))
    {
        AntTabs::useTabContentLayout(layout);
    }
}
} // namespace

AntTabs::AntTabs(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntTabsStyle>(this);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("AntTabsStack"));
    m_stack->setAutoFillBackground(false);

    m_indicatorAnimation = new QPropertyAnimation(this, "indicatorRect", this);
    m_indicatorAnimation->setDuration(300);
    m_indicatorAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateTabLayoutCache();
        updateStackGeometry();
        syncIndicatorRect();
        update();
    });
    syncTabsPerfCounters();
}

QString AntTabs::activeKey() const { return m_activeKey; }

void AntTabs::setActiveKey(const QString& key)
{
    setActiveIndex(indexOfKey(key));
}

Ant::TabsType AntTabs::tabsType() const { return m_tabsType; }

void AntTabs::setTabsType(Ant::TabsType type)
{
    if (m_tabsType == type)
    {
        return;
    }
    m_tabsType = type;
    invalidateTabLayoutCache();
    updateStackGeometry();
    syncIndicatorRect();
    update();
    Q_EMIT tabsTypeChanged(m_tabsType);
}

Ant::Size AntTabs::size() const { return m_size; }

void AntTabs::setSize(Ant::Size size)
{
    if (m_size == size)
    {
        return;
    }
    m_size = size;
    invalidateTabLayoutCache();
    updateStackGeometry();
    syncIndicatorRect();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT tabsSizeChanged(m_size);
}

Ant::TabsPlacement AntTabs::tabPlacement() const { return m_tabPlacement; }

void AntTabs::setTabPlacement(Ant::TabsPlacement placement)
{
    if (m_tabPlacement == placement)
    {
        return;
    }
    m_tabPlacement = placement;
    invalidateTabLayoutCache();
    updateStackGeometry();
    syncIndicatorRect();
    update();
    Q_EMIT tabPlacementChanged(m_tabPlacement);
}

bool AntTabs::isCentered() const { return m_centered; }

void AntTabs::setCentered(bool centered)
{
    if (m_centered == centered)
    {
        return;
    }
    m_centered = centered;
    invalidateTabLayoutCache();
    syncIndicatorRect();
    update();
    Q_EMIT centeredChanged(m_centered);
}

bool AntTabs::isAnimated() const { return m_animated; }

void AntTabs::setAnimated(bool animated)
{
    if (m_animated == animated)
    {
        return;
    }
    m_animated = animated;
    if (!m_animated)
    {
        syncIndicatorRect();
    }
    Q_EMIT animatedChanged(m_animated);
}

bool AntTabs::isHideAdd() const { return m_hideAdd; }

void AntTabs::setHideAdd(bool hide)
{
    if (m_hideAdd == hide)
    {
        return;
    }
    m_hideAdd = hide;
    invalidateTabLayoutCache();
    syncIndicatorRect();
    update();
    Q_EMIT hideAddChanged(m_hideAdd);
}

int AntTabs::tabBarGutter() const { return m_tabBarGutter; }

void AntTabs::setTabBarGutter(int gutter)
{
    gutter = std::max(0, gutter);
    if (m_tabBarGutter == gutter)
    {
        return;
    }
    m_tabBarGutter = gutter;
    invalidateTabLayoutCache();
    updateStackGeometry();
    syncIndicatorRect();
    update();
    Q_EMIT tabBarGutterChanged(m_tabBarGutter);
}

QRectF AntTabs::indicatorRect() const { return m_indicatorRect; }

void AntTabs::setIndicatorRect(const QRectF& rect)
{
    if (m_indicatorRect == rect)
    {
        return;
    }
    const QRect dirty = indicatorDirtyRect(m_indicatorRect).united(indicatorDirtyRect(rect)).intersected(this->rect());
    m_indicatorRect = rect;
    if (!dirty.isNull())
    {
        ++m_scopedUpdateCount;
        syncTabsPerfCounters();
        update(dirty);
    }
    else
    {
        update();
    }
}

int AntTabs::addTab(QWidget* page,
                    const QString& key,
                    const QString& label,
                    const QString& iconText,
                    bool disabled,
                    bool closable)
{
    if (!page || key.isEmpty() || indexOfKey(key) >= 0)
    {
        return -1;
    }

    AntTabItem item;
    item.key = key;
    item.label = label;
    item.iconText = iconText;
    item.page = page;
    item.disabled = disabled;
    item.closable = closable;
    clearDefaultPageLayoutMargins(page);
    m_tabs.append(item);
    m_stack->addWidget(page);
    invalidateTabLayoutCache();

    if (m_activeKey.isEmpty() && !disabled)
    {
        setActiveIndex(m_tabs.size() - 1);
    }
    updateStackGeometry();
    syncIndicatorRect();
    update();
    return m_tabs.size() - 1;
}

void AntTabs::useTabContentLayout(QWidget* page)
{
    if (!page)
    {
        return;
    }
    useTabContentLayout(page->layout());
}

void AntTabs::useTabContentLayout(QLayout* layout)
{
    if (!layout)
    {
        return;
    }
    layout->setContentsMargins(0, 0, 0, 0);
}

void AntTabs::removeTab(const QString& key)
{
    const int index = indexOfKey(key);
    if (index < 0)
    {
        return;
    }

    const bool removedActive = m_activeKey == key;
    QWidget* page = m_tabs.at(index).page;
    m_stack->removeWidget(page);
    if (page)
    {
        page->deleteLater();
    }
    m_hoveredIndex = -1;
    m_hoveredCloseIndex = -1;
    m_addHovered = false;
    m_tabs.removeAt(index);
    if (m_focusedKey == key)
        m_focusedKey.clear();
    invalidateTabLayoutCache();

    if (removedActive)
    {
        m_activeKey.clear();
        const int tabCount = static_cast<int>(m_tabs.size());
        for (int i = std::min(index, tabCount - 1); i >= 0 && i < tabCount; --i)
        {
            if (!m_tabs.at(i).disabled)
            {
                setActiveIndex(i);
                break;
            }
        }
        if (m_activeKey.isEmpty())
        {
            for (int i = 0; i < tabCount; ++i)
            {
                if (!m_tabs.at(i).disabled)
                {
                    setActiveIndex(i);
                    break;
                }
            }
        }
    }
    updateStackGeometry();
    syncIndicatorRect();
    update();
    if (removedActive && m_activeKey.isEmpty())
    {
        Q_EMIT activeKeyChanged(m_activeKey);
        Q_EMIT currentChanged(-1);
    }
}

void AntTabs::clearTabs()
{
    const bool hadActive = !m_activeKey.isEmpty();
    m_focusedKey.clear();
    m_pressedKey.clear();
    m_scrollOffset = 0;
    if (m_overflow)
    {
        m_overflow->setOpen(false);
        m_more->hide();
    }
    m_hoveredIndex = -1;
    m_hoveredCloseIndex = -1;
    m_addHovered = false;
    while (!m_tabs.isEmpty())
    {
        QWidget* page = m_tabs.takeLast().page;
        m_stack->removeWidget(page);
        if (page)
        {
            page->deleteLater();
        }
    }
    m_activeKey.clear();
    m_indicatorAnimation->stop();
    m_indicatorRect = QRectF();
    m_indicatorReady = false;
    invalidateTabLayoutCache();
    updateStackGeometry();
    update();
    if (hadActive)
    {
        Q_EMIT activeKeyChanged(m_activeKey);
        Q_EMIT currentChanged(-1);
    }
}

void AntTabs::setTabText(const QString& key, const QString& label)
{
    const int index = indexOfKey(key);
    if (index < 0 || m_tabs[index].label == label)
    {
        return;
    }
    m_tabs[index].label = label;
    invalidateTabLayoutCache();
    syncIndicatorRect();
    update();
}

void AntTabs::setTabEnabled(const QString& key, bool enabled)
{
    const int index = indexOfKey(key);
    if (index < 0 || m_tabs.at(index).disabled == !enabled)
    {
        return;
    }

    const bool wasActive = m_activeKey == key;
    m_tabs[index].disabled = !enabled;
    if (!enabled && m_focusedKey == key)
        m_focusedKey.clear();
    bool stateUpdatedByActiveChange = false;

    if (!enabled && wasActive)
    {
        const int fallback = fallbackEnabledIndex(index);
        if (fallback >= 0)
        {
            setActiveIndex(fallback);
            stateUpdatedByActiveChange = true;
        }
    }
    else if (enabled && m_activeKey.isEmpty())
    {
        setActiveIndex(index);
        stateUpdatedByActiveChange = true;
    }

    syncIndicatorRect();
    if (!stateUpdatedByActiveChange)
    {
        updateTabStateRegion(index, index);
    }
}

QSize AntTabs::sizeHint() const
{
    return QSize(520, tabBarExtent() + 64);
}

QSize AntTabs::minimumSizeHint() const
{
    return QSize(240, tabBarExtent() + 48);
}

void AntTabs::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    const auto& token = antTheme->tokens();

    const QRect bar = tabBarRect();
    if (isHorizontal())
    {
        const int y = m_tabPlacement == Ant::TabsPlacement::Top ? bar.bottom() : bar.top();
        painter.fillRect(QRect(bar.left(), y, bar.width(), token.lineWidth), token.colorBorderSecondary);
    }
    else
    {
        const int x = m_tabPlacement == Ant::TabsPlacement::Left ? bar.right() : bar.left();
        painter.fillRect(QRect(x, bar.top(), token.lineWidth, bar.height()), token.colorBorderSecondary);
    }

    const auto layouts = tabLayouts();
    const int active = activeIndex();
    painter.save();
    painter.setClipRect(m_tabViewport);
    for (int i = 0; i < m_tabs.size(); ++i)
    {
        const auto& layout = layouts.at(i);
        if (!layout.tabRect.intersects(m_tabViewport))
            continue;
        const auto& item = m_tabs.at(i);
        drawTab(painter, item, layout, i == active, i == m_hoveredIndex);
        if (item.key == m_focusedKey && !item.disabled)
        {
            const int margin = AntStyleBase::focusPaddingFor();
            QRect focus = layout.tabRect.adjusted(margin, margin, -margin, -margin);
            if (m_tabsType == Ant::TabsType::Line)
                focus.setHeight(qMin(focus.height(), qRound(tabFontSize() * token.lineHeight)));
            focus.moveCenter(layout.tabRect.center());
            AntStyleBase::drawButtonFocusOutline(&painter, focus, token.borderRadiusXS);
        }
    }
    if (m_tabsType == Ant::TabsType::Line && !m_indicatorRect.isNull())
        painter.fillRect(m_indicatorRect, token.colorPrimary);
    painter.restore();

    if (!m_cachedAddButtonRect.isNull())
        drawAddButton(painter, m_cachedAddButtonRect);
    if (!m_moreRect.isEmpty())
    {
        QRect icon(0, 0, token.fontSize, token.fontSize);
        icon.moveCenter(m_moreRect.center());
        if (!AntIconSvgRenderer::drawIcon(painter, QStringLiteral("EllipsisOutlined"), icon, token.colorText))
        {
            painter.setPen(token.colorText);
            painter.drawText(m_moreRect, Qt::AlignCenter, QStringLiteral("…"));
        }
    }
}

void AntTabs::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    syncIndicatorRect();
}

void AntTabs::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    if (event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason)
    {
        m_focusedKey = m_activeKey;
        syncIndicatorRect();
        update(tabBarRect());
    }
}

void AntTabs::focusOutEvent(QFocusEvent* event)
{
    m_focusedKey.clear();
    m_pressedKey.clear();
    m_addPressed = false;
    update(tabBarRect());
    QWidget::focusOutEvent(event);
}

void AntTabs::wheelEvent(QWheelEvent* event)
{
    (void)tabLayouts();
    if (!m_maxScroll || !tabBarRect().contains(antEventPositionPoint(event)))
        return QWidget::wheelEvent(event);
    const bool pixels = !event->pixelDelta().isNull();
    const QPoint delta = pixels ? event->pixelDelta() : event->angleDelta();
    int distance = qAbs(delta.x()) > qAbs(delta.y()) ? delta.x() : delta.y();
    if (!pixels)
        distance = qRound(distance * tabBarExtent() / 120.0);
    const int next = qBound(0, m_scrollOffset - distance, m_maxScroll);
    if (next == m_scrollOffset)
        return QWidget::wheelEvent(event);
    event->accept();
    m_scrollOffset = next;
    m_hoveredIndex = m_hoveredCloseIndex = -1;
    invalidateTabLayoutCache();
    m_indicatorAnimation->stop();
    setIndicatorRect(targetIndicatorRect(activeIndex()));
    syncOverflow();
    update(tabBarRect());
}

void AntTabs::resizeEvent(QResizeEvent* event)
{
    updateStackGeometry();
    syncIndicatorRect();
    QWidget::resizeEvent(event);
}

void AntTabs::changeEvent(QEvent* event)
{
    switch (event->type())
    {
    case QEvent::FontChange:
    case QEvent::ApplicationFontChange:
    case QEvent::StyleChange:
    case QEvent::LayoutDirectionChange:
        invalidateTabLayoutCache();
        updateStackGeometry();
        if (m_indicatorAnimation)
        {
            syncIndicatorRect();
        }
        update();
        break;
    default:
        break;
    }
    QWidget::changeEvent(event);
}

void AntTabs::mouseMoveEvent(QMouseEvent* event)
{
    const int hovered = tabAt(event->pos());
    const int closeHovered = closeAt(event->pos());
    const bool addHovered = addButtonRect().contains(event->pos());
    setCursor(hovered >= 0 && m_tabs.at(hovered).disabled ? Qt::ForbiddenCursor
              : (hovered >= 0 || addHovered) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (m_hoveredIndex != hovered || m_hoveredCloseIndex != closeHovered || m_addHovered != addHovered)
    {
        const int previousHovered = m_hoveredIndex;
        const int previousClose = m_hoveredCloseIndex;
        const bool previousAddHovered = m_addHovered;
        m_hoveredIndex = hovered;
        m_hoveredCloseIndex = closeHovered;
        m_addHovered = addHovered;
        updateHoverRegion(previousHovered,
                          m_hoveredIndex,
                          previousClose,
                          m_hoveredCloseIndex,
                          previousAddHovered != m_addHovered);
    }
    QWidget::mouseMoveEvent(event);
}

void AntTabs::activateTab(int index)
{
    if (index < 0 || index >= m_tabs.size() || m_tabs.at(index).disabled)
        return;
    const QString key = m_tabs.at(index).key;
    QPointer<AntTabs> guard(this);
    Q_EMIT tabClicked(key);
    if (guard)
        setActiveKey(key);
}

void AntTabs::closeTab(int index)
{
    if (m_tabsType != Ant::TabsType::EditableCard || index < 0 || index >= m_tabs.size() ||
        m_tabs.at(index).disabled || !m_tabs.at(index).closable)
        return;
    const QString key = m_tabs.at(index).key;
    const bool keyboard = m_focusedKey == key;
    QPointer<AntTabs> guard(this);
    Q_EMIT tabCloseRequested(key);
    if (!guard)
        return;
    removeTab(key);
    if (guard && keyboard)
    {
        int next = index;
        while (next < m_tabs.size() && m_tabs.at(next).disabled)
            ++next;
        if (next >= m_tabs.size())
        {
            next = static_cast<int>(m_tabs.size()) - 1;
            while (next >= 0 && m_tabs.at(next).disabled)
                --next;
        }
        if (next >= 0)
            m_focusedKey = m_tabs.at(next).key;
        syncIndicatorRect();
        update(tabBarRect());
    }
}

void AntTabs::mousePressEvent(QMouseEvent* event)
{
    const int index = tabAt(event->pos());
    if (event->button() == Qt::MiddleButton && index >= 0)
    {
        event->accept();
        closeTab(index);
        return;
    }
    if (event->button() == Qt::LeftButton && tabBarRect().contains(event->pos()))
    {
        event->accept();
        m_focusedKey.clear();
        update(tabBarRect());
        m_pressedKey.clear();
        m_addPressed = addButtonRect().contains(event->pos());
        if (m_moreRect.contains(event->pos()) && m_overflow)
        {
            m_overflow->setOpen(true);
            return;
        }
        if (index >= 0 && !m_tabs.at(index).disabled)
        {
            m_pressedKey = m_tabs.at(index).key;
            m_closePressed = closeAt(event->pos()) == index;
        }
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntTabs::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return QWidget::mouseReleaseEvent(event);
    event->accept();
    const bool add = m_addPressed;
    m_addPressed = false;
    const QString pressed = m_pressedKey;
    m_pressedKey.clear();
    if (add && addButtonRect().contains(event->pos()))
    {
        Q_EMIT tabAddRequested();
        return;
    }
    const int index = tabAt(event->pos());
    if (index < 0 || pressed != m_tabs.at(index).key || m_closePressed != (closeAt(event->pos()) == index))
        return;
    if (m_closePressed)
        closeTab(index);
    else
        activateTab(index);
}

void AntTabs::leaveEvent(QEvent* event)
{
    const int previousHovered = m_hoveredIndex;
    const int previousClose = m_hoveredCloseIndex;
    const bool previousAddHovered = m_addHovered;
    m_hoveredIndex = -1;
    m_hoveredCloseIndex = -1;
    m_addHovered = false;
    updateHoverRegion(previousHovered, m_hoveredIndex, previousClose, m_hoveredCloseIndex, previousAddHovered);
    QWidget::leaveEvent(event);
}

void AntTabs::keyPressEvent(QKeyEvent* event)
{
    if (m_tabs.isEmpty())
        return QWidget::keyPressEvent(event);

    const int key = event->key();
    int index = indexOfKey(m_focusedKey.isEmpty() ? m_activeKey : m_focusedKey);
    if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space)
    {
        event->accept();
        if (!event->isAutoRepeat())
            activateTab(index);
        return;
    }
    if ((key == Qt::Key_Backspace || key == Qt::Key_Delete) && m_tabsType == Ant::TabsType::EditableCard)
    {
        event->accept();
        if (!event->isAutoRepeat())
            closeTab(index);
        return;
    }
    const bool home = key == Qt::Key_Home;
    const bool end = key == Qt::Key_End;
    const bool next = isHorizontal() ? key == Qt::Key_Right : key == Qt::Key_Down;
    const bool prev = isHorizontal() ? key == Qt::Key_Left : key == Qt::Key_Up;
    if (!home && !end && !next && !prev)
        return QWidget::keyPressEvent(event);

    event->accept();
    int offset = next || home ? 1 : -1;
    if (home || end)
        index = home ? -1 : 0;
    else if (isHorizontal() && isRightToLeft())
        offset *= -1;
    const int count = static_cast<int>(m_tabs.size());
    for (int step = 0; step < count; ++step)
    {
        index = (index + offset + count) % count;
        if (!m_tabs.at(index).disabled)
        {
            m_focusedKey = m_tabs.at(index).key;
            syncIndicatorRect();
            update(tabBarRect());
            return;
        }
    }
}

int AntTabs::indexOfKey(const QString& key) const
{
    for (int i = 0; i < m_tabs.size(); ++i)
    {
        if (m_tabs.at(i).key == key)
        {
            return i;
        }
    }
    return -1;
}

int AntTabs::activeIndex() const
{
    return indexOfKey(m_activeKey);
}

int AntTabs::fallbackEnabledIndex(int fromIndex) const
{
    const int tabCount = static_cast<int>(m_tabs.size());
    if (tabCount <= 0)
    {
        return -1;
    }

    const int start = qBound(0, fromIndex, tabCount - 1);
    for (int i = start - 1; i >= 0; --i)
    {
        if (!m_tabs.at(i).disabled)
        {
            return i;
        }
    }

    for (int i = start + 1; i < tabCount; ++i)
    {
        if (!m_tabs.at(i).disabled)
        {
            return i;
        }
    }

    return -1;
}

QRect AntTabs::tabBarRect() const
{
    const int extent = tabBarExtent();
    switch (m_tabPlacement)
    {
    case Ant::TabsPlacement::Bottom:
        return QRect(0, height() - extent, width(), extent);
    case Ant::TabsPlacement::Left:
        return QRect(0, 0, extent + 70, height());
    case Ant::TabsPlacement::Right:
        return QRect(width() - extent - 70, 0, extent + 70, height());
    case Ant::TabsPlacement::Top:
    default:
        return QRect(0, 0, width(), extent);
    }
}

QRect AntTabs::pageRect() const
{
    const int extent = tabBarExtent();
    const auto& token = antTheme->tokens();
    switch (m_tabPlacement)
    {
    case Ant::TabsPlacement::Bottom:
        return rect().adjusted(0, 0, 0, -extent - token.margin);
    case Ant::TabsPlacement::Left:
        return rect().adjusted(extent + 70 + token.paddingLG, 0, 0, 0);
    case Ant::TabsPlacement::Right:
        return rect().adjusted(0, 0, -extent - 70 - token.paddingLG, 0);
    case Ant::TabsPlacement::Top:
    default:
        return rect().adjusted(0, extent + token.margin, 0, 0);
    }
}

QVector<AntTabs::TabLayoutItem> AntTabs::tabLayouts() const
{
    const auto& token = antTheme->tokens();
    const QSize cacheSize = QWidget::size();
    if (m_tabLayoutCacheValid &&
        m_tabLayoutCacheRevision == m_tabLayoutRevision &&
        m_tabLayoutCacheSize == cacheSize)
    {
        ++m_tabLayoutCacheHitCount;
        syncTabsPerfCounters();
        return m_cachedTabLayouts;
    }

    QVector<TabLayoutItem> layouts;
    const QRect bar = tabBarRect();
    auto appendLayout = [&](const QRect& rect, const AntTabItem& item) {
        TabLayoutItem layout;
        layout.tabRect = rect;

        QRect paintedTab = rect;
        if (m_tabsType == Ant::TabsType::Line)
        {
            paintedTab.adjust(0, 6, 0, -6);
        }
        else
        {
            layout.cardPath = cardTabPath(QRectF(paintedTab).adjusted(0.5, 0.5, -0.5, 0.0),
                                          m_tabPlacement,
                                          token.borderRadiusLG);
        }

        QRect textRect = m_tabsType == Ant::TabsType::Line
                             ? paintedTab
                             : paintedTab.adjusted(tabPaddingX(), 0, -tabPaddingX(), 0);
        if (!item.iconText.isEmpty())
        {
            layout.iconRect = QRect(textRect.left(), textRect.top(), 18, textRect.height());
            textRect.adjust(24, 0, 0, 0);
        }
        if (m_tabsType == Ant::TabsType::EditableCard && item.closable)
        {
            layout.closeRect = closeRect(rect);
            textRect.adjust(0, 0, -24, 0);
        }
        layout.textRect = textRect;
        layouts.push_back(layout);
    };

    if (isHorizontal())
    {
        int total = 0;
        QVector<int> widths;
        const int gap = m_tabsType == Ant::TabsType::Line ? m_tabBarGutter : 2;
        for (const auto& item : m_tabs)
        {
            const int w = tabLength(item);
            widths.append(w);
            total += w;
        }
        const int tabCount = static_cast<int>(m_tabs.size());
        total += std::max(0, tabCount - 1) * gap;
        int x = bar.left();
        if (m_centered)
        {
            x = bar.left() + std::max(0, (bar.width() - total) / 2);
        }
        for (int i = 0; i < widths.size(); ++i)
        {
            appendLayout(QRect(x, bar.top(), widths.at(i), bar.height()), m_tabs.at(i));
            x += widths.at(i) + gap;
        }
    }
    else
    {
        int y = bar.top();
        const int gap = m_tabsType == Ant::TabsType::Line ? token.margin : 2;
        const int tabWidth = bar.width();
        for (const auto& item : m_tabs)
        {
            const int h = std::max(tabBarExtent() - token.paddingXS, 36);
            appendLayout(QRect(bar.left(), y, tabWidth, h), item);
            y += h + gap;
        }
    }

    QRect addRect;
    if (m_tabsType == Ant::TabsType::EditableCard && !m_hideAdd)
    {
        const int side = tabBarExtent() - token.paddingXS;
        if (isHorizontal())
        {
            const int x = layouts.isEmpty() ? bar.left() + token.padding : layouts.last().tabRect.right() + token.marginXS;
            addRect = QRect(x, bar.top() + token.paddingXS / 2, side, side);
        }
        else
        {
            const int y = layouts.isEmpty() ? bar.top() + token.paddingXS : layouts.last().tabRect.bottom() + token.marginXS;
            addRect = QRect(bar.left() + token.paddingXS, y, bar.width() - token.padding, side);
        }
    }

    // Keep the add button and the hidden-tab menu pinned while tabs scroll.
    const bool horizontal = isHorizontal();
    const bool rtl = horizontal && isRightToLeft();
    const auto extent = [horizontal](const QRect& r) { return horizontal ? r.width() : r.height(); };
    const QRect last = layouts.isEmpty() ? QRect() : layouts.last().tabRect;
    const int total = horizontal ? last.right() + 1 : last.bottom() + 1;
    m_moreRect = {};
    m_tabViewport = bar;
    m_maxScroll = 0;
    if (total > extent(bar) || (!addRect.isEmpty() && !bar.contains(addRect)))
    {
        const int add = addRect.isEmpty() ? 0 : extent(addRect);
        const int more = qMin(token.controlHeight, qMax(0, extent(bar) - add));
        if (horizontal)
        {
            if (add)
                addRect.moveRight(bar.right());
            m_moreRect = QRect(bar.right() + 1 - add - more, bar.top(), more, bar.height());
            m_tabViewport.setRight(m_moreRect.left() - 1);
        }
        else
        {
            if (add)
                addRect.moveBottom(bar.bottom());
            m_moreRect = QRect(bar.left(), bar.bottom() + 1 - add - more, bar.width(), more);
            m_tabViewport.setBottom(m_moreRect.top() - 1);
        }
        m_maxScroll = qMax(0, total - extent(m_tabViewport));
    }
    m_scrollOffset = qBound(0, m_scrollOffset, m_maxScroll);
    if (rtl)
    {
        m_moreRect = QStyle::visualRect(layoutDirection(), bar, m_moreRect);
        m_tabViewport = QStyle::visualRect(layoutDirection(), bar, m_tabViewport);
        addRect = QStyle::visualRect(layoutDirection(), bar, addRect);
    }
    if (m_scrollOffset || rtl)
    {
        const QPoint delta = horizontal ? QPoint(-m_scrollOffset, 0) : QPoint(0, -m_scrollOffset);
        for (auto& layout : layouts)
        {
            auto move = [&](const QRect& r) {
                return r.isEmpty() ? QRect() : QStyle::visualRect(horizontal ? layoutDirection() : Qt::LeftToRight,
                                                                  bar, r.translated(delta));
            };
            const QRect target = move(layout.tabRect);
            layout.cardPath.translate(target.topLeft() - layout.tabRect.topLeft());
            layout.tabRect = target;
            layout.textRect = move(layout.textRect);
            layout.iconRect = move(layout.iconRect);
            layout.closeRect = move(layout.closeRect);
        }
    }
    m_cachedTabLayouts = layouts;
    m_cachedAddButtonRect = addRect;
    m_tabLayoutCacheRevision = m_tabLayoutRevision;
    m_tabLayoutCacheSize = cacheSize;
    m_tabLayoutCacheValid = true;
    ++m_tabLayoutBuildCount;
    syncTabsPerfCounters();
    return m_cachedTabLayouts;
}

QRect AntTabs::addButtonRect() const
{
    (void)tabLayouts();
    return m_cachedAddButtonRect;
}

QRect AntTabs::closeRect(const QRect& tabRect) const
{
    const int side = 18;
    return QRect(tabRect.right() - side - 8, tabRect.center().y() - side / 2, side, side);
}

int AntTabs::tabAt(const QPoint& pos) const
{
    const auto layouts = tabLayouts();
    if (!m_tabViewport.contains(pos))
        return -1;
    for (int i = 0; i < layouts.size(); ++i)
    {
        if (layouts.at(i).tabRect.contains(pos))
        {
            return i;
        }
    }
    return -1;
}

int AntTabs::closeAt(const QPoint& pos) const
{
    if (m_tabsType != Ant::TabsType::EditableCard)
    {
        return -1;
    }
    const auto layouts = tabLayouts();
    if (!m_tabViewport.contains(pos))
        return -1;
    for (int i = 0; i < layouts.size(); ++i)
    {
        if (!m_tabs.at(i).disabled && m_tabs.at(i).closable && layouts.at(i).closeRect.contains(pos))
        {
            return i;
        }
    }
    return -1;
}

bool AntTabs::isHorizontal() const
{
    return m_tabPlacement == Ant::TabsPlacement::Top || m_tabPlacement == Ant::TabsPlacement::Bottom;
}

int AntTabs::tabBarExtent() const
{
    const auto& token = antTheme->tokens();
    if (m_tabsType == Ant::TabsType::Card || m_tabsType == Ant::TabsType::EditableCard)
    {
        switch (m_size)
        {
        case Ant::Size::Large:
            return token.controlHeightLG + 8;
        case Ant::Size::Small:
            return token.controlHeight;
        case Ant::Size::Middle:
        default:
            return token.controlHeightLG;
        }
    }
    switch (m_size)
    {
    case Ant::Size::Large:
        return qRound(token.fontSizeLG * 1.5) + token.padding * 2;
    case Ant::Size::Small:
        return qRound(token.fontSize * token.lineHeight) + token.paddingXS * 2;
    case Ant::Size::Middle:
    default:
        return qRound(token.fontSize * token.lineHeight) + token.paddingSM * 2;
    }
}

int AntTabs::tabPaddingX() const
{
    const auto& token = antTheme->tokens();
    switch (m_size)
    {
    case Ant::Size::Large:
        return token.paddingLG;
    case Ant::Size::Small:
        return token.paddingSM;
    case Ant::Size::Middle:
    default:
        return token.padding;
    }
}

int AntTabs::tabFontSize() const
{
    const auto& token = antTheme->tokens();
    switch (m_size)
    {
    case Ant::Size::Large:
        return token.fontSizeLG;
    case Ant::Size::Small:
        return token.fontSize;
    case Ant::Size::Middle:
    default:
        return token.fontSize;
    }
}

int AntTabs::tabLength(const AntTabItem& item) const
{
    QFont f = font();
    f.setPixelSize(tabFontSize());
    const int text = QFontMetrics(f).horizontalAdvance(item.label);
    const int icon = item.iconText.isEmpty() ? 0 : 22;
    const int close = (m_tabsType == Ant::TabsType::EditableCard && item.closable) ? 26 : 0;
    if (m_tabsType == Ant::TabsType::Line)
    {
        return std::max(1, text + icon + close);
    }
    return text + icon + close + (tabPaddingX() + antTheme->tokens().lineWidth) * 2;
}

QColor AntTabs::tabTextColor(const AntTabItem& item, bool active, bool hovered) const
{
    const auto& token = antTheme->tokens();
    if (item.disabled)
    {
        return token.colorTextDisabled;
    }
    if (active)
    {
        return token.colorPrimary;
    }
    if (hovered)
    {
        return token.colorPrimaryHover;
    }
    return token.colorText;
}

QColor AntTabs::tabBackgroundColor(bool active, bool hovered) const
{
    const auto& token = antTheme->tokens();
    if (m_tabsType == Ant::TabsType::Line)
    {
        Q_UNUSED(active)
        Q_UNUSED(hovered)
        return Qt::transparent;
    }
    if (active)
    {
        return token.colorBgContainer;
    }
    return token.colorFillQuaternary;
}

QRectF AntTabs::targetIndicatorRect(int index) const
{
    if (m_tabsType != Ant::TabsType::Line || index < 0 || index >= m_tabs.size())
    {
        return {};
    }

    const auto layouts = tabLayouts();
    if (index >= layouts.size())
    {
        return {};
    }

    const QRect rect = layouts.at(index).tabRect;
    constexpr qreal thickness = 2.0;
    if (isHorizontal())
    {
        const qreal y = m_tabPlacement == Ant::TabsPlacement::Top
                            ? tabBarRect().bottom() - thickness + 1.0
                            : tabBarRect().top();
        return QRectF(rect.left(), y, rect.width(), thickness);
    }

    const qreal x = m_tabPlacement == Ant::TabsPlacement::Left
                        ? tabBarRect().right() - thickness + 1.0
                        : tabBarRect().left();
    return QRectF(x, rect.top(), thickness, rect.height());
}

void AntTabs::invalidateTabLayoutCache()
{
    ++m_tabLayoutRevision;
    if (m_tabLayoutRevision == 0)
    {
        m_tabLayoutRevision = 1;
    }
    m_tabLayoutCacheValid = false;
}

QRect AntTabs::tabDirtyRect(int index) const
{
    const auto layouts = tabLayouts();
    if (index < 0 || index >= layouts.size())
    {
        return {};
    }
    return layouts.at(index).tabRect.adjusted(-4, -4, 4, 4).intersected(rect());
}

QRect AntTabs::indicatorDirtyRect(const QRectF& indicator) const
{
    if (indicator.isNull())
    {
        return {};
    }
    return indicator.toAlignedRect().adjusted(-3, -3, 3, 3).intersected(rect());
}

void AntTabs::updateHoverRegion(int oldTab, int newTab, int oldClose, int newClose, bool addChanged)
{
    QRect dirty;
    const int indices[] = {oldTab, newTab, oldClose, newClose};
    for (int index : indices)
    {
        const QRect r = tabDirtyRect(index);
        if (!r.isNull())
        {
            dirty = dirty.isNull() ? r : dirty.united(r);
        }
    }
    if (addChanged)
    {
        const QRect add = addButtonRect().adjusted(-4, -4, 4, 4).intersected(rect());
        if (!add.isNull())
        {
            dirty = dirty.isNull() ? add : dirty.united(add);
        }
    }
    if (dirty.isNull())
    {
        return;
    }
    ++m_scopedUpdateCount;
    syncTabsPerfCounters();
    update(dirty);
}

void AntTabs::updateTabStateRegion(int oldIndex, int newIndex)
{
    QRect dirty;
    const QRect oldRect = tabDirtyRect(oldIndex);
    const QRect newRect = tabDirtyRect(newIndex);
    if (!oldRect.isNull())
    {
        dirty = oldRect;
    }
    if (!newRect.isNull())
    {
        dirty = dirty.isNull() ? newRect : dirty.united(newRect);
    }
    if (dirty.isNull())
    {
        return;
    }
    ++m_scopedUpdateCount;
    syncTabsPerfCounters();
    update(dirty);
}

void AntTabs::ensureVisible(int index)
{
    const auto layouts = tabLayouts();
    if (!m_maxScroll || index < 0 || index >= layouts.size())
        return;
    const auto& tab = layouts.at(index).tabRect;
    const bool horizontal = isHorizontal();
    const bool rtl = horizontal && isRightToLeft();
    const int offset = horizontal ? (rtl ? m_tabViewport.right() - tab.right() : tab.left() - m_tabViewport.left())
                                  : tab.top() - m_tabViewport.top();
    const int length = horizontal ? tab.width() : tab.height();
    const int span = horizontal ? m_tabViewport.width() : m_tabViewport.height();
    const int adjustment = offset < 0 || length > span ? offset : qMax(0, offset + length - span);
    const int next = qBound(0, m_scrollOffset + adjustment, m_maxScroll);
    if (next != m_scrollOffset)
    {
        m_scrollOffset = next;
        m_hoveredIndex = m_hoveredCloseIndex = -1;
        invalidateTabLayoutCache();
        update(tabBarRect());
    }
}

void AntTabs::syncOverflow()
{
    if (!isVisible())
        return;
    const auto layouts = tabLayouts();
    if (m_moreRect.isEmpty())
    {
        if (m_overflow)
        {
            m_overflow->setOpen(false);
            m_more->hide();
        }
        return;
    }
    if (!m_more)
    {
        m_more = new QWidget(this);
        m_more->setObjectName(QStringLiteral("ant-tabs-more"));
        m_more->setCursor(Qt::PointingHandCursor);
        m_overflow = new AntDropdown(this);
        m_overflow->hide();
        m_overflow->setTarget(m_more);
        m_overflow->setPlacement(Ant::Placement::BottomRight);
        connect(m_overflow, &AntDropdown::itemTriggered, this, [this](const QString& key) {
            activateTab(indexOfKey(key));
        }, Qt::QueuedConnection);
    }
    m_more->setGeometry(m_moreRect);
    m_more->show();
    m_more->raise();
    m_overflow->clearItems();
    for (int i = 0; i < layouts.size(); ++i)
    {
        if (!m_tabViewport.contains(layouts.at(i).tabRect))
        {
            const auto& item = m_tabs.at(i);
            m_overflow->addItem(item.key, item.label, item.iconText, item.disabled);
        }
    }
}

void AntTabs::syncIndicatorRect()
{
    ensureVisible(m_focusedKey.isEmpty() ? activeIndex() : indexOfKey(m_focusedKey));
    syncOverflow();
    const QRectF target = targetIndicatorRect(activeIndex());
    m_indicatorAnimation->stop();
    m_indicatorReady = !target.isNull();
    setIndicatorRect(target);
}

void AntTabs::animateIndicator(const QRectF& from, const QRectF& to)
{
    m_indicatorAnimation->stop();
    if (to.isNull())
    {
        m_indicatorReady = false;
        setIndicatorRect(QRectF());
        return;
    }

    if (!m_animated || !m_indicatorReady || from.isNull())
    {
        m_indicatorReady = true;
        setIndicatorRect(to);
        return;
    }

    m_indicatorAnimation->setStartValue(from);
    m_indicatorAnimation->setEndValue(to);
    m_indicatorAnimation->start();
}

void AntTabs::setActiveIndex(int index)
{
    if (index < 0 || index >= m_tabs.size() || m_tabs.at(index).disabled)
    {
        return;
    }
    const QString key = m_tabs.at(index).key;
    if (!m_focusedKey.isEmpty())
        m_focusedKey = key;
    ensureVisible(index);
    syncOverflow();
    if (m_activeKey == key)
    {
        syncIndicatorRect();
        return;
    }
    const int previousIndex = activeIndex();
    const QRectF previousIndicator = m_indicatorReady ? m_indicatorRect : targetIndicatorRect(activeIndex());
    m_activeKey = key;
    m_stack->setCurrentWidget(m_tabs.at(index).page);
    animateIndicator(previousIndicator, targetIndicatorRect(index));
    updateTabStateRegion(previousIndex, index);
    QPointer<AntTabs> guard(this);
    Q_EMIT activeKeyChanged(key);
    if (guard && activeIndex() == index)
        Q_EMIT currentChanged(index);
}

void AntTabs::updateStackGeometry()
{
    if (m_stack)
    {
        const QRect target = pageRect();
        if (m_stack->geometry() != target)
        {
            m_stack->setGeometry(target);
        }
    }
    updateGeometry();
}

void AntTabs::syncTabsPerfCounters() const
{
    auto* self = const_cast<AntTabs*>(this);
    self->setProperty("antTabsTabLayoutCacheHitCount", m_tabLayoutCacheHitCount);
    self->setProperty("antTabsTabLayoutBuildCount", m_tabLayoutBuildCount);
    self->setProperty("antTabsScopedUpdateCount", m_scopedUpdateCount);
}

void AntTabs::drawTab(QPainter& painter, const AntTabItem& item, const TabLayoutItem& layout, bool active, bool hovered) const
{
    const auto& token = antTheme->tokens();

    if (m_tabsType != Ant::TabsType::Line)
    {
        painter.setPen(QPen(token.colorBorderSecondary, token.lineWidth));
        painter.setBrush(tabBackgroundColor(active, hovered));
        painter.drawPath(layout.cardPath);
    }

    QFont textFont = painter.font();
    textFont.setPixelSize(tabFontSize());
    textFont.setWeight(QFont::Normal);
    painter.setFont(textFont);
    painter.setPen(tabTextColor(item, active, hovered));

    QRect textRect = layout.textRect;
    if (!item.iconText.isEmpty())
    {
        QRect icon(0, 0, tabFontSize(), tabFontSize());
        icon.moveCenter(layout.iconRect.center());
        if (!AntIconSvgRenderer::drawIcon(painter, item.iconText, icon, painter.pen().color()))
            painter.drawText(layout.iconRect, Qt::AlignCenter, item.iconText.left(2));
    }
    painter.drawText(textRect, Qt::AlignCenter | Qt::TextSingleLine, item.label);

    if (m_tabsType == Ant::TabsType::EditableCard && item.closable && !item.disabled)
    {
        const QRect close = layout.closeRect;
        painter.setPen(Qt::NoPen);
        const bool closeHovered = m_hoveredCloseIndex >= 0 && m_hoveredCloseIndex < m_tabs.size()
            && m_tabs.at(m_hoveredCloseIndex).key == item.key;
        painter.setBrush(closeHovered ? token.colorFillTertiary : Qt::transparent);
        painter.drawRoundedRect(close, token.borderRadiusSM, token.borderRadiusSM);
        QRect icon(0, 0, token.fontSizeSM, token.fontSizeSM);
        icon.moveCenter(close.center());
        const QColor color = closeHovered ? token.colorText : token.colorTextTertiary;
        if (AntIconSvgRenderer::drawIcon(painter, QStringLiteral("CloseOutlined"), icon, color))
            return;
        painter.setPen(QPen(color, 1.4, Qt::SolidLine, Qt::RoundCap));
        const QPoint c = close.center();
        painter.drawLine(QPoint(c.x() - 4, c.y() - 4), QPoint(c.x() + 4, c.y() + 4));
        painter.drawLine(QPoint(c.x() + 4, c.y() - 4), QPoint(c.x() - 4, c.y() + 4));
    }
}

void AntTabs::drawAddButton(QPainter& painter, const QRect& rect) const
{
    const auto& token = antTheme->tokens();
    painter.setPen(QPen(token.colorBorderSecondary, token.lineWidth));
    painter.setBrush(m_addHovered ? token.colorFillQuaternary : Qt::transparent);
    painter.drawRoundedRect(rect.adjusted(2, 4, -2, -4), token.borderRadiusLG, token.borderRadiusLG);
    painter.setPen(QPen(token.colorTextSecondary, 1.8, Qt::SolidLine, Qt::RoundCap));
    const QPoint c = rect.center();
    painter.drawLine(QPoint(c.x() - 5, c.y()), QPoint(c.x() + 5, c.y()));
    painter.drawLine(QPoint(c.x(), c.y() - 5), QPoint(c.x(), c.y() + 5));
}
