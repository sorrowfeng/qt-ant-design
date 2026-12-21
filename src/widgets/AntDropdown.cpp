#include "AntDropdown.h"

#include <QApplication>
#include <QCursor>
#include <QEvent>
#include <QFrame>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>

#include "AntMenu.h"
#include "../styles/AntDropdownStyle.h"
#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "styles/AntPopupShadow_p.h"

namespace
{
constexpr int kDropdownPopupShadowMargin = AntPopupShadow::Margin;
constexpr int kDropdownPopupArrowReserve = 8;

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
}

class AntDropdown::PopupFrame : public QFrame
{
public:
    explicit PopupFrame(AntDropdown* owner)
        : QFrame(owner, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
        , m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_ShowWithoutActivating, true);
        setFocusPolicy(Qt::NoFocus);
        setMouseTracking(true);
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)
        if (!m_owner)
        {
            return;
        }

        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        const Ant::Placement placement = m_owner->m_renderPlacement;
        const bool above = placement == Ant::Placement::Top || placement == Ant::Placement::TopLeft ||
                           placement == Ant::Placement::TopRight;
        const int reserve = m_owner->m_arrowVisible ? kDropdownPopupArrowReserve : 0;
        const QRect bounds = rect().adjusted(0, above ? 0 : reserve, 0, above ? -reserve : 0);
        const QRect body = AntPopupShadow::panelRect(bounds);
        AntPopupShadow::drawSurface(painter, body);

        if (m_owner->m_arrowVisible)
        {
            QPolygonF arrow;
            const qreal centerX = placement == Ant::Placement::BottomRight ||
                                          placement == Ant::Placement::TopRight
                                      ? body.right() - 24
                                      : (placement == Ant::Placement::BottomLeft ||
                                                 placement == Ant::Placement::TopLeft
                                             ? body.left() + 24
                                             : body.center().x());

            if (above)
            {
                arrow << QPointF(centerX - 8, body.bottom())
                      << QPointF(centerX + 8, body.bottom())
                      << QPointF(centerX, rect().bottom() - kDropdownPopupShadowMargin);
            }
            else
            {
                arrow << QPointF(centerX - 8, body.top())
                      << QPointF(centerX + 8, body.top())
                      << QPointF(centerX, kDropdownPopupShadowMargin);
            }

            painter.drawPolygon(arrow);
        }
    }

    void enterEvent(AntEnterEvent* event) override
    {
        if (m_owner)
        {
            m_owner->handlePopupEnter();
        }
        QFrame::enterEvent(event);
    }

    void leaveEvent(QEvent* event) override
    {
        if (m_owner)
        {
            m_owner->handlePopupLeave();
        }
        QFrame::leaveEvent(event);
    }

    void hideEvent(QHideEvent* event) override
    {
        if (m_owner && m_owner->m_open)
        {
            m_owner->m_open = false;
            m_owner->m_hoverCloseTracking = false;
            m_owner->m_hoverTicker->stop();
            qApp->removeEventFilter(m_owner);
            Q_EMIT m_owner->openChanged(false);
        }
        QFrame::hideEvent(event);
    }

private:
    AntDropdown* m_owner = nullptr;
};

