#include "AntPagination.h"

#include <QEvent>
#include <QIntValidator>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

#include <algorithm>
#include <cmath>
#include <limits>

#include "../styles/AntPaginationStyle.h"
#include "core/AntLocale.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"

namespace
{
int clampToPublicInt(qint64 value)
{
    return static_cast<int>(std::clamp(value,
                                       static_cast<qint64>(std::numeric_limits<int>::min()),
                                       static_cast<qint64>(std::numeric_limits<int>::max())));
}
} // namespace

AntPagination::AntPagination(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntPaginationStyle>(this);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    ensureQuickJumperEdit();
    connect(antLocale, &AntLocale::languageChanged, this, [this]() {
        updatePaginationGeometry();
        update();
    });
    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidatePageItems();
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        syncQuickJumperEdit();
        update();
    });
    syncQuickJumperEdit();
    syncPaginationPerfCounters();
}

int AntPagination::current() const { return m_current; }

void AntPagination::setCurrent(int current)
{
    const int next = std::clamp(current, 1, std::max(1, pageCount()));
    if (m_current == next)
    {
        return;
    }
    m_current = next;
    updatePaginationGeometry();
    update();
    Q_EMIT currentChanged(m_current);
    Q_EMIT change(m_current, m_pageSize);
}

int AntPagination::pageSize() const { return m_pageSize; }

void AntPagination::setPageSize(int pageSize)
{
    pageSize = std::max(1, pageSize);
    if (m_pageSize == pageSize)
    {
        return;
    }
    m_pageSize = pageSize;
    normalizeCurrent();
    updatePaginationGeometry();
    update();
    Q_EMIT pageSizeChanged(m_pageSize);
    Q_EMIT showSizeChange(m_current, m_pageSize);
    Q_EMIT change(m_current, m_pageSize);
}

int AntPagination::total() const { return m_total; }

void AntPagination::setTotal(int total)
{
    total = std::max(0, total);
    if (m_total == total)
    {
        return;
    }
    m_total = total;
    normalizeCurrent();
    updatePaginationGeometry();
    update();
    Q_EMIT totalChanged(m_total);
}

bool AntPagination::isDisabled() const { return m_disabled; }

void AntPagination::setDisabled(bool disabled)
{
    if (isEnabled() != !disabled)
    {
        QWidget::setEnabled(!disabled);
    }
    syncDisabledState(disabled);
}

void AntPagination::syncDisabledState(bool disabled)
{
    if (m_disabled == disabled)
    {
        return;
    }
    m_disabled = disabled;
    invalidatePageItems();
    syncQuickJumperEdit();
    update();
    Q_EMIT disabledChanged(m_disabled);
}

bool AntPagination::isSimple() const { return m_simple; }

void AntPagination::setSimple(bool simple)
{
    if (m_simple == simple)
    {
        return;
    }
    m_simple = simple;
    updatePaginationGeometry();
    update();
    Q_EMIT simpleChanged(m_simple);
}

bool AntPagination::isShowLessItems() const { return m_showLessItems; }

void AntPagination::setShowLessItems(bool show)
{
    if (m_showLessItems == show)
    {
        return;
    }
    m_showLessItems = show;
    updatePaginationGeometry();
    update();
    Q_EMIT showLessItemsChanged(m_showLessItems);
}

bool AntPagination::isShowTotal() const { return m_showTotal; }

void AntPagination::setShowTotal(bool show)
{
    if (m_showTotal == show)
    {
        return;
    }
    m_showTotal = show;
    updatePaginationGeometry();
    update();
    Q_EMIT showTotalChanged(m_showTotal);
}

bool AntPagination::isShowQuickJumper() const { return m_showQuickJumper; }

void AntPagination::setShowQuickJumper(bool show)
{
    if (m_showQuickJumper == show)
    {
        return;
    }
    m_showQuickJumper = show;
    updatePaginationGeometry();
    update();
    Q_EMIT showQuickJumperChanged(m_showQuickJumper);
}

