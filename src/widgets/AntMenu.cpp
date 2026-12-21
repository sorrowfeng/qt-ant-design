#include "AntMenu.h"

#include <QActionEvent>
#include <QApplication>
#include <QEnterEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QScopedValueRollback>
#include <QStyleOption>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include <algorithm>
#include <utility>

#include "../styles/AntMenuStyle.h"
#include "AntIcon.h"
#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"
#include "styles/AntIconPainter.h"
#include "styles/AntPopupShadow_p.h"

namespace
{
constexpr int kSubMenuPopupShadowMargin = AntPopupShadow::Margin;
constexpr int kSubMenuPopupInnerPadding = 4;

QColor withAlpha(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

bool hasIcon(const AntMenuItem& item)
{
    return !item.iconName.isEmpty() || item.iconType != Ant::IconType::None || !item.iconText.isEmpty();
}

void drawMenuIcon(QPainter& painter, const AntMenuItem& item, const QRectF& rect, const QColor& color)
{
    if (!item.iconName.isEmpty())
    {
        const auto dpr = painter.device()->devicePixelRatioF();
        auto icon = AntIcon::renderPixmap(item.iconName, qRound(rect.width() * dpr), color);
        icon.setDevicePixelRatio(dpr);
        painter.drawPixmap(rect.topLeft(), icon);
        return;
    }
    if (item.iconType == Ant::IconType::None)
    {
        painter.drawText(rect.toRect(), Qt::AlignCenter, item.iconText.left(2));
        return;
    }

    const AntIcon::IconPaths paths = AntIcon::builtinPaths(item.iconType, Ant::IconTheme::Outlined);
    const QPainterPath primaryPath = AntIcon::transformPath(paths.primary, rect);
    const QPainterPath secondaryPath = paths.secondary.isEmpty() ? QPainterPath() : AntIcon::transformPath(paths.secondary, rect);

    painter.save();
    if (paths.useStroke)
    {
        painter.setPen(QPen(color, qMax<qreal>(1.4, rect.width() * 0.09), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(primaryPath);
        if (!secondaryPath.isEmpty())
        {
            painter.drawPath(secondaryPath);
        }
    }
    else
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        if (!secondaryPath.isEmpty())
        {
            painter.drawPath(secondaryPath);
        }
        painter.drawPath(primaryPath);
    }
    painter.restore();
}

QRect availableScreenGeometryFor(const QWidget* widget)
{
    if (widget)
    {
        if (QScreen* screen = widget->screen())
        {
            return screen->availableGeometry();
        }
    }
    if (QScreen* screen = QGuiApplication::primaryScreen())
    {
        return screen->availableGeometry();
    }
    return QRect(0, 0, 1280, 720);
}

QString normalizedActionText(const QString& text)
{
    QString result = text;
    result.remove(QLatin1Char('&'));
    return result;
}
} // namespace

class AntMenu::SubMenuPopup : public QFrame
{
public:
    explicit SubMenuPopup(AntMenu* owner)
        : QFrame(owner, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint),
          m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_ShowWithoutActivating, true);
        setMouseTracking(true);

        auto* layout = new QVBoxLayout(this);
        const int popupMargin = kSubMenuPopupShadowMargin + kSubMenuPopupInnerPadding;
        layout->setContentsMargins(popupMargin, popupMargin, popupMargin, popupMargin);
        layout->setSpacing(0);

        m_menu = new AntMenu(this);
        m_menu->setCompact(true);
        layout->addWidget(m_menu);

        connect(m_menu, &AntMenu::itemClicked, this, [this](const QString& key) {
            if (m_owner)
            {
                m_owner->handlePopupItemClicked(key);
            }
        });
    }

    void syncColors()
    {
        m_menu->setMenuTheme(m_owner->menuTheme());
        m_menu->setDarkItemColors(m_owner->darkItemColors());
    }

    void rebuild(const QString& parentKey)
    {
        if (!m_owner || !m_menu)
        {
            return;
        }

        m_menu->setMode(Ant::MenuMode::Vertical);
        syncColors();
        m_menu->setSelectable(m_owner->isSelectable());
        QVector<AntMenuItem> children;

        int maxTextWidth = 88;
        QFont textFont = m_menu->font();
        textFont.setPixelSize(antTheme->tokens().fontSize);
        const QFontMetrics fm(textFont);

        for (const AntMenuItem& item : std::as_const(m_owner->m_items))
        {
            if (item.parentKey != parentKey)
            {
                continue;
            }
            auto child = item;
            child.parentKey.clear();
            child.level = 0;
            // The owning menu dispatches the action after the popup closes.
            child.action.clear();
            children.append(child);
            maxTextWidth = qMax(maxTextWidth, fm.horizontalAdvance(item.label));
        }
        m_menu->setItems(children);
        m_menu->setSelectedKey(m_owner->selectedKey());

        const auto& token = antTheme->tokens();
        const int popupMenuWidth = qBound(128, maxTextWidth + token.paddingLG * 2 + 32, 260);
        m_menu->setFixedWidth(popupMenuWidth);
        m_menu->adjustSize();
        const int popupMargin = kSubMenuPopupShadowMargin + kSubMenuPopupInnerPadding;
        setFixedSize(popupMenuWidth + popupMargin * 2, m_menu->sizeHint().height() + popupMargin * 2);
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)
        QPainter painter(this);
        AntPopupShadow::drawSurface(painter, AntPopupShadow::panelRect(rect()));
    }

    void enterEvent(AntEnterEvent* event) override
    {
        if (m_owner)
        {
            m_owner->cancelSubMenuClose();
        }
        QFrame::enterEvent(event);
    }

    void leaveEvent(QEvent* event) override
    {
        if (m_owner)
        {
            m_owner->scheduleSubMenuClose();
        }
        QFrame::leaveEvent(event);
    }

    void hideEvent(QHideEvent* event) override
    {
        if (m_owner)
        {
            m_owner->handleSubMenuPopupHidden();
        }
        QFrame::hideEvent(event);
    }

private:
    AntMenu* m_owner = nullptr;
    AntMenu* m_menu = nullptr;
};

AntMenu::AntMenu(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntMenuStyle>(this);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_subMenuCloseTimer = new QTimer(this);
    m_subMenuCloseTimer->setSingleShot(true);
    connect(m_subMenuCloseTimer, &QTimer::timeout, this, &AntMenu::hideSubMenuPopup);
    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateVisibleItems();
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        update();
    });
    syncMenuPerfCounters();
}

