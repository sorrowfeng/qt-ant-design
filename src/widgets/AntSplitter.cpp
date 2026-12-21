#include "AntSplitter.h"

#include <QAbstractButton>
#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOption>

#include "core/AntCompat.h"
#include "core/AntStyleBase.h"
#include "core/AntTheme.h"
#include "styles/AntPalette.h"
#include "styles/AntIconSvgRenderer.h"

namespace
{
class CollapseButton final : public QAbstractButton
{
public:
    CollapseButton(AntSplitterHandle* handle, bool start)
        : QAbstractButton(handle), m_start(start)
    {
        setFocusPolicy(Qt::TabFocus);
        setCursor(Qt::PointingHandCursor);
        setAccessibleName(start ? tr("Toggle first panel") : tr("Toggle second panel"));
    }

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        {
            event->accept();
            click();
            return;
        }
        QAbstractButton::keyPressEvent(event);
    }

    void enterEvent(AntEnterEvent* event) override
    {
        QAbstractButton::enterEvent(event);
        parentWidget()->update();
        update();
    }

    void leaveEvent(QEvent* event) override
    {
        QAbstractButton::leaveEvent(event);
        parentWidget()->update();
        update();
    }

    void paintEvent(QPaintEvent*) override
    {
        const auto* handle = static_cast<AntSplitterHandle*>(parentWidget());
        if (!handle->underMouse() && !underMouse() && !handle->isAncestorOf(QApplication::focusWidget()) && !isDown())
            return;
        const auto& token = antTheme->tokens();
        const bool horizontal = handle->orientation() == Qt::Horizontal;
        const auto icon = horizontal ? (m_start ? QStringLiteral("LeftOutlined") : QStringLiteral("RightOutlined"))
                                     : (m_start ? QStringLiteral("UpOutlined") : QStringLiteral("DownOutlined"));
        const int side = qMin(width(), height());
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(hasFocus() ? QPen(token.colorPrimary) : QPen(Qt::NoPen));
        painter.setBrush(isDown() ? token.colorPrimaryBgHover : underMouse() ? token.colorPrimaryBg
                : static_cast<AntSplitter*>(handle->splitter())->handleColor(false));
        painter.drawRoundedRect(rect(), token.borderRadiusXS, token.borderRadiusXS);
        AntIconSvgRenderer::drawIcon(painter, icon,
            QRectF((width() - side) / 2.0, (height() - side) / 2.0, side, side), token.colorText);
    }

private:
    bool m_start;
};

int splitterLength(const QString& name, int fallback, int minimum = 1)
{
    bool ok = false;
    const int size = antTheme->componentToken(QStringLiteral("Splitter"), name).toInt(&ok);
    return ok && size >= minimum ? qMin(size, QWIDGETSIZE_MAX) : fallback;
}
}

class AntSplitterStyle final : public AntStyleBase
{
public:
    using AntStyleBase::AntStyleBase;

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override
    {
        const auto* splitter = qobject_cast<const AntSplitter*>(widget);
        if (element != CE_Splitter || !splitter)
        {
            AntStyleBase::drawControl(element, option, painter, widget);
            return;
        }
        const bool horizontal = option->state & State_Horizontal;
        const bool enabled = option->state & State_Enabled;
        const QRect r = option->rect;
        const int bar = splitter->m_barSize;
        const int length = horizontal ? r.height() : r.width();
        const auto stripe = [&](int span) {
            return horizontal
                ? QRect((r.width() - bar) / 2, (length - span) / 2, bar, span)
                : QRect((length - span) / 2, (r.height() - bar) / 2, span, bar);
        };
        painter->fillRect(stripe(length), enabled && (option->state & State_Sunken)
            ? splitter->m_pressedHandleColor : option->palette.color(QPalette::Window));
        if (enabled && splitter->m_gripLength > 0)
            painter->fillRect(stripe(qMin(length, splitter->m_gripLength)), splitter->m_gripColor);
    }
};

// ---- AntSplitter ----

AntSplitter::AntSplitter(QWidget* parent)
    : QSplitter(parent)
{
    initialize();
}

AntSplitter::AntSplitter(Qt::Orientation orientation, QWidget* parent)
    : QSplitter(orientation, parent)
{
    initialize();
}

void AntSplitter::setChildrenCollapsible(bool collapsible)
{
    if (collapsible == childrenCollapsible())
        return;
    QSplitter::setChildrenCollapsible(collapsible);
    updateHandles();
    refresh();
}