bool AntPagination::isShowSizeChanger() const { return m_showSizeChanger; }

void AntPagination::setShowSizeChanger(bool show)
{
    if (m_showSizeChanger == show)
    {
        return;
    }
    m_showSizeChanger = show;
    updatePaginationGeometry();
    update();
    Q_EMIT showSizeChangerChanged(m_showSizeChanger);
}

Ant::Size AntPagination::size() const { return m_size; }

void AntPagination::setSize(Ant::Size size)
{
    if (m_size == size)
    {
        return;
    }
    m_size = size;
    updatePaginationGeometry();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT paginationSizeChanged(m_size);
}

int AntPagination::pageCount() const
{
    const qint64 total = m_total;
    const qint64 pageSize = m_pageSize;
    const qint64 count = (total + pageSize - 1) / pageSize;
    return static_cast<int>(std::max<qint64>(1, count));
}

QSize AntPagination::sizeHint() const
{
    const auto items = pageItems();
    int width = antTheme->tokens().paddingXS;
    for (const auto& item : items)
    {
        width = std::max(width, item.rect.right() + antTheme->tokens().paddingXS);
    }
    return QSize(width, itemSize());
}

QSize AntPagination::minimumSizeHint() const
{
    return QSize(160, itemSize());
}

void AntPagination::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntPagination::mouseMoveEvent(QMouseEvent* event)
{
    const int index = itemAt(event->pos());
    if (m_hoveredIndex != index)
    {
        const int previous = m_hoveredIndex;
        m_hoveredIndex = index;
        updateItemStateRegion(previous, m_hoveredIndex);
    }
    QWidget::mouseMoveEvent(event);
}

void AntPagination::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        const int index = itemAt(event->pos());
        const auto items = pageItems();
        if (index >= 0 && index < items.size())
        {
            activateItem(items.at(index));
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void AntPagination::leaveEvent(QEvent* event)
{
    if (m_hoveredIndex != -1)
    {
        const int previous = m_hoveredIndex;
        m_hoveredIndex = -1;
        updateItemStateRegion(previous, m_hoveredIndex);
    }
    QWidget::leaveEvent(event);
}

void AntPagination::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Left)
    {
        setCurrent(clampToPublicInt(static_cast<qint64>(m_current) - 1));
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Right)
    {
        setCurrent(clampToPublicInt(static_cast<qint64>(m_current) + 1));
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntPagination::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    syncQuickJumperEdit();
}

void AntPagination::changeEvent(QEvent* event)
{
    if (event && event->type() == QEvent::EnabledChange)
    {
        syncDisabledState(!isEnabled());
    }
    else if (event && (event->type() == QEvent::FontChange ||
                  event->type() == QEvent::ApplicationFontChange ||
                  event->type() == QEvent::StyleChange ||
                  event->type() == QEvent::LayoutDirectionChange))
    {
        updatePaginationGeometry();
    }
    QWidget::changeEvent(event);
}