AntDropdown::AntDropdown(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntDropdownStyle>(this);
    // The controller has no visible surface and may overlap its sibling trigger.
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_popup = new PopupFrame(this);
    auto* layout = new QVBoxLayout(m_popup);
    layout->setContentsMargins(kDropdownPopupShadowMargin + 4,
                               kDropdownPopupShadowMargin + 4,
                               kDropdownPopupShadowMargin + 4,
                               kDropdownPopupShadowMargin + 4);
    layout->setSpacing(0);

    m_menu = new AntMenu(m_popup);
    m_menu->setMenuTheme(Ant::MenuTheme::Light);
    m_menu->setMode(Ant::MenuMode::Vertical);
    m_menu->setSelectable(false);
    m_menu->setCompact(true);
    layout->addWidget(m_menu);

    connect(m_menu, &AntMenu::actionItemsChanged, this, &AntDropdown::syncMenuItems);
    connect(m_menu, &AntMenu::itemClicked, this, [this](const QString& key) {
        QPointer<AntDropdown> guard(this);
        Q_EMIT itemTriggered(key);
        if (guard)
            setOpen(false);
    });

    m_openTimer = new QTimer(this);
    m_openTimer->setSingleShot(true);
    connect(m_openTimer, &QTimer::timeout, this, [this]() {
        if (m_trigger == Ant::DropdownTrigger::Hover)
        {
            setOpenInternal(true, true);
        }
    });

    m_closeTimer = new QTimer(this);
    m_closeTimer->setSingleShot(true);
    connect(m_closeTimer, &QTimer::timeout, this, [this]() {
        if (m_trigger == Ant::DropdownTrigger::Hover)
        {
            setOpen(false);
        }
    });

    // Hover mode: once open, poll cursor position. Close only when the cursor
    // has stayed outside of (target ∪ popup) for `threshold` consecutive
    // ticks. This avoids edge flicker caused by Qt's Enter/Leave being
    // dispatched as the popup window appears on top.
    m_hoverTicker = new QTimer(this);
    m_hoverTicker->setInterval(60);
    connect(m_hoverTicker, &QTimer::timeout, this, [this]() {
        if (m_trigger != Ant::DropdownTrigger::Hover || !m_open || !m_hoverCloseTracking)
        {
            m_hoverTicker->stop();
            return;
        }
        const QPoint gp = QCursor::pos();
        const bool inTarget = m_target &&
                              QRect(m_target->mapToGlobal(QPoint(0, 0)), m_target->size()).contains(gp);
        const bool inPopup = m_popup && m_popup->isVisible() && m_popup->geometry().contains(gp);
        if (inTarget || inPopup)
        {
            m_offTicks = 0;
        }
        else if (++m_offTicks >= 3) // ~180ms grace period
        {
            setOpen(false);
        }
    });

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidatePopupCaches();
        if (m_open)
        {
            updatePopupGeometry(m_lastContextPos);
            m_popup->update();
        }
    });

    syncDropdownPerfCounters();
}

AntDropdown::~AntDropdown()
{
    uninstallTarget();
    if (m_popup)
    {
        delete m_popup;
        m_popup = nullptr;
    }
}

QStringList AntDropdown::itemLabels() const
{
    return m_itemLabels;
}

void AntDropdown::setItemLabels(const QStringList& labels)
{
    if (m_itemLabels == labels)
    {
        return;
    }
    QVector<AntMenuItem> items;
    items.reserve(labels.size());
    for (int i = 0; i < labels.size(); ++i)
    {
        AntMenuItem item;
        item.key = QStringLiteral("item-%1").arg(i);
        item.label = labels.at(i);
        items.append(item);
    }
    setItems(items);
}

Ant::Placement AntDropdown::placement() const
{
    return m_placement;
}

Ant::Placement AntDropdown::renderPlacement() const
{
    return m_renderPlacement;
}

void AntDropdown::setPlacement(Ant::Placement placement)
{
    // Placement is the shared 8-value superset; dropdown only supports the
    // six top/bottom anchored values. Ignore out-of-domain values.
    if (placement == Ant::Placement::Left || placement == Ant::Placement::Right)
    {
        return;
    }
    if (m_placement == placement)
    {
        return;
    }
    m_placement = placement;
    m_renderPlacement = placement;
    m_popupGeometryCacheValid = false;
    if (m_open)
    {
        updatePopupGeometry();
    }
    Q_EMIT placementChanged(m_placement);
}

Ant::DropdownTrigger AntDropdown::trigger() const
{
    return m_trigger;
}

void AntDropdown::setTrigger(Ant::DropdownTrigger trigger)
{
    if (m_trigger == trigger)
    {
        return;
    }
    m_trigger = trigger;
    Q_EMIT triggerChanged(m_trigger);
}

bool AntDropdown::arrowVisible() const
{
    return m_arrowVisible;
}

void AntDropdown::setArrowVisible(bool visible)
{
    if (m_arrowVisible == visible)
    {
        return;
    }
    m_arrowVisible = visible;
    m_popupSizeDirty = true;
    m_popupGeometryCacheValid = false;
    if (m_open)
    {
        updatePopupGeometry();
    }
    Q_EMIT arrowVisibleChanged(m_arrowVisible);
}

bool AntDropdown::isOpen() const
{
    return m_open;
}

void AntDropdown::setOpen(bool open)
{
    setOpenInternal(open, false);
}