void AntSplitter::setCollapsible(int index, bool collapsible)
{
    QSplitter::setCollapsible(index, collapsible);
    if (index < 0 || index >= count())
        return;
    // QSplitter::isCollapsible reports true both for the inherited state
    // and for an explicit opt-in. Remember the latter across pane moves.
    m_collapsiblePanels.removeAll(nullptr);
    m_collapsiblePanels.removeAll(widget(index));
    if (collapsible)
        m_collapsiblePanels.append(widget(index));
    updateHandles();
    refresh();
}

bool AntSplitter::canCollapse(int index) const
{
    return index >= 0 && index < count() && isCollapsible(index)
        && (childrenCollapsible() || m_collapsiblePanels.contains(widget(index)));
}

QColor AntSplitter::handleColor(bool hovered) const
{
    return hovered ? m_hoverHandleColor : m_handleColor;
}

int AntSplitter::handleThemeRevision() const
{
    return m_handleThemeRevision;
}

QSplitterHandle* AntSplitter::createHandle()
{
    return new AntSplitterHandle(orientation(), this);
}

void AntSplitter::initialize()
{
    setChildrenCollapsible(false);
    // Ant Design places the draggable strip over the seam. It occupies no
    // space in the flex layout. Explicit Qt handle widths are still honoured.
    installAntStyle<AntSplitterStyle>(this);
    setHandleWidth(0);
    // moveEvent may fire part way through a drag, while Qt is still assigning
    // sizes to the panels on the opposite side of the handle.
    connect(this, &QSplitter::splitterMoved, this, [this](int, int index) {
        if (auto* bar = qobject_cast<AntSplitterHandle*>(handle(index)))
            if (bar->m_startButton)
                bar->syncHitArea();
    });
    refreshHandlePalette();
    connect(antTheme, &AntTheme::themeChanged, this, [this]() { refreshHandlePalette(); });
}

void AntSplitter::refreshHandlePalette()
{
    const auto& token = antTheme->tokens();
    const bool dark = antTheme->isDarkMode();
    const QColor ink = dark ? Qt::white : Qt::black;
    const QColor track = AntPalette::alpha(ink, dark ? 0.08 : 0.04);
    const QColor grip = AntPalette::alpha(ink, dark ? 0.18 : 0.15);
    const int barSize = splitterLength(QStringLiteral("splitBarSize"), 2);
    const int triggerSize = qMax(barSize, splitterLength(QStringLiteral("splitTriggerSize"), 6));
    const int gripLength = splitterLength(QStringLiteral("splitBarDraggableSize"),
                                          splitterLength(QStringLiteral("resizeSpinnerSize"), 20), 0);
    if (m_handleColor == track && m_hoverHandleColor == token.colorPrimaryBg &&
        m_pressedHandleColor == token.colorPrimaryBgHover && m_gripColor == grip &&
        m_barSize == barSize && m_triggerSize == triggerSize && m_gripLength == gripLength)
        return;

    m_handleColor = track;
    m_hoverHandleColor = token.colorPrimaryBg;
    m_pressedHandleColor = token.colorPrimaryBgHover;
    m_gripColor = grip;
    m_barSize = barSize;
    m_triggerSize = triggerSize;
    m_gripLength = gripLength;
    ++m_handleThemeRevision;
    ++m_handlePaletteRefreshCount;
    syncPerfCounters();
    updateHandles();
}

void AntSplitter::updateHandles()
{
    for (int i = 1; i < count(); ++i)
    {
        if (auto* splitterHandle = qobject_cast<AntSplitterHandle*>(handle(i)))
        {
            splitterHandle->syncHitArea();
            splitterHandle->update();
        }
    }
}

void AntSplitter::syncPerfCounters() const
{
    const_cast<AntSplitter*>(this)->setProperty("antSplitterHandleThemeRevision", m_handleThemeRevision);
    const_cast<AntSplitter*>(this)->setProperty("antSplitterHandlePaletteRefreshCount", m_handlePaletteRefreshCount);
}

// ---- AntSplitterHandle ----

AntSplitterHandle::AntSplitterHandle(Qt::Orientation orientation, AntSplitter* parent)
    : QSplitterHandle(orientation, parent)
{
    setMouseTracking(true);
    syncHitArea();
    syncPerfCounters();
}