QVector<AntPagination::PageItem> AntPagination::pageItems() const
{
    if (m_pageItemsCacheValid && m_pageItemsCacheRevision == m_pageItemsRevision)
    {
        ++m_pageItemsCacheHitCount;
        syncPaginationPerfCounters();
        return m_cachedPageItems;
    }

    const auto& token = antTheme->tokens();
    QVector<PageItem> items;
    const int size = itemSize();
    const int spacing = itemSpacing();
    int x = token.paddingXS;
    auto append = [&](ItemKind kind, int page, const QString& text, bool enabled = true, bool active = false, int width = 0) {
        PageItem item;
        item.kind = kind;
        item.page = page;
        item.text = text;
        item.enabled = enabled && !m_disabled;
        item.active = active;
        item.rect = QRect(x, 0, width > 0 ? width : size, size);
        items.append(item);
        x += item.rect.width() + spacing;
    };

    if (m_showTotal)
    {
        const QString totalText = QStringLiteral("Total %1 items").arg(m_total);
        QFont f = font();
        f.setPixelSize(fontSize());
        append(ItemKind::Text, 0, totalText, false, false, QFontMetrics(f).horizontalAdvance(totalText) + token.paddingSM);
    }

    append(ItemKind::Prev, clampToPublicInt(static_cast<qint64>(m_current) - 1), QString(), m_current > 1);
    if (m_simple)
    {
        QFont f = font();
        f.setPixelSize(fontSize());
        const int separatorWidth = QFontMetrics(f).horizontalAdvance(QStringLiteral("/")) + token.paddingXS;
        const int totalWidth = QFontMetrics(f).horizontalAdvance(QString::number(pageCount())) + token.paddingXS;
        append(ItemKind::QuickJumper, m_current, QString::number(m_current), true, false, itemSize() * 2);
        append(ItemKind::Text, 0, QStringLiteral("/"), false, false, separatorWidth);
        append(ItemKind::Text, 0, QString::number(pageCount()), false, false, totalWidth);
    }
    else
    {
        const int count = pageCount();
        const int sibling = m_showLessItems ? 1 : 2;
        auto appendPage = [&](int page) {
            append(ItemKind::Page, page, QString::number(page), true, page == m_current);
        };

        appendPage(1);
        const int left = static_cast<int>(std::max<qint64>(2, static_cast<qint64>(m_current) - sibling));
        const int right = static_cast<int>(std::min<qint64>(static_cast<qint64>(count) - 1,
                                                           static_cast<qint64>(m_current) + sibling));
        if (left > 2)
        {
            append(ItemKind::JumpPrev,
                   static_cast<int>(std::max<qint64>(1, static_cast<qint64>(m_current) - 5)),
                   QString());
        }
        for (int page = left; page <= right; ++page)
        {
            appendPage(page);
        }
        if (right < count - 1)
        {
            append(ItemKind::JumpNext,
                   static_cast<int>(std::min<qint64>(count, static_cast<qint64>(m_current) + 5)),
                   QString());
        }
        if (count > 1)
        {
            appendPage(count);
        }
    }
    append(ItemKind::Next,
           clampToPublicInt(static_cast<qint64>(m_current) + 1),
           QString(),
           m_current < pageCount());

    if (m_showSizeChanger)
    {
        const QString suffix = antLocale->text(QStringLiteral("Pagination.itemsPerPage"));
        append(ItemKind::SizeChanger, 0, QStringLiteral("%1 %2").arg(m_pageSize).arg(suffix), true, false, itemSize() * 3);
    }
    if (m_showQuickJumper)
    {
        QFont f = font();
        f.setPixelSize(fontSize());
        const auto goTo = antLocale->text(QStringLiteral("Pagination.jumpTo"));
        const auto page = antLocale->text(QStringLiteral("Pagination.page"));
        const int goToWidth = QFontMetrics(f).horizontalAdvance(goTo) + token.paddingXS;
        const int pageWidth = QFontMetrics(f).horizontalAdvance(page) + token.paddingXS;
        append(ItemKind::Text, 0, goTo, false, false, goToWidth);
        append(ItemKind::QuickJumper, pageCount(), QString(), true, false, itemSize() + token.paddingLG);
        append(ItemKind::Text, 0, page, false, false, pageWidth);
    }
    m_cachedPageItems = items;
    m_pageItemsCacheRevision = m_pageItemsRevision;
    m_pageItemsCacheValid = true;
    ++m_pageItemsBuildCount;
    syncPaginationPerfCounters();
    return m_cachedPageItems;
}

int AntPagination::itemAt(const QPoint& pos) const
{
    const auto items = pageItems();
    for (int i = 0; i < items.size(); ++i)
    {
        if (items.at(i).rect.contains(pos) && items.at(i).enabled)
        {
            return i;
        }
    }
    return -1;
}

