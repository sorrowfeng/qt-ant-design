#include "AntDescriptions.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <utility>
#include <QVBoxLayout>

#include "../styles/AntDescriptionsStyle.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"

namespace
{

// A single background shows through the one-pixel grid gaps. Painting
// individual outlines would double the width of shared cell borders.
class DescriptionsBody : public QWidget
{
public:
    explicit DescriptionsBody(AntDescriptions* owner)
        : QWidget(owner), m_owner(owner) {}

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (!m_owner->isBordered())
            return;
        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorSplit);
        painter.drawRoundedRect(rect(), token.borderRadiusLG, token.borderRadiusLG);
    }

private:
    AntDescriptions* m_owner;
};

class BorderedCell : public QWidget
{
public:
    BorderedCell(QWidget* parent, bool label)
        : QWidget(parent), m_label(label) {}

protected:
    void paintEvent(QPaintEvent*) override
    {
        const auto& token = antTheme->tokens();
        const int radius = qMax(0, token.borderRadiusLG - 1);
        QPainterPath clip;
        clip.addRoundedRect(parentWidget()->rect().translated(-pos()).adjusted(1, 1, -1, -1), radius, radius);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setClipPath(clip);
        painter.fillRect(rect(), m_label ? token.colorFillQuaternary : token.colorBgContainer);
    }

private:
    bool m_label;
};

QString displayLabel(const QString& text, bool bordered, bool vertical)
{
    return bordered || vertical || text.isEmpty() ? text : text + QStringLiteral(" :");
}

} // namespace

AntDescriptionsItem::AntDescriptionsItem(QWidget* parent)
    : QWidget(parent)
{
    hide();
}

AntDescriptionsItem::AntDescriptionsItem(const QString& label, const QString& content, QWidget* parent)
    : AntDescriptionsItem(parent)
{
    m_label = label;
    m_content = content;
}

QString AntDescriptionsItem::label() const { return m_label; }
void AntDescriptionsItem::setLabel(const QString& label)
{
    if (m_label == label) return;
    m_label = label;
    Q_EMIT labelChanged(m_label);
}

QString AntDescriptionsItem::content() const { return m_content; }
void AntDescriptionsItem::setContent(const QString& content)
{
    if (m_content == content) return;
    m_content = content;
    Q_EMIT contentChanged(m_content);
}

int AntDescriptionsItem::span() const { return m_span; }
void AntDescriptionsItem::setSpan(int span)
{
    span = qMax(1, span);
    if (m_span == span) return;
    m_span = span;
    Q_EMIT spanChanged(m_span);
}

QWidget* AntDescriptionsItem::contentWidget() const { return m_contentWidget.data(); }
void AntDescriptionsItem::setContentWidget(QWidget* widget)
{
    if (m_contentWidget == widget) return;
    if (m_contentWidget) m_contentWidget->setParent(nullptr);
    m_contentWidget = widget;
    if (m_contentWidget)
    {
        m_contentWidget->setParent(this);
        m_contentWidget->hide();
    }
    Q_EMIT contentChanged(m_content);
}

AntDescriptions::AntDescriptions(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntDescriptionsStyle>(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_root = new QVBoxLayout(this);
    m_root->setContentsMargins(0, 0, 0, 0);
    m_root->setSpacing(antTheme->tokens().paddingMD);

    m_header = new QWidget(this);
    auto* headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(12);
    m_titleLabel = new QLabel(m_header);
    m_extraLabel = new QLabel(m_header);
    m_titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    headerLayout->addWidget(m_titleLabel, 1);
    headerLayout->addWidget(m_extraLabel);

    m_body = new DescriptionsBody(this);
    m_body->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_grid = new QGridLayout(m_body);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setHorizontalSpacing(0);
    m_grid->setVerticalSpacing(0);

    m_root->addWidget(m_header);
    m_root->addWidget(m_body);

    rebuildLayout();
    rebuildGrid();
    updateTheme();
    syncDescriptionsPerfCounters();

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        updateTheme(false);
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
    });
}

QString AntDescriptions::title() const { return m_title; }
void AntDescriptions::setTitle(const QString& title)
{
    if (m_title == title) return;
    m_title = title;
    rebuildLayout();
    updateTheme();
    Q_EMIT titleChanged(m_title);
}

QString AntDescriptions::extra() const { return m_extra; }
void AntDescriptions::setExtra(const QString& extra)
{
    if (m_extra == extra) return;
    m_extra = extra;
    rebuildLayout();
    updateTheme();
    Q_EMIT extraChanged(m_extra);
}