void AntSplitterHandle::paintEvent(QPaintEvent*)
{
    ++m_paintCount;
    QStyleOption option;
    option.initFrom(this);
    option.state.setFlag(QStyle::State_Horizontal, orientation() == Qt::Horizontal);
    option.state.setFlag(QStyle::State_Sunken, m_pressed);
    const bool overButton = m_startButton && (m_startButton->underMouse() || m_endButton->underMouse());
    option.palette.setColor(QPalette::Window, overButton ? static_cast<AntSplitter*>(splitter())->handleColor(false)
                                                        : resolvedColor());
    QPainter painter(this);
    splitter()->style()->drawControl(QStyle::CE_Splitter, &option, &painter, splitter());
    syncPerfCounters();
}

void AntSplitterHandle::syncHitArea()
{
    const auto* owner = static_cast<AntSplitter*>(splitter());
    const bool horizontal = orientation() == Qt::Horizontal;
    const int next = owner->indexOf(this);
    int prev = next - 1;
    while (prev >= 0 && owner->widget(prev)->isHidden())
        --prev;
    const bool collapsible = prev >= 0 && (owner->canCollapse(prev) || owner->canCollapse(next));
    const int side = collapsible ? antTheme->tokens().fontSizeSM : 0;
    const int overlap = qMax(0, owner->m_triggerSize - owner->handleWidth()) + 2 * side;
    const int before = overlap / 2;
    const int after = overlap - before;
    setContentsMargins(orientation() == Qt::Horizontal
        ? QMargins(before, 0, after, 0) : QMargins(0, before, 0, after));
    if (!collapsible)
    {
        if (m_startButton)
        {
            m_startButton->hide();
            m_endButton->hide();
            clearMask();
        }
        return;
    }

    if (!m_startButton)
    {
        m_startButton = new CollapseButton(this, true);
        m_endButton = new CollapseButton(this, false);
        connect(m_startButton, &QAbstractButton::clicked, this, [this] { togglePanel(true); });
        connect(m_endButton, &QAbstractButton::clicked, this, [this] { togglePanel(false); });
    }
    const int length = antTheme->tokens().controlHeightSM;
    const int center = ((horizontal ? height() : width()) - length) / 2;
    m_startButton->setGeometry(horizontal ? QRect(0, center, side, length) : QRect(center, 0, length, side));
    m_endButton->setGeometry(horizontal ? QRect(width() - side, center, side, length)
                                        : QRect(center, height() - side, length, side));
    const auto sizes = owner->sizes();
    bool showStart = sizes[prev] > 0 && (owner->canCollapse(prev) || !sizes[next]);
    bool showEnd = sizes[next] > 0 && (owner->canCollapse(next) || !sizes[prev]);
    if (horizontal && isRightToLeft())
        qSwap(showStart, showEnd);
    const bool transferStart = !showStart && window()->focusWidget() == m_startButton;
    const bool transferEnd = !showEnd && window()->focusWidget() == m_endButton;
    m_startButton->setVisible(showStart);
    m_endButton->setVisible(showEnd);
    if (transferStart && showEnd)
        m_endButton->setFocus(Qt::TabFocusReason);
    if (transferEnd && showStart)
        m_startButton->setFocus(Qt::TabFocusReason);
    // Reserve the extra overlap only at the arrows. The rest of the panel
    // remains clickable right up to the normal six-pixel drag target.
    const QRect strip = horizontal ? rect().adjusted(side, 0, -side, 0) : rect().adjusted(0, side, 0, -side);
    QRegion active(strip);
    if (showStart)
        active += m_startButton->geometry();
    if (showEnd)
        active += m_endButton->geometry();
    setMask(active);
}

void AntSplitterHandle::togglePanel(bool start)
{
    auto* owner = static_cast<AntSplitter*>(splitter());
    const int next = owner->indexOf(this);
    if (next <= 0)
        return;
    int prev = next - 1;
    while (prev >= 0 && owner->widget(prev)->isHidden())
        --prev;
    if (prev < 0)
        return;
    const auto sizes = owner->sizes();
    const int total = sizes[prev] + sizes[next];
    const bool horizontal = orientation() == Qt::Horizontal;
    if (horizontal && isRightToLeft())
        start = !start;
    const int target = start ? prev : next;
    if (!sizes[target])
        return;

    const bool collapsing = sizes[prev] && sizes[next];
    if (collapsing)
    {
        const auto* receiver = owner->widget(start ? next : prev);
        const int maximum = horizontal ? receiver->maximumWidth() : receiver->maximumHeight();
        if (!owner->canCollapse(target) || total > maximum)
            return;
    }
    const int desired = collapsing ? (start ? 0 : total) : qRound(m_restoreFraction * total);
    int offset = horizontal ? owner->contentsRect().left() : owner->contentsRect().top();
    for (int i = 0; i < prev; ++i)
    {
        if (!owner->widget(i)->isHidden())
            offset += sizes[i] + owner->handleWidth();
    }
    const int position = owner->closestLegalPosition(offset + desired, next);
    if (position == offset + sizes[prev] || (collapsing && position != offset + desired))
        return;
    if (collapsing)
        m_restoreFraction = qreal(sizes[prev]) / total;
    // Let Qt apply the same constraints, RTL mapping and splitterMoved
    // notification as a drag. A receiver can destroy us during notification.
    owner->moveSplitter(position, next);
}