int AntPagination::itemSize() const
{
    const auto& token = antTheme->tokens();
    switch (m_size)
    {
    case Ant::Size::Large:
        return token.controlHeightLG;
    case Ant::Size::Small:
        return token.controlHeightSM;
    case Ant::Size::Middle:
    default:
        return token.controlHeight;
    }
}

int AntPagination::itemSpacing() const
{
    return m_size == Ant::Size::Small ? antTheme->tokens().paddingXXS : antTheme->tokens().marginXS;
}

int AntPagination::fontSize() const
{
    return m_size == Ant::Size::Small ? antTheme->tokens().fontSizeSM : antTheme->tokens().fontSize;
}

QColor AntPagination::itemTextColor(const PageItem& item, bool hovered) const
{
    const auto& token = antTheme->tokens();
    if (!item.enabled && item.kind != ItemKind::Text)
    {
        return token.colorTextDisabled;
    }
    if (item.active || hovered)
    {
        return token.colorPrimary;
    }
    if (item.kind == ItemKind::Text)
    {
        return token.colorTextSecondary;
    }
    return token.colorText;
}

QColor AntPagination::itemBackgroundColor(const PageItem& item, bool hovered) const
{
    const auto& token = antTheme->tokens();
    if (item.kind == ItemKind::Text)
    {
        return Qt::transparent;
    }
    if (item.active)
    {
        return m_disabled ? token.colorBgContainerDisabled : token.colorBgContainer;
    }
    return hovered ? token.colorFillQuaternary : token.colorBgContainer;
}

void AntPagination::activateItem(const PageItem& item)
{
    if (!item.enabled || item.kind == ItemKind::Text)
    {
        return;
    }
    if (item.kind == ItemKind::SizeChanger)
    {
        const int next = m_pageSize == 10 ? 20 : (m_pageSize == 20 ? 50 : 10);
        setPageSize(next);
        return;
    }
    if (item.kind == ItemKind::QuickJumper && item.text.isEmpty())
    {
        syncQuickJumperEdit();
        if (m_quickJumperEdit && m_quickJumperEdit->isVisible())
        {
            m_quickJumperEdit->setFocus(Qt::MouseFocusReason);
            m_quickJumperEdit->selectAll();
        }
        return;
    }
    setCurrent(item.page);
}

void AntPagination::normalizeCurrent()
{
    m_current = std::clamp(m_current, 1, std::max(1, pageCount()));
}

void AntPagination::updatePaginationGeometry()
{
    invalidatePageItems();
    updateGeometry();
    syncQuickJumperEdit();
}

void AntPagination::invalidatePageItems()
{
    ++m_pageItemsRevision;
    if (m_pageItemsRevision == 0)
    {
        m_pageItemsRevision = 1;
    }
    m_pageItemsCacheValid = false;
}

QRect AntPagination::itemDirtyRect(int itemIndex) const
{
    const auto items = pageItems();
    if (itemIndex < 0 || itemIndex >= items.size())
    {
        return {};
    }
    return items.at(itemIndex).rect.adjusted(-2, -2, 2, 2).intersected(rect());
}

void AntPagination::updateItemStateRegion(int oldIndex, int newIndex)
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
    syncPaginationPerfCounters();
    update(dirty);
}

void AntPagination::syncPaginationPerfCounters() const
{
    auto* self = const_cast<AntPagination*>(this);
    self->setProperty("antPaginationPageItemsCacheHitCount", m_pageItemsCacheHitCount);
    self->setProperty("antPaginationPageItemsBuildCount", m_pageItemsBuildCount);
    self->setProperty("antPaginationScopedItemUpdateCount", m_scopedItemUpdateCount);
}