void AntDropdown::setOpenInternal(bool open, bool hoverDriven)
{
    if (m_open == open)
    {
        return;
    }
    m_open = open;
    m_hoverCloseTracking = open && hoverDriven && m_trigger == Ant::DropdownTrigger::Hover;
    m_openTimer->stop();
    m_closeTimer->stop();
    m_menu->setKeyboardIndex(-1);

    if (m_open && m_target)
    {
        updatePopupGeometry(m_lastContextPos);
        AntPopupMotion::show(m_popup, AntPopupMotion::fromDropdownPlacement(m_renderPlacement));
        qApp->installEventFilter(this);
        if (m_hoverCloseTracking)
        {
            m_offTicks = 0;
            m_hoverTicker->start();
        }
    }
    else
    {
        m_hoverTicker->stop();
        m_hoverCloseTracking = false;
        qApp->removeEventFilter(this);
        AntPopupMotion::hide(m_popup, AntPopupMotion::fromDropdownPlacement(m_renderPlacement));
    }

    Q_EMIT openChanged(m_open);
}

QWidget* AntDropdown::target() const
{
    return m_target.data();
}

void AntDropdown::setTarget(QWidget* target)
{
    if (m_target == target)
    {
        return;
    }
    uninstallTarget();
    installTarget(target);
}

AntMenu* AntDropdown::menu() const
{
    return m_menu;
}

void AntDropdown::clearItems()
{
    setItems({});
}

void AntDropdown::setItems(const QVector<AntMenuItem>& items)
{
    QPointer<AntDropdown> guard(this);
    m_menu->setItems(items);
    if (guard)
        syncMenuItems();
}

void AntDropdown::syncMenuItems()
{
    QStringList labels;
    for (int i = 0; i < m_menu->itemCount(); ++i)
    {
        const auto item = m_menu->itemAt(i);
        if (!item.divider)
            labels.append(item.label);
    }
    const bool changed = labels != m_itemLabels;
    m_itemLabels = labels;
    invalidatePopupCaches();
    if (m_open)
        updatePopupGeometry(m_lastContextPos);
    if (changed)
        Q_EMIT itemLabelsChanged(m_itemLabels);
}

void AntDropdown::addItem(const QString& key, const QString& label, const QString& iconText, bool disabled)
{
    m_itemLabels.append(label);
    m_menu->addItem(key, label, iconText, QString(), disabled, false);
    invalidatePopupCaches();
    if (m_open)
    {
        updatePopupGeometry(m_lastContextPos);
    }
}

void AntDropdown::addDivider()
{
    m_menu->addDivider();
    m_popupSizeDirty = true;
    m_popupGeometryCacheValid = false;
    if (m_open)
    {
        updatePopupGeometry(m_lastContextPos);
    }
}

bool AntDropdown::handleMenuKey(QKeyEvent* event)
{
    const int key = event->key();
    if (!m_target || !m_target->isEnabled() ||
        (event->modifiers() & (Qt::ControlModifier | Qt::MetaModifier | Qt::AltModifier)))
        return false;

    if (m_open && (key == Qt::Key_Tab || key == Qt::Key_Backtab))
    {
        if (event->type() == QEvent::KeyPress)
            setOpen(false);
        return false; // Keep native tab traversal on the trigger.
    }

    const bool arrow = key == Qt::Key_Down || key == Qt::Key_Up;
    const bool edge = key == Qt::Key_Home || key == Qt::Key_End;
    const bool activate = key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space;
    // Closed buttons keep their own Enter/Space activation. Up/Down can
    // open a trigger directly without synthesizing a pointer click.
    if (!m_open && (!arrow || m_trigger == Ant::DropdownTrigger::ContextMenu))
        return false;
    if (!arrow && !edge && !activate && key != Qt::Key_Escape)
        return false;
    event->accept();
    if (event->type() == QEvent::ShortcutOverride)
        return true;
    if (key == Qt::Key_Escape)
    {
        setOpen(false);
        return true;
    }
    if (!m_open)
    {
        const QPointer<AntDropdown> guard(this);
        setOpen(true);
        if (!guard || !m_open)
            return true;
    }
    // The popup deliberately never takes focus. Its keyboard cursor is
    // independent of the selected key, exactly as for standalone AntMenu.
    m_hoverCloseTracking = false;
    m_hoverTicker->stop();
    if (activate)
    {
        if (!event->isAutoRepeat())
        {
            const int index = m_menu->m_keyboardIndex;
            if (index >= 0 && m_menu->itemRect(index).isValid())
                m_menu->activateItem(index);
            else
                setOpen(false);
        }
        return true;
    }
    const int from = edge || m_menu->m_keyboardIndex < 0 ? -1 : m_menu->navigationStartRow();
    const int direction = key == Qt::Key_Up || key == Qt::Key_End ? -1 : 1;
    m_menu->setKeyboardIndex(m_menu->nextSelectableVisibleIndex(from, direction));
    return true;
}

