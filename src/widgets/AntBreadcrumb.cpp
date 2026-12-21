#include "AntBreadcrumb.h"
#include "AntDropdown.h"

#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

#include <algorithm>
#include <utility>

#include "../styles/AntBreadcrumbStyle.h"
#include "core/AntTheme.h"

AntBreadcrumb::AntBreadcrumb(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntBreadcrumbStyle>(this);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        updateBreadcrumbGeometry();
        update();
    });
    syncBreadcrumbPerfCounters();
}

QString AntBreadcrumb::separator() const { return m_separator; }

void AntBreadcrumb::setSeparator(const QString& separator)
{
    const QString next = separator.isEmpty() ? QStringLiteral("/") : separator;
    if (m_separator == next)
    {
        return;
    }
    m_separator = next;
    updateBreadcrumbGeometry();
    update();
    Q_EMIT separatorChanged(m_separator);
}

void AntBreadcrumb::addItem(const QString& title, const QString& href, const QString& iconText, bool disabled)
{
    AntBreadcrumbItem item;
    item.title = title;
    item.href = href;
    item.iconText = iconText;
    item.disabled = disabled;
    m_items.append(item);
    updateBreadcrumbGeometry();
    update();
}

void AntBreadcrumb::addSeparator(const QString& separator)
{
    AntBreadcrumbItem item;
    item.separatorOnly = true;
    item.separator = separator.isEmpty() ? m_separator : separator;
    m_items.append(item);
    updateBreadcrumbGeometry();
    update();
}

void AntBreadcrumb::clearItems()
{
    setItems({});
}

void AntBreadcrumb::setItems(const QVector<AntBreadcrumbItem>& items)
{
    for (const auto& dropdown : std::as_const(m_dropdowns))
    {
        if (!dropdown)
            continue;
        dropdown->disconnect(this);
        dropdown->setOpen(false);
        dropdown->hide();
        dropdown->deleteLater();
    }
    m_dropdowns.clear();
    m_items = items;
    for (int index = 0; index < m_items.size(); ++index)
    {
        auto& item = m_items[index];
        if (item.separatorOnly && item.separator.isEmpty())
            item.separator = m_separator;
        if (item.disabled || item.separatorOnly || item.menuItems.isEmpty())
            continue;
        auto* dropdown = new AntDropdown(this);
        dropdown->setItems(item.menuItems);
        // The controller itself acts as the transparent hover target for this route.
        dropdown->setAttribute(Qt::WA_TransparentForMouseEvents, false);
        dropdown->setTarget(dropdown);
        dropdown->setAccessibleName(item.title);
        dropdown->setCursor(Qt::PointingHandCursor);
        m_dropdowns.insert(index, dropdown);
        connect(dropdown, &AntDropdown::itemTriggered, this, [this, index](const QString& key) {
            Q_EMIT itemMenuTriggered(index, key);
        });
        connect(dropdown, &AntDropdown::openChanged, this, [this, index]() {
            update(itemDirtyRect(index));
        });
    }
    m_hoveredIndex = m_keyboardIndex = -1;
    updateBreadcrumbGeometry();
    update();
}

AntDropdown* AntBreadcrumb::itemDropdown(int index) const
{
    return m_dropdowns.value(index);
}

void AntBreadcrumb::positionDropdowns()
{
    if (m_dropdowns.isEmpty())
        return;
    ensureBreadcrumbLayoutCache();
    for (auto it = m_dropdowns.cbegin(); it != m_dropdowns.cend(); ++it)
    {
        if (it.value())
        {
            it.value()->setGeometry(m_cachedItemRects.at(it.key()));
            it.value()->show();
        }
    }
}

int AntBreadcrumb::count() const { return static_cast<int>(m_items.size()); }

AntBreadcrumbItem AntBreadcrumb::itemAt(int index) const
{
    if (index < 0 || index >= m_items.size())
    {
        return {};
    }
    return m_items.at(index);
}

QSize AntBreadcrumb::sizeHint() const
{
    const auto& token = antTheme->tokens();
    ensureBreadcrumbLayoutCache();
    return QSize(std::max(m_cachedTotalWidth, 160), qRound(token.fontSize * token.lineHeight));
}

QSize AntBreadcrumb::minimumSizeHint() const
{
    return QSize(120, sizeHint().height());
}