void AntPagination::ensureQuickJumperEdit()
{
    if (m_quickJumperEdit)
    {
        return;
    }

    m_quickJumperEdit = new QLineEdit(this);
    m_quickJumperEdit->setObjectName(QStringLiteral("AntPaginationQuickJumper"));
    m_quickJumperEdit->setFrame(false);
    m_quickJumperEdit->setAlignment(Qt::AlignCenter);
    m_quickJumperEdit->setClearButtonEnabled(false);
    m_quickJumperEdit->setAttribute(Qt::WA_TranslucentBackground, true);
    m_quickJumperEdit->setAutoFillBackground(false);
    m_quickJumperEdit->setMouseTracking(true);

    m_quickJumperValidator = new QIntValidator(1, std::numeric_limits<int>::max(), m_quickJumperEdit);
    m_quickJumperEdit->setValidator(m_quickJumperValidator);

    connect(m_quickJumperEdit, &QLineEdit::returnPressed, this, &AntPagination::submitQuickJumper);
    connect(m_quickJumperEdit, &QLineEdit::editingFinished, this, &AntPagination::submitQuickJumper);
    m_quickJumperEdit->hide();
}

QRect AntPagination::quickJumperInputRect() const
{
    const auto items = pageItems();
    QRect simpleRect;
    for (const auto& item : items)
    {
        if (item.kind != ItemKind::QuickJumper)
        {
            continue;
        }
        if (m_showQuickJumper && item.text.isEmpty())
        {
            return item.rect;
        }
        if (m_simple && simpleRect.isNull())
        {
            simpleRect = item.rect;
        }
    }
    return m_showQuickJumper ? QRect() : simpleRect;
}

void AntPagination::syncQuickJumperEdit()
{
    ensureQuickJumperEdit();
    if (!m_quickJumperEdit)
    {
        return;
    }

    const QRect inputRect = quickJumperInputRect();
    const bool visible = inputRect.isValid() && (m_showQuickJumper || m_simple);
    m_quickJumperEdit->setVisible(visible);
    if (!visible)
    {
        m_quickJumperEdit->clear();
        return;
    }

    const auto& token = antTheme->tokens();
    QFont f = font();
    f.setPixelSize(fontSize());
    m_quickJumperEdit->setFont(f);
    m_quickJumperEdit->setGeometry(inputRect);
    m_quickJumperEdit->setTextMargins(token.paddingXXS, 0, token.paddingXXS, 0);
    m_quickJumperEdit->setEnabled(!m_disabled);
    m_quickJumperEdit->raise();

    QPalette palette = m_quickJumperEdit->palette();
    palette.setColor(QPalette::Base, Qt::transparent);
    palette.setColor(QPalette::Text, m_disabled ? token.colorTextDisabled : token.colorText);
    palette.setColor(QPalette::PlaceholderText, token.colorTextPlaceholder);
    palette.setColor(QPalette::Highlight, token.colorPrimary);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    m_quickJumperEdit->setPalette(palette);
    m_quickJumperEdit->setAutoFillBackground(false);

    const bool simpleInput = m_simple && !m_showQuickJumper;
    if (simpleInput && !m_quickJumperEdit->hasFocus())
    {
        m_quickJumperEdit->setText(QString::number(m_current));
    }
}

void AntPagination::submitQuickJumper()
{
    if (!m_quickJumperEdit || m_disabled || !m_quickJumperEdit->isVisible() || (!m_showQuickJumper && !m_simple))
    {
        return;
    }

    bool ok = false;
    const int requestedPage = m_quickJumperEdit->text().trimmed().toInt(&ok);
    if (!ok)
    {
        if (m_simple && !m_showQuickJumper)
        {
            m_quickJumperEdit->setText(QString::number(m_current));
        }
        return;
    }

    setCurrent(std::clamp(requestedPage, 1, pageCount()));
    if (m_showQuickJumper)
    {
        m_quickJumperEdit->clear();
    }
    else
    {
        m_quickJumperEdit->setText(QString::number(m_current));
    }
}