AntMenu::~AntMenu()
{
    if (qApp)
    {
        qApp->removeEventFilter(this);
    }
    if (m_subMenuPopup)
    {
        delete m_subMenuPopup;
        m_subMenuPopup = nullptr;
    }
}

Ant::MenuMode AntMenu::mode() const { return m_mode; }

void AntMenu::setMode(Ant::MenuMode mode)
{
    if (m_mode == mode)
    {
        return;
    }
    m_mode = mode;
    m_hoveredIndex = -1;
    m_keyboardIndex = -1;
    hideSubMenuPopup();
    updateMenuGeometry();
    update();
    Q_EMIT modeChanged(m_mode);
}

Ant::MenuTheme AntMenu::menuTheme() const { return m_menuTheme; }

void AntMenu::setMenuTheme(Ant::MenuTheme theme)
{
    if (m_menuTheme == theme)
    {
        return;
    }
    m_menuTheme = theme;
    if (m_subMenuPopup)
        m_subMenuPopup->syncColors();
    update();
    Q_EMIT menuThemeChanged(m_menuTheme);
}

void AntMenu::setDarkItemColors(const DarkItemColors& colors)
{
    m_darkItemColors = colors;
    if (m_subMenuPopup)
        m_subMenuPopup->syncColors();
    if (m_menuTheme == Ant::MenuTheme::Dark)
        update();
}

bool AntMenu::isInlineCollapsed() const { return m_inlineCollapsed; }

void AntMenu::setInlineCollapsed(bool collapsed)
{
    if (m_inlineCollapsed == collapsed)
    {
        return;
    }
    m_inlineCollapsed = collapsed;
    updateMenuGeometry();
    update();
    Q_EMIT inlineCollapsedChanged(m_inlineCollapsed);
}

bool AntMenu::isSelectable() const { return m_selectable; }

void AntMenu::setSelectable(bool selectable)
{
    if (m_selectable == selectable)
    {
        return;
    }
    m_selectable = selectable;
    update();
    Q_EMIT selectableChanged(m_selectable);
}

bool AntMenu::isCompact() const { return m_compact; }

void AntMenu::setCompact(bool compact)
{
    if (m_compact == compact)
    {
        return;
    }
    m_compact = compact;
    updateMenuGeometry();
    update();
}

QString AntMenu::selectedKey() const { return m_selectedKey; }

void AntMenu::setSelectedKey(const QString& key)
{
    if (m_selectedKey == key)
    {
        return;
    }
    const QString previousKey = m_selectedKey;
    m_selectedKey = key;
    if (m_keyboardIndex >= 0 && m_items.at(m_keyboardIndex).key != key)
        setKeyboardIndex(-1);
    updateSelectionRegion(previousKey, m_selectedKey);
    Q_EMIT selectedKeyChanged(m_selectedKey);
}

QStringList AntMenu::openKeys() const { return m_openKeys; }

void AntMenu::setOpenKeys(const QStringList& keys)
{
    if (m_openKeys == keys)
    {
        return;
    }
    const QStringList previousKeys = m_openKeys;
    struct Transition
    {
        QString key;
        bool wasOpen = false;
        bool nowOpen = false;
        qreal progress = 0.0;
    };
    QVector<Transition> transitions;
    for (const AntMenuItem& item : std::as_const(m_items))
    {
        if (!item.subMenu)
        {
            continue;
        }
        const bool wasOpen = previousKeys.contains(item.key);
        const bool nowOpen = keys.contains(item.key);
        const qreal progress = m_subMenuProgress.contains(item.key)
            ? subMenuProgress(item.key)
            : (wasOpen ? 1.0 : 0.0);
        transitions.append({item.key, wasOpen, nowOpen, progress});
    }

    m_openKeys = keys;
    for (const Transition& transition : std::as_const(transitions))
    {
        m_subMenuProgress[transition.key] = transition.progress;
        if (transition.wasOpen != transition.nowOpen)
        {
            animateSubMenu(transition.key, transition.nowOpen);
        }
        else
        {
            m_subMenuProgress[transition.key] = transition.nowOpen ? 1.0 : 0.0;
        }
    }
    updateMenuGeometry();
    update();
    Q_EMIT openKeysChanged(m_openKeys);
}

int AntMenu::inlineIndent() const { return m_inlineIndent; }

void AntMenu::setExpandIconVisible(bool visible)
{
    if (m_expandIconVisible == visible)
        return;
    m_expandIconVisible = visible;
    update();
    Q_EMIT expandIconVisibleChanged(visible);
}

void AntMenu::setBordered(bool bordered)
{
    if (m_bordered == bordered)
        return;
    m_bordered = bordered;
    update();
    Q_EMIT borderedChanged(bordered);
}

void AntMenu::setInlineIndent(int indent)
{
    indent = std::max(8, indent);
    if (m_inlineIndent == indent)
    {
        return;
    }
    m_inlineIndent = indent;
    updateMenuGeometry();
    update();
    Q_EMIT inlineIndentChanged(m_inlineIndent);
}