void AntBreadcrumb::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntBreadcrumb::mouseMoveEvent(QMouseEvent* event)
{
    const int index = itemIndexAt(event->pos());
    if (m_hoveredIndex != index)
    {
        setCursor(index < 0 ? Qt::ArrowCursor : Qt::PointingHandCursor);
        const QRect dirtyRect = itemDirtyRect(m_hoveredIndex).united(itemDirtyRect(index));
        m_hoveredIndex = index;
        if (dirtyRect.isValid())
        {
            ++m_hoverScopedUpdateCount;
            syncBreadcrumbPerfCounters();
            update(dirtyRect);
        }
        else
        {
            update();
        }
    }
    QWidget::mouseMoveEvent(event);
}

void AntBreadcrumb::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        const int index = itemIndexAt(event->pos());
        if (index >= 0)
        {
            const AntBreadcrumbItem item = m_items.at(index);
            m_keyboardIndex = index;
            event->accept();
            if (auto* dropdown = itemDropdown(index))
            {
                dropdown->setOpen(true);
                return;
            }
            Q_EMIT itemClicked(index, item.title, item.href);
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void AntBreadcrumb::keyPressEvent(QKeyEvent* event)
{
    const int key = event->key();
    const bool enter = key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space;
    auto* dropdown = itemDropdown(m_keyboardIndex);
    if (dropdown && dropdown->isOpen())
    {
        if (key == Qt::Key_Escape)
            return dropdown->setOpen(false);
        if (key == Qt::Key_Down || key == Qt::Key_Up || enter)
        {
            QKeyEvent forwarded(QEvent::KeyPress, enter ? Qt::Key_Return : key, event->modifiers());
            QCoreApplication::sendEvent(dropdown->menu(), &forwarded);
            return;
        }
    }
    if (key == Qt::Key_Left || key == Qt::Key_Right)
    {
        if (dropdown)
            dropdown->setOpen(false);
        const int step = key == Qt::Key_Right ? 1 : -1;
        int i = m_keyboardIndex < 0 && step < 0 ? count() : m_keyboardIndex;
        for (int n = 0; n < count(); ++n)
        {
            i = (i + step + count()) % count();
            if (isInteractive(i))
            {
                m_keyboardIndex = i;
                update();
                return;
            }
        }
    }
    if (dropdown && (key == Qt::Key_Down || enter))
    {
        dropdown->setOpen(true);
        QKeyEvent first(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
        QCoreApplication::sendEvent(dropdown->menu(), &first);
        return;
    }
    if (enter && isInteractive(m_keyboardIndex))
    {
        const auto item = itemAt(m_keyboardIndex);
        Q_EMIT itemClicked(m_keyboardIndex, item.title, item.href);
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntBreadcrumb::focusOutEvent(QFocusEvent* event)
{
    if (auto* dropdown = itemDropdown(m_keyboardIndex))
        dropdown->setOpen(false);
    m_keyboardIndex = -1;
    update();
    QWidget::focusOutEvent(event);
}

void AntBreadcrumb::leaveEvent(QEvent* event)
{
    if (m_hoveredIndex != -1)
    {
        const QRect dirtyRect = itemDirtyRect(m_hoveredIndex);
        m_hoveredIndex = -1;
        if (dirtyRect.isValid())
        {
            ++m_hoverScopedUpdateCount;
            syncBreadcrumbPerfCounters();
            update(dirtyRect);
        }
        else
        {
            update();
        }
    }
    QWidget::leaveEvent(event);
}

void AntBreadcrumb::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::FontChange ||
        event->type() == QEvent::ApplicationFontChange ||
        event->type() == QEvent::StyleChange)
    {
        updateBreadcrumbGeometry();
    }
    QWidget::changeEvent(event);
}

void AntBreadcrumb::resizeEvent(QResizeEvent* event)
{
    invalidateBreadcrumbLayoutCache();
    positionDropdowns();
    QWidget::resizeEvent(event);
}

QVector<QRect> AntBreadcrumb::itemRects() const
{
    ensureBreadcrumbLayoutCache();
    return m_cachedItemRects;
}

int AntBreadcrumb::itemIndexAt(const QPoint& pos) const
{
    ensureBreadcrumbLayoutCache();
    for (int i = 0; i < m_cachedItemRects.size(); ++i)
    {
        if (m_cachedItemRects.at(i).contains(pos))
        {
            return isInteractive(i) ? i : -1;
        }
    }
    return -1;
}

bool AntBreadcrumb::isInteractive(int index) const
{
    return index >= 0 && index < count() && !m_items.at(index).separatorOnly && !m_items.at(index).disabled
        && (itemDropdown(index) || !isLastRouteItem(index));
}

bool AntBreadcrumb::isLastRouteItem(int index) const
{
    for (int i = m_items.size() - 1; i >= 0; --i)
    {
        if (!m_items.at(i).separatorOnly)
        {
            return i == index;
        }
    }
    return false;
}

int AntBreadcrumb::itemWidth(const AntBreadcrumbItem& item) const
{
    const auto& token = antTheme->tokens();
    QFont f = font();
    f.setPixelSize(token.fontSize);
    if (item.separatorOnly)
    {
        return QFontMetrics(f).horizontalAdvance(item.separator.isEmpty() ? m_separator : item.separator) + token.marginXS * 2;
    }
    const int icon = !item.iconName.isEmpty() ? token.fontSize + (item.title.isEmpty() ? 0 : token.paddingXXS)
                                             : (item.iconText.isEmpty() ? 0 : 22);
    const int arrow = item.menuItems.isEmpty() ? 0 : token.fontSizeSM + token.paddingXXS;
    return QFontMetrics(f).horizontalAdvance(item.title) + icon + arrow;
}

QColor AntBreadcrumb::itemColor(const AntBreadcrumbItem& item, int index, bool hovered) const
{
    const auto& token = antTheme->tokens();
    if (item.disabled)
    {
        return token.colorTextDisabled;
    }
    if (isLastRouteItem(index))
    {
        return token.colorText;
    }
    return hovered ? token.colorText : token.colorTextTertiary;
}

void AntBreadcrumb::updateBreadcrumbGeometry()
{
    invalidateBreadcrumbLayoutCache();
    positionDropdowns();
    ++m_geometryUpdateCount;
    syncBreadcrumbPerfCounters();
    updateGeometry();
}

void AntBreadcrumb::invalidateBreadcrumbLayoutCache() const
{
    m_layoutCacheValid = false;
}

void AntBreadcrumb::ensureBreadcrumbLayoutCache() const
{
    const auto& token = antTheme->tokens();
    QFont f = font();
    f.setPixelSize(token.fontSize);
    const int h = height() > 0 ? height() : token.controlHeight;

    if (m_layoutCacheValid &&
        m_cachedHeight == h &&
        m_cachedFont == f &&
        m_cachedSeparator == m_separator &&
        m_cachedTokenFontSize == token.fontSize &&
        m_cachedPaddingXS == token.paddingXS &&
        m_cachedMarginXS == token.marginXS &&
        m_cachedItemRects.size() == m_items.size() &&
        m_cachedItemWidths.size() == m_items.size())
    {
        ++m_layoutCacheHitCount;
        syncBreadcrumbPerfCounters();
        return;
    }

    QFontMetrics fm(f);
    const int separatorWidth = fm.horizontalAdvance(m_separator) + token.marginXS * 2;
    int x = 0;

    m_cachedItemRects.clear();
    m_cachedItemWidths.clear();
    m_cachedItemRects.reserve(m_items.size());
    m_cachedItemWidths.reserve(m_items.size());

    for (int i = 0; i < m_items.size(); ++i)
    {
        const AntBreadcrumbItem& item = m_items.at(i);
        const int w = itemWidth(item);

        m_cachedItemWidths.append(w);
        m_cachedItemRects.append(QRect(x, 0, w, h));
        x += w;
        if (i < m_items.size() - 1 && !item.separatorOnly && !m_items.at(i + 1).separatorOnly)
        {
            x += separatorWidth;
        }
    }

    m_cachedTotalWidth = x;
    m_cachedHeight = h;
    m_cachedFont = f;
    m_cachedSeparator = m_separator;
    m_cachedTokenFontSize = token.fontSize;
    m_cachedPaddingXS = token.paddingXS;
    m_cachedMarginXS = token.marginXS;
    m_layoutCacheValid = true;
    ++m_layoutCacheMissCount;
    syncBreadcrumbPerfCounters();
}

QRect AntBreadcrumb::itemDirtyRect(int index) const
{
    if (index < 0)
    {
        return {};
    }
    ensureBreadcrumbLayoutCache();
    if (index >= m_cachedItemRects.size())
    {
        return {};
    }
    const auto& token = antTheme->tokens();
    return m_cachedItemRects.at(index).adjusted(-token.marginXS, 0, token.marginXS, 0).intersected(rect());
}

void AntBreadcrumb::syncBreadcrumbPerfCounters() const
{
    auto* self = const_cast<AntBreadcrumb*>(this);
    self->setProperty("antBreadcrumbLayoutCacheHitCount", m_layoutCacheHitCount);
    self->setProperty("antBreadcrumbLayoutCacheMissCount", m_layoutCacheMissCount);
    self->setProperty("antBreadcrumbHoverScopedUpdateCount", m_hoverScopedUpdateCount);
    self->setProperty("antBreadcrumbGeometryUpdateCount", m_geometryUpdateCount);
}