bool AntDropdown::eventFilter(QObject* watched, QEvent* event)
{
    if ((watched == m_target || (m_open && watched == m_menu)) &&
        (event->type() == QEvent::KeyPress || event->type() == QEvent::ShortcutOverride))
        return handleMenuKey(static_cast<QKeyEvent*>(event));

    // Global click-outside handling (installed on qApp while popup is open).
    if (m_open && event->type() == QEvent::MouseButtonPress)
    {
        auto* me = static_cast<QMouseEvent*>(event);
        const QPoint gp = antEventGlobalPosition(me);
        const bool insidePopup = m_popup && m_popup->isVisible() &&
                                 AntPopupShadow::panelRect(m_popup->geometry()).contains(gp);
        const bool insideTarget = m_target &&
                                  QRect(m_target->mapToGlobal(QPoint(0, 0)), m_target->size()).contains(gp);
        if (!insidePopup && (!insideTarget || watched == m_popup))
        {
            setOpen(false);
            // Do not swallow — let the underlying widget still receive it.
        }
    }

    if (watched == m_target)
    {
        switch (event->type())
        {
        case QEvent::Enter:
            handleTargetEnter();
            break;
        case QEvent::Leave:
            handleTargetLeave();
            break;
        case QEvent::MouseButtonPress:
            if (m_trigger == Ant::DropdownTrigger::Click)
            {
                setOpen(!m_open);
                return true;
            }
            if (m_trigger == Ant::DropdownTrigger::ContextMenu)
            {
                auto* mouseEvent = static_cast<QMouseEvent*>(event);
                if (mouseEvent->button() == Qt::RightButton)
                {
                    m_lastContextPos = antEventGlobalPosition(mouseEvent);
                    setOpen(true);
                    return true;
                }
            }
            break;
        case QEvent::ContextMenu:
            if (m_trigger == Ant::DropdownTrigger::ContextMenu)
            {
                setOpen(true);
                return true;
            }
            break;
        case QEvent::Move:
        case QEvent::Resize:
            if (m_open)
            {
                updatePopupGeometry();
            }
            break;
        case QEvent::Hide:
            setOpen(false);
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

QRect AntDropdown::popupGeometry(const QRect& targetRect, const QSize& popupSize, Ant::Placement placement) const
{
    const bool above = placement == Ant::Placement::Top || placement == Ant::Placement::TopLeft ||
                       placement == Ant::Placement::TopRight;
    const int gap = 4 - kDropdownPopupShadowMargin;
    const int y = above ? targetRect.top() - popupSize.height() - gap : targetRect.bottom() + 1 + gap;
    int x = targetRect.left() - kDropdownPopupShadowMargin;
    if (placement == Ant::Placement::TopRight || placement == Ant::Placement::BottomRight)
        x = targetRect.right() + 1 - popupSize.width() + kDropdownPopupShadowMargin;
    else if (placement == Ant::Placement::Top || placement == Ant::Placement::Bottom)
        x = targetRect.left() + (targetRect.width() - popupSize.width()) / 2;
    return QRect(QPoint(x, y), popupSize);
}

Ant::Placement AntDropdown::resolvedPlacement(const QRect& targetRect,
                                              const QSize& popupSize,
                                              const QRect& screenRect) const
{
    const int panelHeight = popupSize.height() - 2 * kDropdownPopupShadowMargin;
    const int above = targetRect.top() - screenRect.top();
    const int below = screenRect.bottom() - targetRect.bottom();
    const int required = panelHeight + 4 + 4; // Trigger gap and screen inset.
    const bool wantsTop = m_placement == Ant::Placement::Top ||
                          m_placement == Ant::Placement::TopLeft ||
                          m_placement == Ant::Placement::TopRight;
    if (wantsTop && above < required && below > above)
    {
        if (m_placement == Ant::Placement::TopLeft)
            return Ant::Placement::BottomLeft;
        if (m_placement == Ant::Placement::TopRight)
            return Ant::Placement::BottomRight;
        return Ant::Placement::Bottom;
    }

    const bool wantsBottom = !wantsTop;
    if (wantsBottom && below < required && above > below)
    {
        if (m_placement == Ant::Placement::BottomLeft)
            return Ant::Placement::TopLeft;
        if (m_placement == Ant::Placement::BottomRight)
            return Ant::Placement::TopRight;
        return Ant::Placement::Top;
    }
    return m_placement;
}

int AntDropdown::popupContentWidth() const
{
    const auto& token = antTheme->tokens();
    QFont f = m_menu ? m_menu->font() : font();
    f.setPixelSize(token.fontSize);
    if (m_contentWidthCacheValid &&
        m_contentWidthCacheLabels == m_itemLabels &&
        m_contentWidthCacheFont == f &&
        m_contentWidthCacheTokenFontSize == token.fontSize &&
        m_contentWidthCachePaddingSM == token.paddingSM &&
        m_contentWidthCachePaddingXS == token.paddingXS)
    {
        ++m_contentWidthCacheHitCount;
        syncDropdownPerfCounters();
        return m_cachedContentWidth;
    }

    ++m_contentWidthCacheMissCount;
    const QFontMetrics fm(f);
    int textWidth = 0;
    for (int i = 0; i < m_menu->itemCount(); ++i)
    {
        const auto item = m_menu->itemAt(i);
        const bool icon = !item.iconName.isEmpty() || !item.iconText.isEmpty() || item.iconType != Ant::IconType::None;
        const int extra = item.extra.isEmpty() ? 0 : qMax(48, fm.horizontalAdvance(item.extra) + token.padding);
        textWidth = qMax(textWidth, fm.horizontalAdvance(item.label) + extra
                         + (icon ? token.fontSize + token.marginXS : 0) + (item.subMenu ? 20 : 0));
    }
    m_cachedContentWidth = qMin(260, textWidth + token.paddingSM * 2);
    m_contentWidthCacheLabels = m_itemLabels;
    m_contentWidthCacheFont = f;
    m_contentWidthCacheTokenFontSize = token.fontSize;
    m_contentWidthCachePaddingSM = token.paddingSM;
    m_contentWidthCachePaddingXS = token.paddingXS;
    m_contentWidthCacheValid = true;
    syncDropdownPerfCounters();
    return m_cachedContentWidth;
}

QMargins AntDropdown::popupContentMargins() const
{
    const bool topPlacement = m_renderPlacement == Ant::Placement::Top ||
                              m_renderPlacement == Ant::Placement::TopLeft ||
                              m_renderPlacement == Ant::Placement::TopRight;
    const int topMargin = m_arrowVisible && !topPlacement
                              ? kDropdownPopupShadowMargin + kDropdownPopupArrowReserve
                              : kDropdownPopupShadowMargin;
    const int bottomMargin = m_arrowVisible && topPlacement
                                 ? kDropdownPopupShadowMargin + kDropdownPopupArrowReserve
                                 : kDropdownPopupShadowMargin;
    return QMargins(kDropdownPopupShadowMargin + 4,
                    topMargin + 4,
                    kDropdownPopupShadowMargin + 4,
                    bottomMargin + 4);
}

void AntDropdown::invalidatePopupCaches()
{
    m_contentWidthCacheValid = false;
    m_popupSizeDirty = true;
    m_popupGeometryCacheValid = false;
}

void AntDropdown::syncDropdownPerfCounters() const
{
    auto* self = const_cast<AntDropdown*>(this);
    self->setProperty("antDropdownContentWidthCacheHitCount", m_contentWidthCacheHitCount);
    self->setProperty("antDropdownContentWidthCacheMissCount", m_contentWidthCacheMissCount);
    self->setProperty("antDropdownGeometryApplyCount", m_geometryApplyCount);
    self->setProperty("antDropdownGeometrySkipCount", m_geometrySkipCount);
    self->setProperty("antDropdownMarginApplyCount", m_marginApplyCount);
    self->setProperty("antDropdownMenuWidthApplyCount", m_menuWidthApplyCount);
    self->setProperty("antDropdownPopupAdjustSizeCount", m_popupAdjustSizeCount);
}

void AntDropdown::updatePopupGeometry(const QPoint& contextPos)
{
    if (!m_target)
    {
        return;
    }

    const QMargins margins = popupContentMargins();
    if (auto* box = qobject_cast<QVBoxLayout*>(m_popup->layout()))
    {
        if (box->contentsMargins() != margins)
        {
            box->setContentsMargins(margins);
            m_popupSizeDirty = true;
            ++m_marginApplyCount;
        }
    }
    const int triggerWidth = m_trigger == Ant::DropdownTrigger::ContextMenu ? 0 : m_target->width();
    const int contentWidth = qMax(popupContentWidth(), triggerWidth - 8);
    if (m_menu->minimumWidth() != contentWidth || m_menu->maximumWidth() != contentWidth)
    {
        m_menu->setFixedWidth(contentWidth);
        m_popupSizeDirty = true;
        ++m_menuWidthApplyCount;
    }
    if (m_popupSizeDirty)
    {
        m_popup->adjustSize();
        m_popupSizeDirty = false;
        ++m_popupAdjustSizeCount;
    }
    const QSize popupSize = m_popup->sizeHint().expandedTo(
        QSize(m_menu->width() + margins.left() + margins.right(),
              m_menu->sizeHint().height() + margins.top() + margins.bottom()));
    QRect targetRect(m_target->mapToGlobal(QPoint(0, 0)), m_target->size());
    if (m_trigger == Ant::DropdownTrigger::ContextMenu && !contextPos.isNull())
    {
        targetRect = QRect(contextPos, QSize(1, 1));
    }
    const QRect screenRect = availableScreenGeometryFor(m_target);
    const Ant::Placement placement = resolvedPlacement(targetRect, popupSize, screenRect);
    m_renderPlacement = placement;
    // Flipping swaps the arrow gutter without changing the total height.
    if (m_arrowVisible && margins != popupContentMargins())
    {
        m_popup->layout()->setContentsMargins(popupContentMargins());
        ++m_marginApplyCount;
    }
    const QRect geometry = AntPopupShadow::fitToScreen(popupGeometry(targetRect, popupSize, placement), screenRect);
    if (m_popupGeometryCacheValid &&
        m_lastPopupGeometry == geometry &&
        m_lastGeometryPlacement == placement &&
        m_popup->geometry() == geometry)
    {
        ++m_geometrySkipCount;
        syncDropdownPerfCounters();
        return;
    }

    m_popup->setGeometry(geometry);
    m_popup->update();
    m_lastPopupGeometry = geometry;
    m_lastGeometryPlacement = placement;
    m_popupGeometryCacheValid = true;
    ++m_geometryApplyCount;
    syncDropdownPerfCounters();
}

void AntDropdown::installTarget(QWidget* target)
{
    m_target = target;
    if (m_target)
    {
        m_target->installEventFilter(this);
        m_target->setMouseTracking(true);
    }
}

void AntDropdown::uninstallTarget()
{
    if (m_target)
    {
        m_target->removeEventFilter(this);
    }
    m_target = nullptr;
}

void AntDropdown::handleTargetEnter()
{
    if (m_trigger == Ant::DropdownTrigger::Hover)
    {
        m_closeTimer->stop();
        m_offTicks = 0;
        if (!m_open)
        {
            m_openTimer->start(120);
        }
    }
}

void AntDropdown::handleTargetLeave()
{
    if (m_trigger != Ant::DropdownTrigger::Hover)
    {
        return;
    }
    m_openTimer->stop();
    // Do NOT start a close timer here. Closing is decided by m_hoverTicker,
    // which polls the real cursor position against (target ∪ popup). This
    // avoids flicker when Qt dispatches Leave to the target at the moment
    // the popup window is raised over the UI.
}

void AntDropdown::handlePopupEnter()
{
    if (m_trigger == Ant::DropdownTrigger::Hover)
    {
        m_closeTimer->stop();
        m_offTicks = 0;
    }
}

void AntDropdown::handlePopupLeave()
{
    // Hover ticker handles close; nothing to do here.
    Q_UNUSED(0);
}
