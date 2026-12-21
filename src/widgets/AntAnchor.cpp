#include "AntAnchor.h"

#include <QEasingCurve>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>

#include "core/AntTheme.h"

AntAnchor::AntAnchor(QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
    m_layout->setAlignment(Qt::AlignTop);

    m_indicatorAnimation = new QVariantAnimation(this);
    m_indicatorAnimation->setDuration(180);
    m_indicatorAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_indicatorAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        const QRectF nextRect = value.toRectF();
        const QRect dirtyRect = indicatorDirtyRect(m_indicatorRect, nextRect);
        m_indicatorRect = nextRect;
        dirtyRect.isValid() ? update(dirtyRect) : update();
    });

    m_scrollResolveTimer = new QTimer(this);
    m_scrollResolveTimer->setSingleShot(true);
    m_scrollResolveTimer->setInterval(0);
    connect(m_scrollResolveTimer, &QTimer::timeout, this, &AntAnchor::resolvePendingScrollPosition);

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        applyLabelVisualState();
        invalidateLinkRectCache();
        refreshActiveIndicatorGeometry();
        update();
    });
    syncAnchorPerfCounters();
}

AntAnchor::~AntAnchor()
{
    for (const auto& label : m_linkLabels)
        if (label)
            label->removeEventFilter(this);
}

void AntAnchor::setScrollArea(QScrollArea* area)
{
    m_scrollResolveTimer->stop();
    if (m_scrollArea)
        m_scrollArea->verticalScrollBar()->disconnect(this);

    m_scrollArea = area;

    if (m_scrollArea)
    {
        connect(m_scrollArea->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int value) {
            scheduleScrollResolve(value);
        });
        scheduleScrollResolve(m_scrollArea->verticalScrollBar()->value());
    }
}

int AntAnchor::activeIndex() const { return m_activeIndex; }

int AntAnchor::count() const { return static_cast<int>(m_links.size()); }

AntAnchorItem AntAnchor::itemAt(int index) const { return m_links.value(index); }

void AntAnchor::clearItems() { setItems({}); }

void AntAnchor::setItems(const QVector<AntAnchorItem>& items)
{
    m_scrollResolveTimer->stop();
    m_indicatorAnimation->stop();
    const int previous = m_activeIndex;
    m_activeIndex = -1;
    m_indicatorRect = {};
    for (const auto& label : m_linkLabels)
    {
        if (!label)
            continue;
        label->removeEventFilter(this);
        m_layout->removeWidget(label);
        label->hide();
        label->deleteLater();
    }
    m_linkLabels.clear();
    m_links.clear();
    m_links.reserve(items.size());
    m_linkLabels.reserve(items.size());
    for (const auto& item : items)
        appendLink(item);
    if (m_scrollArea)
        m_activeIndex = linkForScrollPosition(m_scrollArea->verticalScrollBar()->value());
    applyLabelVisualState();
    invalidateLinkRectCache();
    updateGeometry();
    update();
    if (previous != m_activeIndex)
        Q_EMIT activeIndexChanged(m_activeIndex);
}

void AntAnchor::addLink(const QString& title, int targetY)
{
    appendLink({title, targetY});
    invalidateLinkRectCache();
    applyLabelVisualState();
}

void AntAnchor::appendLink(const AntAnchorItem& item)
{
    m_links.append(item);
    auto* label = new QLabel(item.title, this);
    label->setEnabled(!item.disabled);
    label->setCursor(item.disabled ? Qt::ForbiddenCursor : Qt::PointingHandCursor);
    label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    label->setProperty("anchorIndex", m_links.size() - 1);
    label->installEventFilter(this);
    m_linkLabels.append(label);

    m_layout->addWidget(label);
}