int AntDescriptions::columnCount() const { return m_columnCount; }
void AntDescriptions::setColumnCount(int count)
{
    count = qMax(1, count);
    if (m_columnCount == count) return;
    m_columnCount = count;
    rebuildGrid();
    Q_EMIT columnCountChanged(m_columnCount);
}

bool AntDescriptions::isBordered() const { return m_bordered; }
void AntDescriptions::setBordered(bool bordered)
{
    if (m_bordered == bordered) return;
    m_bordered = bordered;
    rebuildGrid();
    update();
    Q_EMIT borderedChanged(m_bordered);
}

Ant::Variant AntDescriptions::variant() const
{
    return m_bordered ? Ant::Variant::Outlined : Ant::Variant::Borderless;
}
void AntDescriptions::setVariant(Ant::Variant variant)
{
    const bool bordered = variant != Ant::Variant::Borderless;
    if (m_bordered == bordered) return;
    m_bordered = bordered;
    rebuildGrid();
    update();
    Q_EMIT variantChanged(variant);
    Q_EMIT borderedChanged(m_bordered);
}

bool AntDescriptions::isVertical() const { return m_vertical; }
void AntDescriptions::setVertical(bool vertical)
{
    if (m_vertical == vertical) return;
    m_vertical = vertical;
    rebuildGrid();
    Q_EMIT verticalChanged(m_vertical);
}

QList<AntDescriptionsItem*> AntDescriptions::items() const { return m_items; }

void AntDescriptions::addItem(AntDescriptionsItem* item)
{
    if (!item || m_items.contains(item)) return;
    item->setParent(this);
    item->hide();
    m_items.append(item);
    connect(item, &AntDescriptionsItem::labelChanged, this, [this, item]() { updateItemLabel(item); });
    connect(item, &AntDescriptionsItem::contentChanged, this, [this, item]() { updateItemContent(item); });
    connect(item, &AntDescriptionsItem::spanChanged, this, [this]() { rebuildGrid(); });
    rebuildGrid();
}

AntDescriptionsItem* AntDescriptions::addItem(const QString& label, const QString& content, int span)
{
    auto* item = new AntDescriptionsItem(label, content, this);
    item->setSpan(span);
    addItem(item);
    return item;
}

void AntDescriptions::clearItems()
{
    for (AntDescriptionsItem* item : std::as_const(m_items))
    {
        if (item) item->deleteLater();
    }
    m_items.clear();
    rebuildGrid();
}

QSize AntDescriptions::sizeHint() const
{
    if (m_sizeHintCacheValid)
    {
        ++m_sizeHintCacheHitCount;
        syncDescriptionsPerfCounters();
        return m_cachedSizeHint;
    }

    const QSize bodyHint = m_body ? m_body->sizeHint() : QSize();
    const QSize headerHint = (m_header && !m_header->isHidden()) ? m_header->sizeHint() : QSize(0, 0);
    const int spacing = !headerHint.isEmpty() && !bodyHint.isEmpty() ? m_root->spacing() : 0;
    m_cachedSizeHint = QSize(qMax(bodyHint.width(), headerHint.width()), bodyHint.height() + headerHint.height() + spacing);
    m_sizeHintCacheValid = true;
    ++m_sizeHintCacheBuildCount;
    syncDescriptionsPerfCounters();
    return m_cachedSizeHint;
}

QSize AntDescriptions::minimumSizeHint() const
{
    return sizeHint();
}

bool AntDescriptions::event(QEvent* event)
{
    if (event->type() == QEvent::LayoutRequest)
    {
        invalidateSizeHintCache();
    }
    return QWidget::event(event);
}

void AntDescriptions::paintEvent(QPaintEvent* event) { Q_UNUSED(event) }

void AntDescriptions::resizeEvent(QResizeEvent* event) { QWidget::resizeEvent(event); }

void AntDescriptions::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        if (m_titleLabel && m_extraLabel)
        {
            updateTheme();
        }
    }
    else if (event->type() == QEvent::FontChange || event->type() == QEvent::ApplicationFontChange || event->type() == QEvent::StyleChange)
    {
        if (m_titleLabel && m_extraLabel)
        {
            updateTheme();
        }
    }
    QWidget::changeEvent(event);
}

void AntDescriptions::rebuildLayout()
{
    m_header->setVisible(!m_title.isEmpty() || !m_extra.isEmpty());
    m_titleLabel->setText(m_title);
    m_extraLabel->setText(m_extra);
    invalidateSizeHintCache();
    updateGeometry();
}

