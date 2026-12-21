#include "AntTransfer.h"

#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSet>
#include <QWheelEvent>

#include <algorithm>
#include <utility>

#include "AntButton.h"
#include "AntDropdown.h"
#include "AntEmpty.h"
#include "styles/AntIconSvgRenderer.h"
#include "styles/AntFieldStyle_p.h"
#include "core/AntStyleBase.h"
#include "core/AntTheme.h"
#include "styles/AntIconPainter.h"

namespace
{
constexpr int kPanelWidth = 180;
constexpr int kPanelHeight = 200;
constexpr int kButtonColumnWidth = 40;
constexpr int kHeaderHeight = 40;
constexpr int kRowHeight = 32;
} // namespace

AntTransfer::AntTransfer(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);

    setMouseTracking(true);
    const auto action = [this](bool toTarget) {
        auto* button = new AntButton(this);
        button->setButtonType(Ant::ButtonType::Primary);
        button->setButtonSize(Ant::Size::Small);
        button->setButtonIconName(toTarget ? QStringLiteral("RightOutlined") : QStringLiteral("LeftOutlined"));
        button->setAccessibleName(toTarget ? tr("Move to target") : tr("Move to source"));
        button->setGeometry(buttonRect(toTarget));
        connect(button, &AntButton::clicked, this, [this, toTarget] { doTransfer(toTarget); });
        return button;
    };
    m_toTargetBtn = action(true);
    m_toSourceBtn = action(false);
    m_sourceMenu = createSelectionMenu(true);
    m_targetMenu = createSelectionMenu(false);
    m_sourceEmpty = createEmptyState(true);
    m_targetEmpty = createEmptyState(false);
    updateButtons();
    setMinimumSize(minimumSizeHint());
    syncTransferPerfCounters();

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidatePanelLayouts();
        updateTransferRegion(rect(), QStringLiteral("theme"), false, true);
    });
}

AntDropdown* AntTransfer::createSelectionMenu(bool sourcePanel)
{
    // The 12 px chevron has a larger focus and hover area than the SVG itself.
    auto* trigger = new QWidget(this);
    trigger->setGeometry(panelRect(sourcePanel).left() + 31, 9, 18, 22);
    trigger->setAccessibleName(sourcePanel ? tr("Source selection") : tr("Target selection"));
    trigger->setFocusPolicy(Qt::StrongFocus);
    trigger->setCursor(Qt::PointingHandCursor);

    auto* menu = new AntDropdown(this);
    menu->setTarget(trigger);
    trigger->setVisible(isEnabled());
    connect(menu, &AntDropdown::itemTriggered, this, [this, sourcePanel](const QString& key) {
        if (isEnabled())
            togglePanelSelection(sourcePanel, key == QStringLiteral("invert"));
    });
    return menu;
}

AntEmpty* AntTransfer::createEmptyState(bool sourcePanel)
{
    auto* empty = new AntEmpty(this);
    empty->setSimple(true);
    empty->setDescription(tr("No data"));
    empty->setAttribute(Qt::WA_TransparentForMouseEvents);
    empty->setGeometry(panelRect(sourcePanel).adjusted(1, kHeaderHeight + 1, -1, -1));
    return empty;
}

QStringList AntTransfer::sourceItems() const
{
    return m_sourceItemsData;
}

QStringList AntTransfer::targetItems() const
{
    return m_targetItemsData;
}

void AntTransfer::setSourceItems(const QStringList& items)
{
    if (m_sourceItemsData == items)
    {
        return;
    }
    m_sourceItemsData = items;
    invalidatePanelLayout(true);
    const QStringList selectedSource = m_selectedSourceItems;
    for (const QString& selected : selectedSource)
    {
        if (!items.contains(selected))
        {
            m_selectedSourceItems.removeAll(selected);
        }
    }
    setScrollOffset(true, m_sourceScrollOffset);
    updateButtons();
    updateTransferRegion(panelRect(true).united(buttonColumnRect()), QStringLiteral("sourceItems"), false, true);
    Q_EMIT itemsChanged();
}