bool AntAnchor::eventFilter(QObject* watched, QEvent* event)
{
    auto* label = qobject_cast<QLabel*>(watched);
    if (label && (event->type() == QEvent::Resize || event->type() == QEvent::Move))
    {
        invalidateLinkRectCache();
        if (label->property("anchorIndex").toInt() == m_activeIndex)
        {
            refreshActiveIndicatorGeometry();
        }
    }

    if (label && (event->type() == QEvent::Enter || event->type() == QEvent::Leave))
        applyLabelVisualState();

    if (label && label->isEnabled() && event->type() == QEvent::MouseButtonPress &&
        static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
    {
        const int idx = label->property("anchorIndex").toInt();
        if (idx >= 0 && idx < count() && !m_links.at(idx).disabled && m_linkLabels.at(idx) == label)
        {
            const int target = m_links.at(idx).targetY;
            QPointer<AntAnchor> guard(this);
            setActiveIndexInternal(idx, true);
            if (guard && m_linkLabels.value(idx) == label)
                Q_EMIT linkClicked(idx, target);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntAnchor::paintEvent(QPaintEvent*)
{
    const auto& token = antTheme->tokens();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(QRect(0, 0, 2, height()), token.colorSplit);

    if (m_activeIndex >= 0)
    {
        if (m_indicatorRect.isNull())
        {
            m_indicatorRect = indicatorRectForIndex(m_activeIndex);
        }
        p.fillRect(m_indicatorRect.toRect(), token.colorPrimary);
    }
}

void AntAnchor::resizeEvent(QResizeEvent* event)
{
    invalidateLinkRectCache();
    refreshActiveIndicatorGeometry();
    QWidget::resizeEvent(event);
}

void AntAnchor::setActiveIndexInternal(int index, bool animate)
{
    if (index < -1 || index >= m_links.size() || m_activeIndex == index)
    {
        return;
    }

    const QRectF startRect = m_indicatorRect.isNull() ? indicatorRectForIndex(m_activeIndex) : m_indicatorRect;
    const QRectF endRect = indicatorRectForIndex(index);
    const QRect dirtyBeforeAnimation = indicatorDirtyRect(startRect, endRect);
    m_activeIndex = index;
    applyLabelVisualState();

    if (animate && !startRect.isNull() && !endRect.isNull())
    {
        m_indicatorAnimation->stop();
        m_indicatorAnimation->setStartValue(startRect);
        m_indicatorAnimation->setEndValue(endRect);
        m_indicatorAnimation->start();
    }
    else
    {
        m_indicatorAnimation->stop();
        m_indicatorRect = endRect;
        dirtyBeforeAnimation.isValid() ? update(dirtyBeforeAnimation) : update();
    }

    Q_EMIT activeIndexChanged(m_activeIndex);
}

QRectF AntAnchor::indicatorRectForIndex(int index) const
{
    if (index < 0 || index >= m_layout->count())
    {
        return {};
    }
    ensureLinkRectCache();
    if (index >= m_linkIndicatorRects.size())
    {
        return {};
    }
    return m_linkIndicatorRects[index];
}

void AntAnchor::scheduleScrollResolve(int value)
{
    m_pendingScrollValue = value;
    if (!m_scrollResolveTimer->isActive())
    {
        m_scrollResolveTimer->start();
    }
}

int AntAnchor::linkForScrollPosition(int value) const
{
    int best = -1;
    for (int i = 0; i < count(); ++i)
        if (!m_links.at(i).disabled && qint64(value) + 16 >= m_links.at(i).targetY)
            best = i;
    return best;
}

void AntAnchor::resolvePendingScrollPosition()
{
    const int best = linkForScrollPosition(m_pendingScrollValue);
    ++m_scrollResolveCount;
    syncAnchorPerfCounters();
    if (best != m_activeIndex)
    {
        setActiveIndexInternal(best, true);
    }
}

void AntAnchor::applyLabelVisualState()
{
    const auto& token = antTheme->tokens();
    for (int i = 0; i < m_linkLabels.size(); ++i)
    {
        QLabel* label = m_linkLabels[i];
        if (!label)
        {
            continue;
        }

        bool changed = false;
        QFont font = label->font();
        if (font.pixelSize() != token.fontSize)
        {
            font.setPixelSize(token.fontSize);
            label->setFont(font);
            changed = true;
        }

        const int rowHeight = qRound(token.fontSize * token.lineHeight) + 2 * token.paddingXXS;
        if (label->minimumHeight() != rowHeight || label->maximumHeight() != rowHeight)
            label->setFixedHeight(rowHeight);
        label->setContentsMargins(token.lineWidth * 2 + token.padding, token.paddingXXS, 0, token.paddingXXS);
        QPalette palette = label->palette();
        const QColor targetColor = m_links.at(i).disabled ? token.colorTextDisabled
                                  : (i == m_activeIndex) ? token.colorPrimary
                                  : label->underMouse() ? token.colorPrimaryHover : token.colorText;
        if (palette.color(QPalette::WindowText) != targetColor)
        {
            palette.setColor(QPalette::WindowText, targetColor);
            label->setPalette(palette);
            changed = true;
        }

        if (changed)
        {
            ++m_labelVisualApplyCount;
        }
    }
    syncAnchorPerfCounters();
}

void AntAnchor::invalidateLinkRectCache() const
{
    m_linkRectCacheValid = false;
}

void AntAnchor::ensureLinkRectCache() const
{
    if (m_linkRectCacheValid)
    {
        ++m_linkRectCacheHitCount;
        syncAnchorPerfCounters();
        return;
    }

    m_linkIndicatorRects.clear();
    m_linkIndicatorRects.reserve(m_layout->count());
    for (int i = 0; i < m_layout->count(); ++i)
    {
        auto* label = qobject_cast<QLabel*>(m_layout->itemAt(i)->widget());
        const int padding = antTheme->tokens().paddingXXS;
        m_linkIndicatorRects.append(label ? QRectF(label->x(), label->y() + padding, 2, label->height() - 2 * padding)
                                          : QRectF());
    }
    m_linkRectCacheValid = true;
    ++m_linkRectCacheMissCount;
    syncAnchorPerfCounters();
}

void AntAnchor::refreshActiveIndicatorGeometry()
{
    if (m_activeIndex < 0 || m_indicatorAnimation->state() == QAbstractAnimation::Running)
    {
        return;
    }

    const QRectF previous = m_indicatorRect;
    const QRectF next = indicatorRectForIndex(m_activeIndex);
    if (previous == next)
    {
        return;
    }

    m_indicatorRect = next;
    const QRect dirtyRect = indicatorDirtyRect(previous, next);
    dirtyRect.isValid() ? update(dirtyRect) : update();
}

QRect AntAnchor::indicatorDirtyRect(const QRectF& previous, const QRectF& current) const
{
    QRect dirty;
    if (!previous.isNull())
    {
        dirty = dirty.united(previous.toAlignedRect());
    }
    if (!current.isNull())
    {
        dirty = dirty.united(current.toAlignedRect());
    }
    return dirty.adjusted(-2, -2, 2, 2).intersected(rect());
}

void AntAnchor::syncAnchorPerfCounters() const
{
    auto* self = const_cast<AntAnchor*>(this);
    self->setProperty("antAnchorLinkRectCacheHitCount", m_linkRectCacheHitCount);
    self->setProperty("antAnchorLinkRectCacheMissCount", m_linkRectCacheMissCount);
    self->setProperty("antAnchorLabelVisualApplyCount", m_labelVisualApplyCount);
    self->setProperty("antAnchorScrollResolveCount", m_scrollResolveCount);
}