bool AntMenu::eventFilter(QObject* watched, QEvent* event)
{
    Q_UNUSED(watched)
    if (m_subMenuPopup && m_subMenuPopup->isVisible())
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto* mouseEvent = static_cast<QMouseEvent*>(event);
            const QPoint globalPos = antEventGlobalPosition(mouseEvent);
            const QRect menuRect(mapToGlobal(QPoint(0, 0)), size());
            const bool insideMenu = menuRect.contains(globalPos);
            const bool insidePopup = AntPopupShadow::panelRect(m_subMenuPopup->geometry()).contains(globalPos);
            if (!insideMenu && !insidePopup)
            {
                hideSubMenuPopup();
            }
        }
        else if (event->type() == QEvent::KeyPress)
        {
            auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Escape)
            {
                hideSubMenuPopup();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntMenu::actionEvent(QActionEvent* event)
{
    QWidget::actionEvent(event);
    if (m_replacingItems || !event || !event->action())
    {
        return;
    }

    if (event->type() == QEvent::ActionAdded)
    {
        insertActionItem(event->action(), event->before());
    }
    else if (event->type() == QEvent::ActionRemoved)
    {
        removeActionItem(event->action());
    }
    else if (event->type() == QEvent::ActionChanged)
    {
        updateActionItem(event->action());
    }
    Q_EMIT actionItemsChanged();
}

void AntMenu::addItem(const QString& key,
                      const QString& label,
                      const QString& iconText,
                      const QString& extra,
                      bool disabled,
                      bool danger)
{
    AntMenuItem item;
    item.key = key;
    item.label = label;
    item.iconText = iconText;
    item.extra = extra;
    item.disabled = disabled;
    item.danger = danger;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::addItem(const QString& key,
                      const QString& label,
                      Ant::IconType iconType,
                      const QString& extra,
                      bool disabled,
                      bool danger)
{
    AntMenuItem item;
    item.key = key;
    item.label = label;
    item.iconType = iconType;
    item.extra = extra;
    item.disabled = disabled;
    item.danger = danger;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::addSubMenu(const QString& key, const QString& label, const QString& iconText, bool disabled)
{
    AntMenuItem item;
    item.key = key;
    item.label = label;
    item.iconText = iconText;
    item.disabled = disabled;
    item.subMenu = true;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::addSubMenu(const QString& key, const QString& label, Ant::IconType iconType, bool disabled)
{
    AntMenuItem item;
    item.key = key;
    item.label = label;
    item.iconType = iconType;
    item.disabled = disabled;
    item.subMenu = true;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::addSubItem(const QString& parentKey,
                         const QString& key,
                         const QString& label,
                         const QString& iconText,
                         const QString& extra,
                         bool disabled,
                         bool danger)
{
    AntMenuItem item;
    item.key = key;
    item.label = label;
    item.iconText = iconText;
    item.extra = extra;
    item.parentKey = parentKey;
    item.level = 1;
    item.disabled = disabled;
    item.danger = danger;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::addSubItem(const QString& parentKey,
                         const QString& key,
                         const QString& label,
                         Ant::IconType iconType,
                         const QString& extra,
                         bool disabled,
                         bool danger)
{
    AntMenuItem item;
    item.key = key;
    item.label = label;
    item.iconType = iconType;
    item.extra = extra;
    item.parentKey = parentKey;
    item.level = 1;
    item.disabled = disabled;
    item.danger = danger;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::addDivider()
{
    AntMenuItem item;
    item.divider = true;
    m_items.append(item);
    updateMenuGeometry();
    update();
}

void AntMenu::clearItems()
{
    setItems({});
}

void AntMenu::setItems(const QVector<AntMenuItem>& items)
{
    hideSubMenuPopup();
    for (auto* animation : std::as_const(m_subMenuAnimations))
    {
        if (animation)
        {
            animation->stop();
            animation->deleteLater();
        }
    }
    m_subMenuAnimations.clear();
    m_subMenuProgress.clear();
    {
        // QWidget emits synchronous action events. Replace the associated actions
        // without inserting a second row or invalidating geometry for each event.
        QScopedValueRollback<bool> replacing(m_replacingItems, true);
        const auto previousActions = actions();
        for (auto* action : previousActions)
            removeAction(action);
        m_actionOverrides.clear();
        m_items.clear();
        m_items.reserve(items.size());
        for (auto item : items)
        {
            if (!item.parentKey.isEmpty())
                item.level = qMax(1, item.level);
            if (auto* action = item.action.data())
            {
                if (m_actionOverrides.contains(action))
                    continue;
                m_actionOverrides.insert(action, item);
                addAction(action);
                item = itemFromAction(action);
            }
            m_items.append(item);
        }
    }

    const QString previousKey = m_selectedKey;
    const QStringList previousOpen = m_openKeys;
    const int selected = indexForKey(m_selectedKey);
    if (selected < 0 || m_items.at(selected).disabled || m_items.at(selected).divider)
        m_selectedKey.clear();
    m_openKeys.clear();
    for (const auto& key : previousOpen)
    {
        const int index = indexForKey(key);
        if (index >= 0 && m_items.at(index).subMenu && !m_items.at(index).disabled)
            m_openKeys.append(key);
    }
    m_hoveredIndex = m_keyboardIndex = m_pressedIndex = -1;
    updateMenuGeometry();
    update();
    QPointer<AntMenu> guard(this);
    if (previousKey != m_selectedKey)
        Q_EMIT selectedKeyChanged(m_selectedKey);
    if (guard && previousOpen != m_openKeys)
        Q_EMIT openKeysChanged(m_openKeys);
}

int AntMenu::itemCount() const
{
    return m_items.size();
}

AntMenuItem AntMenu::itemAt(int index) const
{
    if (index < 0 || index >= m_items.size())
    {
        return {};
    }
    return m_items.at(index);
}

QSize AntMenu::sizeHint() const
{
    const auto& token = antTheme->tokens();
    if (m_mode == Ant::MenuMode::Horizontal)
    {
        int width = 0;
        for (const auto& item : m_items)
        {
            if (item.parentKey.isEmpty() && !item.divider)
            {
                width += horizontalItemWidth(item);
            }
        }
        return QSize(std::max(width, 240), itemHeight());
    }

    const int width = m_inlineCollapsed ? 80 : (m_compact ? 120 : 240);
    const int verticalPadding = m_compact ? 0 : token.paddingXXS;
    const auto visible = visibleItems();
    int contentHeight = verticalPadding;
    if (!visible.isEmpty())
    {
        contentHeight = visible.last().rect.bottom() + 1 + verticalPadding;
    }
    return QSize(width, std::max(itemHeight(), contentHeight));
}

QSize AntMenu::minimumSizeHint() const
{
    return QSize(m_inlineCollapsed ? 64 : 160, itemHeight());
}

void AntMenu::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    const auto& token = antTheme->tokens();
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    QStyleOption option;
    option.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);

    // Items
    const auto visible = visibleItems();
    for (int i = 0; i < visible.count(); ++i)
    {
        const int itemIdx = visible.at(i).index;
        const AntMenuItem& item = m_items.at(itemIdx);
        const QRect r = visible.at(i).rect;
        if (item.divider)
        {
            painter.setPen(QPen(token.colorSplit, token.lineWidth));
            const int y = r.center().y();
            painter.drawLine(r.left() + token.paddingSM, y, r.right() - token.paddingSM, y);
            continue;
        }
        const bool selected = isItemSelected(item);
        const bool hovered = itemIdx == (m_keyboardIndex >= 0 ? m_keyboardIndex : m_hoveredIndex)
            || (item.subMenu && item.key == m_popupParentKey);
        const bool pressed = itemIdx == m_pressedIndex;
        drawItem(painter, item, r, selected, hovered, pressed);
    }
}

void AntMenu::mouseMoveEvent(QMouseEvent* event)
{
    setKeyboardIndex(-1);
    const int index = itemAt(event->pos());
    if (m_hoveredIndex != index)
    {
        const int previous = m_hoveredIndex;
        m_hoveredIndex = index;
        setCursor(index >= 0 && !m_items.at(index).disabled && !m_items.at(index).divider
                      ? Qt::PointingHandCursor : Qt::ArrowCursor);
        updateItemStateRegion(previous, m_hoveredIndex);
    }
    if (isPopupMode() && index >= 0 && index < m_items.size() && m_items.at(index).subMenu && !m_items.at(index).disabled)
    {
        showSubMenuPopup(index);
    }
    else if (isPopupMode() && index >= 0)
    {
        scheduleSubMenuClose();
    }
    QWidget::mouseMoveEvent(event);
}

void AntMenu::mousePressEvent(QMouseEvent* event)
{
    setKeyboardIndex(-1);
    if (event->button() == Qt::LeftButton)
    {
        const int index = itemAt(event->pos());
        if (index >= 0)
        {
            const int previous = m_pressedIndex;
            m_pressedIndex = index;
            updateItemStateRegion(previous, m_pressedIndex);
            activateItem(index);
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void AntMenu::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_pressedIndex != -1)
    {
        const int previous = m_pressedIndex;
        m_pressedIndex = -1;
        updateItemStateRegion(previous, m_pressedIndex);
    }
    QWidget::mouseReleaseEvent(event);
}

void AntMenu::leaveEvent(QEvent* event)
{
    if (m_hoveredIndex != -1)
    {
        const int previous = m_hoveredIndex;
        m_hoveredIndex = -1;
        updateItemStateRegion(previous, m_hoveredIndex);
    }
    if (isPopupMode())
    {
        scheduleSubMenuClose();
    }
    QWidget::leaveEvent(event);
}

void AntMenu::keyPressEvent(QKeyEvent* event)
{
    const int key = event->key();
    if (!isPopupMode() && (key == Qt::Key_Left || key == Qt::Key_Right))
    {
        const int current = m_keyboardIndex >= 0 ? m_keyboardIndex : indexForKey(m_selectedKey);
        if (current >= 0)
        {
            const auto item = m_items.at(current);
            if (key == Qt::Key_Left && !item.parentKey.isEmpty())
            {
                setKeyboardIndex(indexForKey(item.parentKey));
                return;
            }
            if (item.subMenu && !item.disabled && isOpen(item.key) != (key == Qt::Key_Right))
            {
                setKeyboardIndex(current);
                toggleOpen(item.key);
                return;
            }
        }
    }
    const bool forward = key == Qt::Key_Down || key == Qt::Key_Right;
    if (forward || key == Qt::Key_Up || key == Qt::Key_Left)
    {
        const int next = nextSelectableVisibleIndex(navigationStartRow(), forward ? 1 : -1);
        if (next >= 0)
        {
            setKeyboardIndex(next);
            event->accept();
            return;
        }
    }
    if ((key == Qt::Key_Return || key == Qt::Key_Enter)
        && m_keyboardIndex >= 0 && itemRect(m_keyboardIndex).isValid())
    {
        event->accept();
        if (!event->isAutoRepeat())
            activateItem(m_keyboardIndex);
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntMenu::focusOutEvent(QFocusEvent* event)
{
    setKeyboardIndex(-1);
    QWidget::focusOutEvent(event);
}

void AntMenu::changeEvent(QEvent* event)
{
    if (event && (event->type() == QEvent::FontChange ||
                  event->type() == QEvent::ApplicationFontChange ||
                  event->type() == QEvent::StyleChange ||
                  event->type() == QEvent::LayoutDirectionChange))
    {
        invalidateVisibleItems();
        updateGeometry();
    }
    QWidget::changeEvent(event);
}

QList<AntMenu::VisibleItem> AntMenu::visibleItems() const
{
    const QSize cacheSize(width(), height());
    if (m_visibleItemsCacheValid &&
        m_visibleItemsCacheRevision == m_visibleItemsRevision &&
        m_visibleItemsCacheSize == cacheSize)
    {
        ++m_visibleItemsCacheHitCount;
        syncMenuPerfCounters();
        return m_cachedVisibleItems;
    }

    const auto& token = antTheme->tokens();
    QList<VisibleItem> visible;
    if (m_mode == Ant::MenuMode::Horizontal)
    {
        int x = 0;
        const int h = height() > 0 ? height() : itemHeight();
        for (int i = 0; i < m_items.size(); ++i)
        {
            const AntMenuItem& item = m_items.at(i);
            if (!item.parentKey.isEmpty() || item.divider)
            {
                continue;
            }
            const int w = horizontalItemWidth(item);
            visible.append({i, QRect(x, 0, w, h)});
            x += w;
        }
        m_cachedVisibleItems = visible;
        m_visibleItemsCacheSize = cacheSize;
        m_visibleItemsCacheRevision = m_visibleItemsRevision;
        m_visibleItemsCacheValid = true;
        ++m_visibleItemsBuildCount;
        syncMenuPerfCounters();
        return visible;
    }

    int y = m_compact ? 0 : token.paddingXXS;
    bool previousChild = false;
    const int w = width() > 0 ? width() : (m_inlineCollapsed ? 80 : (m_compact ? 120 : 240));
    for (int i = 0; i < m_items.size(); ++i)
    {
        const AntMenuItem& item = m_items.at(i);
        const bool childItem = !item.parentKey.isEmpty();
        if (childItem && (!isSubMenuVisible(item.parentKey) || m_inlineCollapsed))
        {
            continue;
        }
        const int baseHeight = item.divider ? (m_compact ? 8 : 12) : itemHeight();
        const qreal progress = childItem ? subMenuProgress(item.parentKey) : 1.0;
        const int h = qMax(1, qRound(baseHeight * progress));
        if (!m_compact && !visible.isEmpty())
        {
            // Each sub-menu starts and ends a separate list with its own item margin.
            const int gap = previousChild != childItem ? 2 * token.paddingXXS : token.paddingXXS;
            y += qRound(gap * progress);
        }
        visible.append({i, QRect(0, y, w, h)});
        y += h;
        previousChild = childItem;
    }
    m_cachedVisibleItems = visible;
    m_visibleItemsCacheSize = cacheSize;
    m_visibleItemsCacheRevision = m_visibleItemsRevision;
    m_visibleItemsCacheValid = true;
    ++m_visibleItemsBuildCount;
    syncMenuPerfCounters();
    return visible;
}

QRect AntMenu::itemRect(int itemIndex) const
{
    for (const auto& visible : visibleItems())
    {
        if (visible.index == itemIndex)
        {
            return visible.rect;
        }
    }
    return {};
}

int AntMenu::itemAt(const QPoint& pos) const
{
    for (const auto& visible : visibleItems())
    {
        if (visible.rect.contains(pos))
        {
            const AntMenuItem& item = m_items.at(visible.index);
            return item.divider ? -1 : visible.index;
        }
    }
    return -1;
}

void AntMenu::setKeyboardIndex(int index)
{
    if (m_keyboardIndex == index)
        return;
    const int previous = m_keyboardIndex >= 0 ? m_keyboardIndex : m_hoveredIndex;
    m_keyboardIndex = index;
    updateItemStateRegion(previous, index >= 0 ? index : m_hoveredIndex);
}

int AntMenu::navigationStartRow() const
{
    const auto items = visibleItems();
    for (int i = 0; i < items.count(); ++i)
    {
        const int index = items.at(i).index;
        if (m_keyboardIndex >= 0 ? index == m_keyboardIndex
                                 : !m_selectedKey.isEmpty() && m_items.at(index).key == m_selectedKey)
        {
            return i;
        }
    }
    return -1;
}

int AntMenu::nextSelectableVisibleIndex(int from, int direction) const
{
    const auto items = visibleItems();
    if (items.isEmpty())
    {
        return -1;
    }
    int index = from < 0 ? (direction > 0 ? -1 : items.count()) : from;
    for (int step = 0; step < items.count(); ++step)
    {
        index = (index + direction + items.count()) % items.count();
        const AntMenuItem& item = m_items.at(items.at(index).index);
        if (!item.disabled && !item.divider && (!item.subMenu || !isPopupMode()))
        {
            return items.at(index).index;
        }
    }
    return -1;
}

int AntMenu::indexForKey(const QString& key) const
{
    if (key.isEmpty())
    {
        return -1;
    }
    for (int i = 0; i < m_items.size(); ++i)
    {
        if (m_items.at(i).key == key)
        {
            return i;
        }
    }
    return -1;
}

bool AntMenu::isOpen(const QString& key) const
{
    return m_openKeys.contains(key);
}

bool AntMenu::isPopupMode() const
{
    return m_mode == Ant::MenuMode::Horizontal || m_mode == Ant::MenuMode::Vertical || m_inlineCollapsed;
}

bool AntMenu::isItemSelected(const AntMenuItem& item) const
{
    if (item.key == m_selectedKey)
    {
        return true;
    }
    if (item.subMenu)
    {
        for (const AntMenuItem& child : std::as_const(m_items))
        {
            if (child.parentKey == item.key && child.key == m_selectedKey)
            {
                return true;
            }
        }
    }
    return false;
}

bool AntMenu::isSubMenuVisible(const QString& key) const
{
    return isOpen(key) || subMenuProgress(key) > 0.01;
}

qreal AntMenu::subMenuProgress(const QString& key) const
{
    if (m_subMenuProgress.contains(key))
    {
        return qBound<qreal>(0.0, m_subMenuProgress.value(key), 1.0);
    }
    return isOpen(key) ? 1.0 : 0.0;
}

bool AntMenu::selectionAffectsItem(const AntMenuItem& item, const QString& oldKey, const QString& newKey) const
{
    if (item.key == oldKey || item.key == newKey)
    {
        return true;
    }
    if (!item.subMenu)
    {
        return false;
    }
    for (const AntMenuItem& child : std::as_const(m_items))
    {
        if (child.parentKey == item.key && (child.key == oldKey || child.key == newKey))
        {
            return true;
        }
    }
    return false;
}

QRect AntMenu::itemDirtyRect(int itemIndex) const
{
    const QRect r = itemRect(itemIndex);
    if (r.isNull())
    {
        return {};
    }
    return r.adjusted(-2, -2, 2, 2).intersected(rect());
}

void AntMenu::updateItemStateRegion(int oldIndex, int newIndex)
{
    QRect dirty;
    const QRect oldRect = itemDirtyRect(oldIndex);
    const QRect newRect = itemDirtyRect(newIndex);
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
    ++m_scopedItemUpdateCount;
    syncMenuPerfCounters();
    update(dirty);
}

void AntMenu::updateSelectionRegion(const QString& oldKey, const QString& newKey)
{
    QRect dirty;
    for (const VisibleItem& visible : visibleItems())
    {
        if (!selectionAffectsItem(m_items.at(visible.index), oldKey, newKey))
        {
            continue;
        }
        const QRect r = visible.rect.adjusted(-2, -2, 2, 2).intersected(rect());
        if (!r.isNull())
        {
            dirty = dirty.isNull() ? r : dirty.united(r);
        }
    }
    if (dirty.isNull())
    {
        return;
    }
    ++m_scopedItemUpdateCount;
    syncMenuPerfCounters();
    update(dirty);
}

void AntMenu::invalidateVisibleItems()
{
    ++m_visibleItemsRevision;
    if (m_visibleItemsRevision == 0)
    {
        m_visibleItemsRevision = 1;
    }
    m_visibleItemsCacheValid = false;
}

void AntMenu::syncMenuPerfCounters() const
{
    auto* self = const_cast<AntMenu*>(this);
    self->setProperty("antMenuVisibleLayoutCacheHitCount", m_visibleItemsCacheHitCount);
    self->setProperty("antMenuVisibleLayoutBuildCount", m_visibleItemsBuildCount);
    self->setProperty("antMenuScopedItemUpdateCount", m_scopedItemUpdateCount);
}

void AntMenu::toggleOpen(const QString& key)
{
    QStringList keys = m_openKeys;
    if (keys.contains(key))
    {
        keys.removeAll(key);
    }
    else
    {
        keys.append(key);
    }
    setOpenKeys(keys);
}

void AntMenu::insertActionItem(QAction* action, QAction* before)
{
    if (!action)
    {
        return;
    }
    for (const auto& item : std::as_const(m_items))
    {
        if (item.action == action)
        {
            updateActionItem(action);
            return;
        }
    }

    const AntMenuItem item = itemFromAction(action);
    int insertIndex = m_items.size();
    if (before)
    {
        for (int i = 0; i < m_items.size(); ++i)
        {
            if (m_items.at(i).action == before)
            {
                insertIndex = i;
                break;
            }
        }
    }
    m_items.insert(insertIndex, item);
    if (m_keyboardIndex >= insertIndex)
        ++m_keyboardIndex;
    updateMenuGeometry();
    update();
}

void AntMenu::removeActionItem(QAction* action)
{
    if (!action)
    {
        return;
    }
    m_actionOverrides.remove(action);
    for (int i = m_items.size() - 1; i >= 0; --i)
    {
        if (m_items.at(i).action == action)
        {
            const QString key = m_items.at(i).key;
            if (m_selectedKey == key)
            {
                setSelectedKey(QString());
            }
            m_items.removeAt(i);
            if (m_keyboardIndex == i)
                m_keyboardIndex = -1;
            else if (m_keyboardIndex > i)
                --m_keyboardIndex;
            m_openKeys.removeAll(key);
            m_subMenuProgress.remove(key);
        }
    }
    updateMenuGeometry();
    update();
}

void AntMenu::updateActionItem(QAction* action)
{
    if (!action)
    {
        return;
    }
    for (int i = 0; i < m_items.size(); ++i)
    {
        if (m_items.at(i).action != action)
        {
            continue;
        }
        const QString previousKey = m_items.at(i).key;
        const AntMenuItem previousItem = m_items.at(i);
        const AntMenuItem updatedItem = itemFromAction(action);
        const bool sameItem = previousItem.key == updatedItem.key &&
                              previousItem.label == updatedItem.label &&
                              previousItem.iconText == updatedItem.iconText &&
                              previousItem.iconType == updatedItem.iconType &&
                              previousItem.extra == updatedItem.extra &&
                              previousItem.parentKey == updatedItem.parentKey &&
                              previousItem.level == updatedItem.level &&
                              previousItem.disabled == updatedItem.disabled &&
                              previousItem.danger == updatedItem.danger &&
                              previousItem.divider == updatedItem.divider &&
                              previousItem.subMenu == updatedItem.subMenu;
        if (sameItem)
        {
            return;
        }
        const bool geometryDirty = previousItem.label != updatedItem.label ||
                                   previousItem.iconText != updatedItem.iconText ||
                                   previousItem.iconType != updatedItem.iconType ||
                                   previousItem.extra != updatedItem.extra ||
                                   previousItem.parentKey != updatedItem.parentKey ||
                                   previousItem.level != updatedItem.level ||
                                   previousItem.divider != updatedItem.divider ||
                                   previousItem.subMenu != updatedItem.subMenu;
        m_items[i] = updatedItem;
        if (m_selectedKey == previousKey)
        {
            m_selectedKey = m_items.at(i).key;
        }
        for (QString& key : m_openKeys)
        {
            if (key == previousKey)
            {
                key = m_items.at(i).key;
            }
        }
        if (geometryDirty)
        {
            updateMenuGeometry();
            update();
        }
        else
        {
            updateItemStateRegion(i, i);
        }
        return;
    }
}

AntMenuItem AntMenu::itemFromAction(QAction* action) const
{
    AntMenuItem item;
    if (!action)
    {
        return item;
    }
    item = m_actionOverrides.value(action);
    if (item.key.isEmpty())
        item.key = keyForAction(action);
    if (item.label.isEmpty())
        item.label = normalizedActionText(action->text());
    if (item.extra.isEmpty())
        item.extra = action->shortcut().toString(QKeySequence::NativeText);
    item.disabled = item.disabled || !action->isEnabled();
    item.divider = item.divider || action->isSeparator();
    item.action = action;
    return item;
}

QString AntMenu::keyForAction(QAction* action) const
{
    if (!action)
    {
        return QString();
    }
    const QString dataKey = action->data().toString();
    if (!dataKey.isEmpty())
    {
        return dataKey;
    }
    if (!action->objectName().isEmpty())
    {
        return action->objectName();
    }
    const QString textKey = normalizedActionText(action->text()).trimmed();
    if (!textKey.isEmpty())
    {
        return textKey;
    }
    return QStringLiteral("action_%1").arg(reinterpret_cast<quintptr>(action));
}

void AntMenu::animateSubMenu(const QString& key, bool open)
{
    stopSubMenuAnimation(key);

    const qreal start = subMenuProgress(key);
    const qreal end = open ? 1.0 : 0.0;
    if (!isVisible() || qAbs(start - end) < 0.001)
    {
        m_subMenuProgress[key] = end;
        updateMenuGeometry();
        update();
        return;
    }

    auto* animation = new QVariantAnimation(this);
    animation->setDuration(180);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    animation->setStartValue(start);
    animation->setEndValue(end);
    m_subMenuAnimations.insert(key, animation);
    connect(animation, &QVariantAnimation::valueChanged, this, [this, key](const QVariant& value) {
        m_subMenuProgress[key] = value.toReal();
        updateMenuGeometry();
        update();
    });
    connect(animation, &QVariantAnimation::finished, this, [this, key, animation, end]() {
        if (m_subMenuAnimations.value(key) == animation)
        {
            m_subMenuAnimations.remove(key);
            m_subMenuProgress[key] = end;
            updateMenuGeometry();
            update();
        }
        animation->deleteLater();
    });
    animation->start();
}

void AntMenu::stopSubMenuAnimation(const QString& key)
{
    if (auto* animation = m_subMenuAnimations.take(key))
    {
        animation->stop();
        animation->deleteLater();
    }
}

void AntMenu::ensureSubMenuPopup()
{
    if (m_subMenuPopup)
    {
        return;
    }
    m_subMenuPopup = new SubMenuPopup(this);
}

void AntMenu::showSubMenuPopup(int itemIndex)
{
    if (!isPopupMode() || itemIndex < 0 || itemIndex >= m_items.size())
    {
        return;
    }
    const AntMenuItem& item = m_items.at(itemIndex);
    if (!item.subMenu || item.disabled)
    {
        return;
    }

    cancelSubMenuClose();
    if (m_subMenuPopup && m_subMenuPopup->isVisible() && m_popupParentKey == item.key)
    {
        return;
    }

    ensureSubMenuPopup();
    m_subMenuPopup->rebuild(item.key);
    const QRect geometry = popupGeometryForItem(itemIndex, m_subMenuPopup->sizeHint().expandedTo(m_subMenuPopup->size()));
    m_subMenuPopup->setGeometry(geometry);
    const int previousPopupIndex = indexForKey(m_popupParentKey);
    m_popupParentKey = item.key;
    AntPopupMotion::show(m_subMenuPopup, m_mode == Ant::MenuMode::Horizontal
                                          ? AntPopupMotion::Placement::Bottom
                                          : AntPopupMotion::Placement::Right);
    if (qApp)
    {
        qApp->installEventFilter(this);
    }
    updateItemStateRegion(previousPopupIndex, itemIndex);
}

void AntMenu::hideSubMenuPopup()
{
    cancelSubMenuClose();
    if (qApp)
    {
        qApp->removeEventFilter(this);
    }
    if (m_subMenuPopup && m_subMenuPopup->isVisible())
    {
        AntPopupMotion::hide(m_subMenuPopup, m_mode == Ant::MenuMode::Horizontal
                                             ? AntPopupMotion::Placement::Bottom
                                             : AntPopupMotion::Placement::Right);
    }
    if (!m_popupParentKey.isEmpty())
    {
        const int previousPopupIndex = indexForKey(m_popupParentKey);
        m_popupParentKey.clear();
        updateItemStateRegion(previousPopupIndex, -1);
    }
}

void AntMenu::scheduleSubMenuClose()
{
    if (m_subMenuCloseTimer && m_subMenuPopup && m_subMenuPopup->isVisible())
    {
        m_subMenuCloseTimer->start(140);
    }
}

void AntMenu::cancelSubMenuClose()
{
    if (m_subMenuCloseTimer)
    {
        m_subMenuCloseTimer->stop();
    }
}

void AntMenu::handlePopupItemClicked(const QString& key)
{
    Q_EMIT itemClicked(key);
    if (m_selectable)
    {
        setSelectedKey(key);
        Q_EMIT itemSelected(key);
    }
    hideSubMenuPopup();
}

void AntMenu::handleSubMenuPopupHidden()
{
    if (qApp)
    {
        qApp->removeEventFilter(this);
    }
    if (!m_popupParentKey.isEmpty())
    {
        const int previousPopupIndex = indexForKey(m_popupParentKey);
        m_popupParentKey.clear();
        updateItemStateRegion(previousPopupIndex, -1);
    }
}

QRect AntMenu::popupGeometryForItem(int itemIndex, const QSize& popupSize) const
{
    const QRect localItemRect = itemRect(itemIndex);
    const QRect globalItemRect(mapToGlobal(localItemRect.topLeft()), localItemRect.size());
    QRect geometry;
    if (m_mode == Ant::MenuMode::Horizontal)
    {
        geometry = QRect(globalItemRect.left() - kSubMenuPopupShadowMargin,
                         globalItemRect.bottom() + 4 - kSubMenuPopupShadowMargin,
                         popupSize.width(),
                         popupSize.height());
    }
    else
    {
        geometry = QRect(globalItemRect.right() + 4 - kSubMenuPopupShadowMargin,
                         globalItemRect.top() - kSubMenuPopupShadowMargin,
                         popupSize.width(),
                         popupSize.height());
    }

    const QRect screenRect = availableScreenGeometryFor(this);
    return AntPopupShadow::fitToScreen(geometry, screenRect);
}

void AntMenu::activateItem(int itemIndex)
{
    if (itemIndex < 0 || itemIndex >= m_items.size())
    {
        return;
    }
    // A click handler can synchronously replace the entire item array.
    const AntMenuItem item = m_items.at(itemIndex);
    QPointer<AntMenu> guard(this);
    const auto stillCurrent = [&]() {
        return guard && itemIndex < m_items.size() && m_items.at(itemIndex).key == item.key &&
               m_items.at(itemIndex).action == item.action && !m_items.at(itemIndex).disabled;
    };
    if (item.disabled || item.divider)
    {
        return;
    }

    if (item.subMenu)
    {
        if (isPopupMode())
        {
            showSubMenuPopup(itemIndex);
        }
        else
        {
            toggleOpen(item.key);
        }
        if (stillCurrent())
            Q_EMIT itemClicked(item.key);
        return;
    }

    Q_EMIT itemClicked(item.key);
    if (stillCurrent() && m_selectable)
    {
        setSelectedKey(item.key);
        if (stillCurrent())
            Q_EMIT itemSelected(item.key);
    }
    if (stillCurrent() && item.action)
        item.action->trigger();
}

int AntMenu::itemHeight() const
{
    if (m_mode == Ant::MenuMode::Horizontal)
    {
        return qRound(antTheme->tokens().controlHeightLG * 1.15);
    }
    return m_compact ? antTheme->tokens().controlHeight : antTheme->tokens().controlHeightLG;
}

int AntMenu::horizontalItemWidth(const AntMenuItem& item) const
{
    const auto& token = antTheme->tokens();
    QFont f = font();
    f.setPixelSize(token.fontSize);
    const int textWidth = QFontMetrics(f).horizontalAdvance(item.label);
    const int iconWidth = hasIcon(item) ? token.fontSize + 10 : 0;
    return textWidth + iconWidth + token.padding * 2;
}

QRect AntMenu::itemContentRect(const QRect& rect, const AntMenuItem& item) const
{
    const auto& token = antTheme->tokens();
    if (m_mode == Ant::MenuMode::Horizontal)
    {
        return rect.adjusted(token.padding, 0, -token.padding, 0);
    }
    if (m_compact)
        return rect;
    return rect.adjusted(token.paddingXXS, 0, -token.paddingXXS, 0);
}

QColor AntMenu::itemTextColor(const AntMenuItem& item, bool selected, bool hovered) const
{
    const auto& token = antTheme->tokens();
    if (m_menuTheme == Ant::MenuTheme::Dark)
    {
        if (item.disabled)
        {
            return withAlpha(Qt::white, 64);
        }
        if (selected)
        {
            return token.colorTextLightSolid;
        }
        if (item.danger)
        {
            return hovered ? token.colorErrorHover : token.colorError;
        }
        if (hovered)
            return token.colorTextLightSolid;
        return m_darkItemColors.text.isValid() ? m_darkItemColors.text : withAlpha(Qt::white, 166);
    }

    if (item.disabled)
    {
        return token.colorTextDisabled;
    }
    if (item.danger)
    {
        return selected ? token.colorError : (hovered ? token.colorErrorHover : token.colorError);
    }
    if (selected || (hovered && m_mode == Ant::MenuMode::Horizontal))
    {
        return token.colorPrimary;
    }
    return token.colorText;
}

QColor AntMenu::itemBackgroundColor(const AntMenuItem& item, bool selected, bool hovered, bool pressed) const
{
    const auto& token = antTheme->tokens();
    if (item.disabled)
    {
        return Qt::transparent;
    }
    if (m_menuTheme == Ant::MenuTheme::Dark)
    {
        if (selected)
        {
            if (item.danger)
                return token.colorError;
            return m_darkItemColors.selectedBackground.isValid()
                ? m_darkItemColors.selectedBackground : token.colorPrimary;
        }
        if (hovered || pressed)
        {
            if (m_darkItemColors.hoverBackground.isValid())
                return m_darkItemColors.hoverBackground;
            if (m_mode != Ant::MenuMode::Horizontal)
                return token.colorBgMenuDarkItemHover;
        }
        return Qt::transparent;
    }
    if (m_mode == Ant::MenuMode::Horizontal)
        return Qt::transparent;
    if (selected)
    {
        return item.danger ? token.colorErrorBg : token.colorPrimaryBg;
    }
    if (pressed)
    {
        return item.danger ? token.colorErrorBg : token.colorPrimaryBg;
    }
    return hovered ? token.colorFillTertiary : Qt::transparent;
}

void AntMenu::drawItem(QPainter& painter, const AntMenuItem& item, const QRect& rect, bool selected, bool hovered, bool pressed) const
{
    const auto& token = antTheme->tokens();
    const QRect content = itemContentRect(rect, item);
    const bool inlineMode = m_mode == Ant::MenuMode::Inline && !m_compact;
    const QColor bg = itemBackgroundColor(item, selected && !(inlineMode && item.subMenu), hovered, pressed);
    painter.setPen(Qt::NoPen);
    painter.setBrush(bg);

    QRectF bgRect = content;
    if (m_mode == Ant::MenuMode::Horizontal)
    {
        bgRect.adjust(4, 7, -4, -7);
    }
    const int radius = m_compact ? token.borderRadiusSM : token.borderRadiusLG;
    painter.drawRoundedRect(bgRect, radius, radius);

    if ((selected || hovered) && m_mode == Ant::MenuMode::Horizontal)
    {
        const QColor activeColor = m_menuTheme == Ant::MenuTheme::Dark
            ? token.colorTextLightSolid
            : (item.danger ? token.colorError : token.colorPrimary);
        painter.setBrush(activeColor);
        painter.fillRect(QRect(content.left(), rect.bottom() + 1 - 2 * token.lineWidth,
                               content.width(), 2 * token.lineWidth), activeColor);
    }

    QFont textFont = painter.font();
    textFont.setPixelSize(token.fontSize);
    textFont.setWeight(QFont::Normal);
    painter.setFont(textFont);
    painter.setPen(itemTextColor(item, selected, hovered));

    const int indent = inlineMode
        ? int(qMin<qint64>(content.width(), (qint64(qMax(0, item.level)) + 1) * m_inlineIndent))
        : m_mode == Ant::MenuMode::Horizontal ? 0 : m_compact ? token.paddingSM : token.padding;
    int x = content.left() + indent;
    if (hasIcon(item))
    {
        if (m_inlineCollapsed)
        {
            const QRectF centeredIcon(content.center().x() - 8, content.center().y() - 8, 16, 16);
            drawMenuIcon(painter, item, centeredIcon, itemTextColor(item, selected, hovered));
            return;
        }
        const int side = token.fontSize;
        const QRectF iconRect(x, content.y() + (content.height() - side) / 2, side, side);
        drawMenuIcon(painter, item, iconRect, itemTextColor(item, selected, hovered));
        x += side + (m_compact ? token.marginXS : 10);
    }
    else if (m_inlineCollapsed)
    {
        painter.drawText(content, Qt::AlignCenter, item.label.left(1).toUpper());
        return;
    }

    const int rightReserve = (item.subMenu && m_expandIconVisible && m_mode != Ant::MenuMode::Horizontal ? 20 : 0)
        + (!item.extra.isEmpty() ? 48 : 0);
    painter.drawText(QRect(x, content.top(), content.right() + 1 - x - rightReserve, content.height()),
                     Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                     item.label);

    if (!item.extra.isEmpty() && !m_inlineCollapsed)
    {
        painter.setPen(m_menuTheme == Ant::MenuTheme::Dark ? withAlpha(Qt::white, 105) : token.colorTextTertiary);
        painter.drawText(QRect(content.right() - 54, content.top(), 38, content.height()),
                         Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine,
                         item.extra);
    }

    if (item.subMenu && m_expandIconVisible && !m_inlineCollapsed && m_mode != Ant::MenuMode::Horizontal)
    {
        const Ant::IconType arrowIcon = (m_mode == Ant::MenuMode::Inline && isOpen(item.key))
            ? Ant::IconType::Down
            : Ant::IconType::Right;
        const QRectF arrowRect(content.right() - 17, content.center().y() - 7, 14, 14);
        AntIconPainter::drawIcon(painter, arrowIcon, arrowRect, itemTextColor(item, selected, hovered));
    }
}

void AntMenu::updateMenuGeometry()
{
    invalidateVisibleItems();
    updateGeometry();
    if (parentWidget() && parentWidget()->layout())
    {
        parentWidget()->layout()->invalidate();
    }
    if (layout())
    {
        layout()->invalidate();
    }
}