void AntTransfer::setTargetItems(const QStringList& items)
{
    if (m_targetItemsData == items)
    {
        return;
    }
    m_targetItemsData = items;
    invalidatePanelLayout(false);
    const QStringList selectedTarget = m_selectedTargetItems;
    for (const QString& selected : selectedTarget)
    {
        if (!items.contains(selected))
        {
            m_selectedTargetItems.removeAll(selected);
        }
    }
    setScrollOffset(false, m_targetScrollOffset);
    updateButtons();
    updateTransferRegion(panelRect(false).united(buttonColumnRect()), QStringLiteral("targetItems"), false, true);
    Q_EMIT itemsChanged();
}

QSize AntTransfer::sizeHint() const
{
    return QSize(2 * kPanelWidth + kButtonColumnWidth, kPanelHeight);
}

QSize AntTransfer::minimumSizeHint() const
{
    return QSize(2 * kPanelWidth + kButtonColumnWidth, kPanelHeight);
}

void AntTransfer::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    const auto& token = antTheme->tokens();
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    auto drawCheckBox = [&](const QRect& box, bool checked, bool partial = false, bool disabled = false) {
        disabled = disabled || !isEnabled();
        const QColor border = !disabled && box.contains(m_hoverPosition) ? token.colorPrimary : token.colorBorder;
        AntStyleBase::drawCrispRoundedRect(&painter, box, QPen(border, token.lineWidth),
            disabled ? token.colorBgContainerDisabled : token.colorBgContainer, token.borderRadiusSM, token.borderRadiusSM);
        const QColor mark = disabled ? AntFieldStyle::mutedText() : token.colorPrimary;
        if (partial)
        {
            painter.fillRect(box.adjusted(4, 4, -4, -4), mark);
        }
        else if (checked)
        {
            if (!disabled)
                AntStyleBase::drawCrispRoundedRect(&painter, box, Qt::NoPen,
                    token.colorPrimary, token.borderRadiusSM, token.borderRadiusSM);
            AntIconPainter::drawIcon(painter, Ant::IconType::Check,
                                     QRectF(box).adjusted(3, 3, -3, -3),
                                     disabled ? mark : token.colorTextLightSolid);
        }
    };

    auto drawPanel = [&](const PanelLayout& layout, const QStringList& items, const QStringList& selectedItems) {
        const QRect rect = layout.panelRect;
        AntStyleBase::drawCrispRoundedRect(&painter, rect, QPen(token.colorBorder, token.lineWidth),
            token.colorBgContainer, token.borderRadiusLG, token.borderRadiusLG);

        painter.fillRect(rect.left() + 1, rect.top() + kHeaderHeight, rect.width() - 2,
                         token.lineWidth, token.colorSplit);
        const bool hasSelection = !selectedItems.isEmpty();
        const bool allSelected = !items.isEmpty() && selectedItems.size() >= items.size();
        drawCheckBox(QRect(rect.left() + 13, rect.top() + 12, 16, 16), hasSelection,
                     hasSelection && !allSelected, items.isEmpty());
        AntIconSvgRenderer::drawIcon(painter, QStringLiteral("DownOutlined"),
                                     QRectF(rect.left() + 34, 14, 12, 12), token.colorText);
        QFont headerFont = painter.font();
        headerFont.setPixelSize(token.fontSize);
        painter.setFont(headerFont);
        painter.setPen(token.colorText);
        const QString countText = (hasSelection ? QString::number(selectedItems.size()) + QLatin1Char('/') : QString())
            + QString::number(items.size()) + (items.size() > 1 ? tr(" items") : tr(" item"));
        painter.drawText(QRect(rect.left() + 51, rect.top(), rect.width() - 63, kHeaderHeight),
                         Qt::AlignVCenter | Qt::AlignLeft, countText);

        for (const RowLayout& rowLayout : layout.visibleRows)
        {
            const int itemIndex = rowLayout.itemIndex;
            const QRect row = rowLayout.rowRect;
            const bool selected = selectedItems.contains(items.at(itemIndex));
            const bool hovered = isEnabled() && row.contains(m_hoverPosition);
            if (selected || hovered)
            {
                const QColor background = selected
                    ? (hovered ? token.colorPrimaryBgHover : token.colorPrimaryBg)
                    : token.colorFillTertiary;
                painter.fillRect(row.adjusted(1, 0, -1, 0).intersected(rect.adjusted(1, 1, -1, -1)), background);
            }
            drawCheckBox(rowLayout.checkRect, selected);
            painter.setPen(isEnabled() ? token.colorText : AntFieldStyle::mutedText());
            const QRect textRect = row.adjusted(37, 0, -13, 0);
            painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft,
                             painter.fontMetrics().elidedText(items.at(itemIndex), Qt::ElideRight, textRect.width()));
        }

        if (layout.hasScrollBar)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(token.colorFillSecondary);
            painter.drawRoundedRect(layout.scrollTrackRect, 2, 2);
            painter.setBrush(token.colorTextDisabled);
            painter.drawRoundedRect(layout.scrollThumbRect, 2, 2);
        }
    };

    drawPanel(panelLayout(true), m_sourceItemsData, m_selectedSourceItems);
    drawPanel(panelLayout(false), m_targetItemsData, m_selectedTargetItems);
}