void AntSplitterHandle::resizeEvent(QResizeEvent* event)
{
    // QSplitter uses the handle's content margins as overlap on both panels.
    // Its default tiny-handle mask would hide the entire zero-width seam.
    QWidget::resizeEvent(event);
    syncHitArea();
}

void AntSplitterHandle::moveEvent(QMoveEvent* event)
{
    QSplitterHandle::moveEvent(event);
    if (m_startButton)
        syncHitArea();
}

void AntSplitterHandle::showEvent(QShowEvent* event)
{
    QSplitterHandle::showEvent(event);
    syncHitArea();
}

void AntSplitterHandle::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !isEnabled())
        return;
    m_pressed = true;
    update();
    // Qt measures the mouse offset from the layout seam. Account for the
    // transparent leading hit area so the first drag does not jump.
    const auto margins = contentsMargins();
    const QPointF local = antEventPosition(event) - QPointF(margins.left(), margins.top());
    QMouseEvent press(event->type(), local, QPointF(antEventGlobalPosition(event)),
                      event->button(), event->buttons(), event->modifiers());
    QSplitterHandle::mousePressEvent(&press);
}

void AntSplitterHandle::mouseReleaseEvent(QMouseEvent* event)
{
    m_pressed = false;
    update();
    QSplitterHandle::mouseReleaseEvent(event);
}

void AntSplitterHandle::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        if (!isEnabled())
            m_pressed = m_hovered = false;
        setCursor(isEnabled() ? (orientation() == Qt::Horizontal ? Qt::SplitHCursor : Qt::SplitVCursor)
                              : Qt::ArrowCursor);
        invalidateColorCache();
        update();
    }
    QSplitterHandle::changeEvent(event);
}

void AntSplitterHandle::enterEvent(AntEnterEvent*)
{
    syncHitArea();
    if (m_hovered || !isEnabled())
    {
        return;
    }
    m_hovered = true;
    ++m_hoverUpdateCount;
    invalidateColorCache();
    update();
    if (orientation() == Qt::Horizontal)
        setCursor(Qt::SplitHCursor);
    else
        setCursor(Qt::SplitVCursor);
}

void AntSplitterHandle::leaveEvent(QEvent*)
{
    if (!m_hovered)
    {
        return;
    }
    m_hovered = false;
    ++m_hoverUpdateCount;
    invalidateColorCache();
    update();
}

QColor AntSplitterHandle::resolvedColor()
{
    auto* parentSplitter = qobject_cast<AntSplitter*>(splitter());
    const int themeRevision = parentSplitter ? parentSplitter->handleThemeRevision() : 0;
    if (m_cachedColor.isValid() && m_cachedThemeRevision == themeRevision && m_cachedHovered == m_hovered)
    {
        return m_cachedColor;
    }

    m_cachedColor = parentSplitter ? parentSplitter->handleColor(m_hovered)
                                   : (m_hovered ? antTheme->tokens().colorPrimary : antTheme->tokens().colorBorder);
    m_cachedThemeRevision = themeRevision;
    m_cachedHovered = m_hovered;
    ++m_colorResolveCount;
    syncPerfCounters();
    return m_cachedColor;
}

void AntSplitterHandle::invalidateColorCache()
{
    m_cachedThemeRevision = -1;
    m_cachedColor = QColor();
    syncPerfCounters();
}

void AntSplitterHandle::syncPerfCounters() const
{
    const_cast<AntSplitterHandle*>(this)->setProperty("antSplitterHandlePaintCount", m_paintCount);
    const_cast<AntSplitterHandle*>(this)->setProperty("antSplitterHandleColorResolveCount", m_colorResolveCount);
    const_cast<AntSplitterHandle*>(this)->setProperty("antSplitterHandleHoverUpdateCount", m_hoverUpdateCount);
    const_cast<AntSplitterHandle*>(this)->setProperty("antSplitterHandleCachedThemeRevision", m_cachedThemeRevision);
    const_cast<AntSplitterHandle*>(this)->setProperty("antSplitterHandleHovered", m_hovered);
}