void AntDescriptions::rebuildGrid()
{
    for (const CellRecord& record : std::as_const(m_cellRecords))
    {
        if (record.item && record.item->contentWidget() && record.item->contentWidget()->parentWidget() == record.contentCell)
        {
            record.item->contentWidget()->setParent(record.item);
            record.item->contentWidget()->hide();
        }
    }
    m_cellRecords.clear();

    while (QLayoutItem* item = m_grid->takeAt(0))
    {
        if (QWidget* widget = item->widget())
        {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    const auto& token = antTheme->tokens();
    // Plain table cells retain their one-pixel top and inline insets.
    const int border = token.lineWidth;
    m_grid->setContentsMargins(border, border, border, m_bordered ? border : 0);
    m_grid->setHorizontalSpacing(m_bordered ? border : token.padding);
    m_grid->setVerticalSpacing(m_bordered ? border : token.padding + border);
    m_body->update();
    const int columns = qMax(1, m_columnCount);
    for (int i = 0; i < m_grid->columnCount(); ++i)
        m_grid->setColumnStretch(i, 0);

    int row = 0;
    int col = 0;
    int usedColumns = 0;

    for (AntDescriptionsItem* item : std::as_const(m_items))
    {
        if (!item) continue;
        int span = qMin(columns, qMax(1, item->span()));
        if (col + span > columns)
        {
            ++row;
            col = 0;
        }

        usedColumns = qMax(usedColumns, col + span);
        if (item == m_items.last())
            span = usedColumns - col;
        if (!m_bordered)
            m_grid->setColumnStretch(col, 1);

        QWidget* labelCell = buildLabelCell(item->label());
        QWidget* contentCell = buildContentCell(item);
        if (m_vertical)
        {
            m_grid->addWidget(labelCell, row * 2, col, 1, span);
            m_grid->addWidget(contentCell, row * 2 + 1, col, 1, span);
        }
        else if (m_bordered)
        {
            m_grid->addWidget(labelCell, row, col * 2, 1, 1);
            m_grid->addWidget(contentCell, row, col * 2 + 1, 1, span * 2 - 1);
        }
        else
        {
            auto* pair = new QWidget(m_body);
            auto* layout = new QHBoxLayout(pair);
            layout->setContentsMargins(0, 0, 0, 0);
            layout->setSpacing(0);
            layout->addWidget(labelCell, 0);
            layout->addWidget(contentCell, 1);
            m_grid->addWidget(pair, row, col, 1, span);
        }
        m_cellRecords.append({item,
                              labelCell,
                              labelCell->findChild<QLabel*>(QString(), Qt::FindDirectChildrenOnly),
                              contentCell,
                              item->contentWidget() ? nullptr
                                                    : contentCell->findChild<QLabel*>(QString(), Qt::FindDirectChildrenOnly)});

        col += span;
        if (col >= columns)
        {
            ++row;
            col = 0;
        }
    }

    ++m_gridRebuildCount;
    invalidateSizeHintCache();
    updateTheme();
    updateGeometry();
    syncDescriptionsPerfCounters();
}

void AntDescriptions::updateTheme(bool notifyGeometry)
{
    if (!m_titleLabel || !m_extraLabel)
    {
        return;
    }

    const auto& token = antTheme->tokens();

    QFont titleFont = font();
    titleFont.setPixelSize(token.fontSizeLG);
    titleFont.setWeight(QFont::DemiBold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setMinimumHeight(token.controlHeightSM);
    m_extraLabel->setFont(font());

    QPalette p1 = m_titleLabel->palette();
    p1.setColor(QPalette::WindowText, token.colorText);
    m_titleLabel->setPalette(p1);

    QPalette p2 = m_extraLabel->palette();
    p2.setColor(QPalette::WindowText, token.colorText);
    m_extraLabel->setPalette(p2);

    for (CellRecord& record : m_cellRecords)
    {
        const int x = m_bordered ? token.paddingLG : 0;
        const int y = m_bordered ? token.padding : 0;
        const int gap = !m_bordered && !m_vertical && !record.item->label().isEmpty() ? token.marginXS : 0;
        record.labelCell->layout()->setContentsMargins(x, y, x + gap, y);
        record.contentCell->layout()->setContentsMargins(x, y, x, y);
        record.labelCell->update();
        record.contentCell->update();
        const int minHeight = qRound(token.fontSize * token.lineHeight);
        QFont cellFont = font();
        cellFont.setPixelSize(token.fontSize);
        if (record.labelLabel)
        {
            record.labelLabel->setFont(cellFont);
            record.labelLabel->setMinimumHeight(minHeight);
            QPalette p = record.labelLabel->palette();
            p.setColor(QPalette::WindowText, m_bordered ? token.colorTextSecondary : token.colorTextTertiary);
            record.labelLabel->setPalette(p);
        }
        if (record.contentLabel)
        {
            record.contentLabel->setFont(cellFont);
            record.contentLabel->setMinimumHeight(minHeight);
            QPalette p = record.contentLabel->palette();
            p.setColor(QPalette::WindowText, token.colorText);
            record.contentLabel->setPalette(p);
        }
    }

    invalidateSizeHintCache();
    if (notifyGeometry)
    {
        updateGeometry();
    }
    update();
    syncDescriptionsPerfCounters();
}

void AntDescriptions::updateItemLabel(AntDescriptionsItem* item)
{
    for (CellRecord& record : m_cellRecords)
    {
        if (record.item == item && record.labelLabel)
        {
            record.labelLabel->setText(displayLabel(item->label(), m_bordered, m_vertical));
            if (!m_bordered && !m_vertical)
                record.labelCell->layout()->setContentsMargins(0, 0, item->label().isEmpty() ? 0 : antTheme->tokens().marginXS, 0);
            ++m_itemTextUpdateCount;
            invalidateSizeHintCache();
            updateGeometry();
            if (record.labelCell)
            {
                record.labelCell->update();
            }
            syncDescriptionsPerfCounters();
            return;
        }
    }
    rebuildGrid();
}

void AntDescriptions::updateItemContent(AntDescriptionsItem* item)
{
    for (CellRecord& record : m_cellRecords)
    {
        if (record.item != item)
        {
            continue;
        }

        if (item->contentWidget() || !record.contentLabel)
        {
            rebuildGrid();
            return;
        }

        record.contentLabel->setText(item->content());
        ++m_itemTextUpdateCount;
        invalidateSizeHintCache();
        updateGeometry();
        if (record.contentCell)
        {
            record.contentCell->update();
        }
        syncDescriptionsPerfCounters();
        return;
    }
    rebuildGrid();
}

void AntDescriptions::invalidateSizeHintCache()
{
    m_sizeHintCacheValid = false;
}

void AntDescriptions::syncDescriptionsPerfCounters() const
{
    auto* self = const_cast<AntDescriptions*>(this);
    self->setProperty("antDescriptionsGridRebuildCount", m_gridRebuildCount);
    self->setProperty("antDescriptionsItemTextUpdateCount", m_itemTextUpdateCount);
    self->setProperty("antDescriptionsSizeHintCacheHitCount", m_sizeHintCacheHitCount);
    self->setProperty("antDescriptionsSizeHintBuildCount", m_sizeHintCacheBuildCount);
}

QWidget* AntDescriptions::buildLabelCell(const QString& text)
{
    const auto& token = antTheme->tokens();
    QWidget* cell = m_bordered
        ? new BorderedCell(m_body, true)
        : new QWidget(m_body);
    auto* layout = new QVBoxLayout(cell);
    layout->setContentsMargins(token.paddingLG, token.padding, token.paddingLG, token.padding);
    layout->setSpacing(0);
    auto* label = new QLabel(displayLabel(text, m_bordered, m_vertical), cell);
    label->setWordWrap(m_bordered || m_vertical);
    layout->addWidget(label, 0, Qt::AlignVCenter);
    return cell;
}

QWidget* AntDescriptions::buildContentCell(AntDescriptionsItem* item)
{
    const auto& token = antTheme->tokens();
    QWidget* cell = m_bordered
        ? new BorderedCell(m_body, false)
        : new QWidget(m_body);
    auto* layout = new QVBoxLayout(cell);
    layout->setContentsMargins(token.paddingLG, token.padding, token.paddingLG, token.padding);
    layout->setSpacing(0);
    if (item->contentWidget())
    {
        item->contentWidget()->setParent(cell);
        layout->addWidget(item->contentWidget(), 0, Qt::AlignVCenter);
        item->contentWidget()->show();
    }
    else
    {
        auto* label = new QLabel(item->content(), cell);
        label->setWordWrap(true);
        layout->addWidget(label, 0, Qt::AlignVCenter);
    }
    return cell;
}