void AntTransfer::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint previous = m_hoverPosition;
    m_hoverPosition = event->pos();
    for (bool source : {true, false})
    {
        const auto dirtyAt = [&](const QPoint& point) {
            if (headerCheckRect(source).contains(point))
                return headerCheckRect(source);
            return rowRectForIndex(source, rowAt(point, source));
        };
        const QRect dirty = dirtyAt(previous).united(dirtyAt(m_hoverPosition));
        if (!dirty.isEmpty())
            update(dirty);
    }
    QWidget::mouseMoveEvent(event);
}

void AntTransfer::leaveEvent(QEvent* event)
{
    m_hoverPosition = QPoint(-1, -1);
    update();
    QWidget::leaveEvent(event);
}

void AntTransfer::mousePressEvent(QMouseEvent* event)
{
    if (!isEnabled() || event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    const QPoint pos = event->pos();
    if (headerCheckRect(true).contains(pos))
    {
        togglePanelSelection(true);
        event->accept();
        return;
    }
    if (headerCheckRect(false).contains(pos))
    {
        togglePanelSelection(false);
        event->accept();
        return;
    }

    const int sourceRow = rowAt(pos, true);
    if (sourceRow >= 0)
    {
        const QString item = m_sourceItemsData.at(sourceRow);
        if (m_selectedSourceItems.contains(item))
        {
            m_selectedSourceItems.removeAll(item);
        }
        else
        {
            m_selectedSourceItems.append(item);
        }
        updateButtons();
        updateTransferRegion(headerRect(true).united(rowRectForIndex(true, sourceRow)).united(buttonRect(true)),
                             QStringLiteral("selection"),
                             true);
        event->accept();
        return;
    }

    const int targetRow = rowAt(pos, false);
    if (targetRow >= 0)
    {
        const QString item = m_targetItemsData.at(targetRow);
        if (m_selectedTargetItems.contains(item))
        {
            m_selectedTargetItems.removeAll(item);
        }
        else
        {
            m_selectedTargetItems.append(item);
        }
        updateButtons();
        updateTransferRegion(headerRect(false).united(rowRectForIndex(false, targetRow)).united(buttonRect(false)),
                             QStringLiteral("selection"),
                             true);
        event->accept();
        return;
    }

    if (buttonRect(true).contains(pos) && !m_selectedSourceItems.isEmpty())
    {
        doTransfer(true);
        event->accept();
        return;
    }

    if (buttonRect(false).contains(pos) && !m_selectedTargetItems.isEmpty())
    {
        doTransfer(false);
        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

void AntTransfer::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        for (auto* menu : {m_sourceMenu, m_targetMenu})
        {
            if (!isEnabled())
                menu->setOpen(false);
            menu->target()->setVisible(isEnabled());
        }
    }
    QWidget::changeEvent(event);
}

void AntTransfer::resizeEvent(QResizeEvent* event)
{
    invalidatePanelLayouts();
    QWidget::resizeEvent(event);
}

void AntTransfer::wheelEvent(QWheelEvent* event)
{
    const QPoint pos = antEventPositionPoint(event);
    const bool inSource = panelRect(true).contains(pos);
    const bool inTarget = panelRect(false).contains(pos);
    if (!inSource && !inTarget)
    {
        QWidget::wheelEvent(event);
        return;
    }

    const bool sourcePanel = inSource;
    int steps = -event->angleDelta().y() / 120;
    if (steps == 0 && event->pixelDelta().y() != 0)
    {
        steps = event->pixelDelta().y() > 0 ? -1 : 1;
    }
    if (steps == 0)
    {
        QWidget::wheelEvent(event);
        return;
    }

    const int before = scrollOffset(sourcePanel);
    setScrollOffset(sourcePanel, before + steps);
    if (before != scrollOffset(sourcePanel))
    {
        updateTransferRegion(panelRect(sourcePanel), QStringLiteral("scroll"), false, true);
        event->accept();
        return;
    }
    QWidget::wheelEvent(event);
}

void AntTransfer::doTransfer(bool toTarget)
{
    QStringList fromItems = toTarget ? m_sourceItemsData : m_targetItemsData;
    QStringList toItems = toTarget ? m_targetItemsData : m_sourceItemsData;
    QStringList& selectedItems = toTarget ? m_selectedSourceItems : m_selectedTargetItems;

    for (const QString& item : std::as_const(selectedItems))
    {
        if (fromItems.removeOne(item))
        {
            toItems.append(item);
        }
    }
    selectedItems.clear();
    if (toTarget)
    {
        m_sourceItemsData = fromItems;
        m_targetItemsData = toItems;
        invalidatePanelLayout(true);
        invalidatePanelLayout(false);
    }
    else
    {
        m_targetItemsData = fromItems;
        m_sourceItemsData = toItems;
        invalidatePanelLayout(false);
        invalidatePanelLayout(true);
    }
    setScrollOffset(true, m_sourceScrollOffset);
    setScrollOffset(false, m_targetScrollOffset);
    updateButtons();
    updateTransferRegion(panelRect(true).united(panelRect(false)).united(buttonColumnRect()),
                         QStringLiteral("transfer"),
                         false,
                         true);
    Q_EMIT itemsChanged();
}

void AntTransfer::updateButtons()
{
    m_toTargetBtn->setEnabled(!m_selectedSourceItems.isEmpty());
    m_toSourceBtn->setEnabled(!m_selectedTargetItems.isEmpty());
    m_sourceEmpty->setVisible(m_sourceItemsData.isEmpty());
    m_targetEmpty->setVisible(m_targetItemsData.isEmpty());
    const auto updateMenu = [this](AntDropdown* menu, bool all) {
        const QString toggle = all ? tr("Deselect all data") : tr("Select all data");
        if (menu->itemLabels().value(0) != toggle)
        {
            AntMenuItem select;
            select.key = QStringLiteral("all");
            select.label = toggle;
            AntMenuItem invert;
            invert.key = QStringLiteral("invert");
            invert.label = tr("Invert current page");
            menu->setItems({select, invert});
        }
    };
    updateMenu(m_sourceMenu, !m_sourceItemsData.isEmpty() && m_selectedSourceItems.size() == m_sourceItemsData.size());
    updateMenu(m_targetMenu, !m_targetItemsData.isEmpty() && m_selectedTargetItems.size() == m_targetItemsData.size());
}

int AntTransfer::rowAt(const QPoint& pos, bool sourcePanel) const
{
    const PanelLayout& layout = panelLayout(sourcePanel);
    if (!layout.bodyRect.contains(pos))
    {
        return -1;
    }
    for (const RowLayout& row : layout.visibleRows)
    {
        if (row.rowRect.contains(pos))
        {
            return row.itemIndex;
        }
    }
    return -1;
}

QRect AntTransfer::panelRect(bool sourcePanel) const
{
    return panelLayout(sourcePanel).panelRect;
}

QRect AntTransfer::headerRect(bool sourcePanel) const
{
    return panelLayout(sourcePanel).headerRect;
}

QRect AntTransfer::headerCheckRect(bool sourcePanel) const
{
    return panelLayout(sourcePanel).headerCheckRect;
}

QRect AntTransfer::rowRectForIndex(bool sourcePanel, int itemIndex) const
{
    const PanelLayout& layout = panelLayout(sourcePanel);
    for (const RowLayout& row : layout.visibleRows)
    {
        if (row.itemIndex == itemIndex)
        {
            return row.rowRect.adjusted(0, -1, 0, 1).intersected(layout.panelRect);
        }
    }
    return QRect();
}

QRect AntTransfer::buttonRect(bool toTarget) const
{
    return QRect(kPanelWidth + 8, toTarget ? 74 : 102, 24, 24);
}

QRect AntTransfer::buttonColumnRect() const
{
    return QRect(kPanelWidth, 0, kButtonColumnWidth, kPanelHeight);
}

int AntTransfer::visibleRowCount() const
{
    return (kPanelHeight - kHeaderHeight) / kRowHeight;
}

int AntTransfer::maxScrollOffset(bool sourcePanel) const
{
    const int count = panelItems(sourcePanel).size();
    return std::max(0, count - visibleRowCount());
}

int AntTransfer::scrollOffset(bool sourcePanel) const
{
    return sourcePanel ? m_sourceScrollOffset : m_targetScrollOffset;
}

void AntTransfer::setScrollOffset(bool sourcePanel, int offset)
{
    offset = std::clamp(offset, 0, maxScrollOffset(sourcePanel));
    if (sourcePanel)
    {
        if (m_sourceScrollOffset == offset)
        {
            return;
        }
        m_sourceScrollOffset = offset;
    }
    else
    {
        if (m_targetScrollOffset == offset)
        {
            return;
        }
        m_targetScrollOffset = offset;
    }
    invalidatePanelLayout(sourcePanel);
}

void AntTransfer::togglePanelSelection(bool sourcePanel, bool invert)
{
    const QStringList items = panelItems(sourcePanel);
    QStringList& selectedItems = sourcePanel ? m_selectedSourceItems : m_selectedTargetItems;
    if (invert)
    {
        const QSet<QString> previous(selectedItems.cbegin(), selectedItems.cend());
        selectedItems.clear();
        for (const auto& item : items)
            if (!previous.contains(item))
                selectedItems.append(item);
    }
    else
    {
        selectedItems = selectedItems.size() >= items.size() ? QStringList() : items;
    }
    updateButtons();
    updateTransferRegion(panelRect(sourcePanel).united(buttonRect(sourcePanel)),
                         QStringLiteral("panelSelection"),
                         false,
                         true);
}

const QStringList& AntTransfer::panelItems(bool sourcePanel) const
{
    return sourcePanel ? m_sourceItemsData : m_targetItemsData;
}

const AntTransfer::PanelLayout& AntTransfer::panelLayout(bool sourcePanel) const
{
    PanelLayout& layout = sourcePanel ? m_sourceLayout : m_targetLayout;
    const QStringList& items = panelItems(sourcePanel);
    const int offset = scrollOffset(sourcePanel);
    if (layout.valid
        && layout.sourcePanel == sourcePanel
        && layout.widgetSize == size()
        && layout.itemCount == items.size()
        && layout.scrollOffset == offset)
    {
        ++m_layoutCacheHitCount;
        syncTransferPerfCounters();
        return layout;
    }

    layout.sourcePanel = sourcePanel;
    layout.widgetSize = size();
    layout.itemCount = items.size();
    layout.scrollOffset = offset;
    layout.panelRect = sourcePanel
        ? QRect(0, 0, kPanelWidth, kPanelHeight)
        : QRect(kPanelWidth + kButtonColumnWidth, 0, kPanelWidth, kPanelHeight);
    layout.headerRect = QRect(layout.panelRect.left(), layout.panelRect.top(), layout.panelRect.width(), kHeaderHeight);
    layout.headerCheckRect = QRect(layout.panelRect.left() + 8, layout.panelRect.top() + 8, 24, 24);
    layout.bodyRect = layout.panelRect.adjusted(0, kHeaderHeight, 0, 0);
    layout.visibleRows.clear();

    const int visible = std::max(0, std::min(visibleRowCount(), layout.itemCount - offset));
    layout.visibleRows.reserve(visible);
    for (int i = 0; i < visible; ++i)
    {
        RowLayout row;
        row.itemIndex = offset + i;
        row.rowRect = QRect(layout.panelRect.left(),
                            layout.panelRect.top() + kHeaderHeight + 1 + i * kRowHeight,
                            layout.panelRect.width(),
                            kRowHeight);
        row.checkRect = QRect(row.rowRect.left() + 13, row.rowRect.top() + 8, 16, 16);
        layout.visibleRows.append(row);
    }

    layout.hasScrollBar = layout.itemCount > visibleRowCount();
    layout.scrollTrackRect = QRect();
    layout.scrollThumbRect = QRect();
    if (layout.hasScrollBar)
    {
        layout.scrollTrackRect = QRect(layout.panelRect.right() - 9,
                                       layout.panelRect.top() + kHeaderHeight + 8,
                                       4,
                                       layout.panelRect.height() - kHeaderHeight - 16);
        const int thumbH = std::max(30, layout.scrollTrackRect.height() * visibleRowCount() / std::max(1, layout.itemCount));
        const int maxOffset = maxScrollOffset(sourcePanel);
        const int thumbTravel = std::max(0, layout.scrollTrackRect.height() - thumbH);
        const int thumbY = layout.scrollTrackRect.top() + (maxOffset <= 0 ? 0 : thumbTravel * offset / maxOffset);
        layout.scrollThumbRect = QRect(layout.scrollTrackRect.left(), thumbY, layout.scrollTrackRect.width(), thumbH);
    }

    layout.valid = true;
    ++m_layoutBuildCount;
    syncTransferPerfCounters();
    return layout;
}

void AntTransfer::invalidatePanelLayout(bool sourcePanel) const
{
    PanelLayout& layout = sourcePanel ? m_sourceLayout : m_targetLayout;
    layout.valid = false;
    syncTransferPerfCounters();
}

void AntTransfer::invalidatePanelLayouts() const
{
    m_sourceLayout.valid = false;
    m_targetLayout.valid = false;
    syncTransferPerfCounters();
}

void AntTransfer::updateTransferRegion(const QRect& dirty, const QString& mode, bool rowScoped, bool panelScoped)
{
    QRect updateRect = dirty;
    if (!updateRect.isValid() || updateRect.isEmpty())
    {
        updateRect = rect();
    }
    ++m_regionUpdateCount;
    if (rowScoped)
    {
        ++m_rowRegionUpdateCount;
    }
    if (panelScoped)
    {
        ++m_panelRegionUpdateCount;
    }
    setProperty("antTransferLastUpdateMode", mode);
    syncTransferPerfCounters();
    update(updateRect);
}

void AntTransfer::syncTransferPerfCounters() const
{
    auto* self = const_cast<AntTransfer*>(this);
    self->setProperty("antTransferLayoutBuildCount", m_layoutBuildCount);
    self->setProperty("antTransferLayoutCacheHitCount", m_layoutCacheHitCount);
    self->setProperty("antTransferRegionUpdateCount", m_regionUpdateCount);
    self->setProperty("antTransferRowRegionUpdateCount", m_rowRegionUpdateCount);
    self->setProperty("antTransferPanelRegionUpdateCount", m_panelRegionUpdateCount);
}
