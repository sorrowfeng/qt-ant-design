#include "AntCard.h"
#include "AntFeedbackOverlay_p.h"
#include "AntTypography.h"

#include <QEvent>
#include <QGridLayout>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QShowEvent>
#include <QVBoxLayout>

#include "../styles/AntCardStyle.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"

AntCard::AntCard(QWidget* parent)
    : QFrame(parent)
{
    installAntStyle<AntCardStyle>(this);
    setAttribute(Qt::WA_Hover, true);
    setMouseTracking(true);
    setFrameShape(QFrame::NoFrame);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setSpacing(0);
    m_rootLayout->setContentsMargins(1, 1, 1, 1);

    m_header = new QWidget(this);
    m_header->setObjectName(QStringLiteral("ant-card-header"));
    auto* headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(12);
    m_titleLabel = new QLabel(m_header);
    m_extraLabel = new QLabel(m_header);
    m_titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    headerLayout->addWidget(m_titleLabel, 1);
    headerLayout->addWidget(m_extraLabel);

    m_body = new QWidget(this);
    m_body->setObjectName(QStringLiteral("ant-card-body"));
    m_bodyLayout = new QVBoxLayout(m_body);
    m_bodyLayout->setSpacing(8);

    m_meta = new QWidget(this);
    m_meta->setObjectName(QStringLiteral("ant-card-meta"));
    m_metaLayout = new QHBoxLayout(m_meta);
    m_metaLayout->setContentsMargins(0, 0, 0, 0);
    m_metaLayout->setSpacing(12);
    m_metaAvatarContainer = new QWidget(m_meta);
    m_metaAvatarContainer->setFixedSize(0, 0);
    m_metaAvatarContainer->hide();
    m_metaTextLayout = new QVBoxLayout();
    m_metaTextLayout->setSpacing(8);
    m_metaTextLayout->setContentsMargins(0, 0, 0, 0);
    m_metaTitleLabel = new QLabel(m_meta);
    m_metaDescLabel = new QLabel(m_meta);
    m_metaTextLayout->addWidget(m_metaTitleLabel);
    m_metaTextLayout->addWidget(m_metaDescLabel);
    m_metaLayout->addWidget(m_metaAvatarContainer);
    m_metaLayout->addLayout(m_metaTextLayout, 1);
    m_meta->hide();

    m_actions = new QWidget(this);
    m_actions->setObjectName(QStringLiteral("ant-card-actions"));
    m_actionsLayout = new QHBoxLayout(m_actions);
    m_actionsLayout->setContentsMargins(0, 0, 0, 0);
    m_actionsLayout->setSpacing(0);

    m_rootLayout->addWidget(m_header);
    m_rootLayout->addWidget(m_meta);
    m_rootLayout->addWidget(m_body, 1);
    m_rootLayout->addWidget(m_actions);

    connect(&m_spinner, &AntSpinner::ticked, this, [this]() {
        requestCardUpdate(spinnerDirtyRect(), QStringLiteral("spinner"), true);
    });
    m_spinner.setPrecise(true);
    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateCardPaintCache();
        updateTheme();
        // 头部高度 / 内边距由 token 推导（基础字号、compact 密度、Card 组件 token），
        // 主题变化时需重建 chrome 并同步几何。
        rebuildChrome();
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        requestCardUpdate(rect(), QStringLiteral("theme"));
    });

    rebuildChrome();
    updateTheme();
    syncCardPerfCounters();
}

AntCard::AntCard(const QString& title, QWidget* parent)
    : AntCard(parent)
{
    setTitle(title);
}

QString AntCard::title() const { return m_title; }

void AntCard::setTitle(const QString& title)
{
    if (m_title == title)
        return;
    m_title = title;
    m_titleLabel->setText(title);
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("title"));
    Q_EMIT titleChanged(m_title);
}

QString AntCard::extra() const { return m_extra; }

void AntCard::setExtra(const QString& extra)
{
    if (m_extra == extra)
        return;
    m_extra = extra;
    m_extraLabel->setText(extra);
    if (m_extraLink)
        m_extraLink->setText(extra);
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("extra"));
    Q_EMIT extraChanged(m_extra);
}

bool AntCard::isExtraClickable() const { return m_extraClickable; }

void AntCard::setExtraClickable(bool clickable)
{
    if (m_extraClickable == clickable)
        return;
    m_extraClickable = clickable;
    if (clickable && !m_extraLink)
    {
        m_extraLink = new AntTypography(m_extra, m_header);
        m_extraLink->setObjectName(QStringLiteral("ant-card-extra-link"));
        m_extraLink->setType(Ant::TypographyType::Link);
        m_extraLink->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        m_header->layout()->addWidget(m_extraLink);
        connect(m_extraLink, &AntTypography::linkActivated, this, &AntCard::extraClicked);
    }
    rebuildChrome();
    Q_EMIT extraClickableChanged(m_extraClickable);
}

bool AntCard::isBordered() const { return m_bordered; }

void AntCard::setBordered(bool bordered)
{
    if (m_bordered == bordered)
        return;
    m_bordered = bordered;
    rebuildChrome();
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("bordered"));
    Q_EMIT borderedChanged(m_bordered);
}

bool AntCard::isElevated() const { return m_elevated; }

void AntCard::setElevated(bool elevated)
{
    if (m_elevated == elevated)
        return;
    m_elevated = elevated;
    if (elevated)
    {
        AntFeedbackOverlay::installCardShadow(this);
    }
    else
    {
        setGraphicsEffect(nullptr);
    }
    Q_EMIT elevatedChanged(elevated);
}

int AntCard::bodyPadding() const { return m_bodyPadding; }

void AntCard::setBodyPadding(int padding)
{
    padding = qBound(-1, padding, QWIDGETSIZE_MAX / 2);
    if (m_bodyPadding == padding)
        return;
    m_bodyPadding = padding;
    rebuildChrome();
    Q_EMIT bodyPaddingChanged(padding);
}

Ant::Variant AntCard::variant() const
{
    return m_bordered ? Ant::Variant::Outlined : Ant::Variant::Borderless;
}

void AntCard::setVariant(Ant::Variant variant)
{
    const bool bordered = variant != Ant::Variant::Borderless;
    if (m_bordered == bordered)
        return;
    m_bordered = bordered;
    rebuildChrome();
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("variant"));
    Q_EMIT variantChanged(variant);
    Q_EMIT borderedChanged(m_bordered);
}

bool AntCard::isHoverable() const { return m_hoverable; }

void AntCard::setHoverable(bool hoverable)
{
    if (m_hoverable == hoverable)
        return;
    m_hoverable = hoverable;
    setCursor(hoverable ? Qt::PointingHandCursor : Qt::ArrowCursor);
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("hoverable"));
    Q_EMIT hoverableChanged(m_hoverable);
}

bool AntCard::isLoading() const { return m_loading; }

void AntCard::setLoading(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    updateLoadingTimer();
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("loading"));
    Q_EMIT loadingChanged(m_loading);
}

Ant::CardSize AntCard::cardSize() const { return m_cardSize; }

void AntCard::setCardSize(Ant::CardSize size)
{
    if (m_cardSize == size)
        return;
    m_cardSize = size;
    rebuildChrome();
    updateTheme();
    requestCardUpdate(rect(), QStringLiteral("size"));
    Q_EMIT cardSizeChanged(m_cardSize);
}

QWidget* AntCard::bodyWidget() const { return m_body; }
QVBoxLayout* AntCard::bodyLayout() const { return m_bodyLayout; }

void AntCard::setBodyWidget(QWidget* widget)
{
    while (QLayoutItem* item = m_bodyLayout->takeAt(0))
    {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    if (widget)
    {
        widget->setParent(m_body);
        m_bodyLayout->addWidget(widget);
    }
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("body"));
}

void AntCard::setCoverWidget(QWidget* widget)
{
    if (m_cover == widget)
        return;
    if (m_cover)
    {
        m_rootLayout->removeWidget(m_cover);
        m_cover->deleteLater();
        m_cover = nullptr;
    }
    m_cover = widget;
    if (m_cover)
    {
        m_cover->setParent(this);
        m_rootLayout->insertWidget(1, m_cover);
    }
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("cover"));
}

void AntCard::addActionWidget(QWidget* widget)
{
    if (!widget)
        return;
    widget->setParent(m_actions);
    m_actionsLayout->addWidget(widget, 1, Qt::AlignCenter);
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("action"));
}

void AntCard::clearActions()
{
    while (QLayoutItem* item = m_actionsLayout->takeAt(0))
    {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("action"));
}

void AntCard::setMetaAvatar(QWidget* avatar)
{
    // Remove old avatar
    if (auto* old = m_metaAvatarContainer->findChild<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
    {
        m_metaAvatarContainer->layout()->removeWidget(old);
        old->deleteLater();
    }
    // Clear existing layout children
    while (QLayoutItem* item = m_metaAvatarContainer->layout() ? m_metaAvatarContainer->layout()->takeAt(0) : nullptr)
    {
        delete item;
    }

    if (avatar)
    {
        if (!m_metaAvatarContainer->layout())
        {
            auto* lay = new QVBoxLayout(m_metaAvatarContainer);
            lay->setContentsMargins(0, 0, 0, 0);
        }
        avatar->setParent(m_metaAvatarContainer);
        m_metaAvatarContainer->layout()->addWidget(avatar);
        const int sz = 48;
        m_metaAvatarContainer->setFixedSize(sz, sz);
        m_metaAvatarContainer->show();
    }
    else
    {
        m_metaAvatarContainer->setFixedSize(0, 0);
        m_metaAvatarContainer->hide();
    }
    m_meta->setVisible(!m_metaTitleLabel->text().isEmpty() || !m_metaDescLabel->text().isEmpty() || avatar != nullptr);
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("meta"));
}

void AntCard::setMetaTitle(const QString& title)
{
    m_metaTitleLabel->setText(title);
    m_metaTitleLabel->setVisible(!title.isEmpty());
    updateTheme();
    m_meta->setVisible(!title.isEmpty() || !m_metaDescLabel->text().isEmpty());
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("meta"));
}

void AntCard::setMetaDescription(const QString& description)
{
    m_metaDescLabel->setText(description);
    m_metaDescLabel->setVisible(!description.isEmpty());
    m_meta->setVisible(!m_metaTitleLabel->text().isEmpty() || !description.isEmpty());
    rebuildChrome();
    requestCardUpdate(rect(), QStringLiteral("meta"));
}

void AntCard::addGridItem(QWidget* item)
{
    if (!item)
    {
        return;
    }
    if (!m_gridLayout)
    {
        // 转为 contain-grid：body 内边距清零、cell 无缝拼接，1px 网格线由
        // AntCardStyle 依据 paint cache 中的分隔位置绘制（对应上游 Card.Grid）。
        delete m_bodyLayout;
        m_bodyLayout = nullptr;
        m_gridLayout = new QGridLayout(m_body);
        m_gridLayout->setSpacing(0);
        m_gridLayout->setContentsMargins(0, 0, 0, 0);
    }
    // 上游 cell 自带 cardPaddingBase（paddingLG）内边距，small 尺寸不变。
    auto* cell = new QWidget(m_body);
    cell->setObjectName(QStringLiteral("ant-card-grid-cell"));
    auto* cellLayout = new QVBoxLayout(cell);
    const int cellPadding = antTheme->tokens().paddingLG;
    cellLayout->setContentsMargins(cellPadding, cellPadding, cellPadding, cellPadding);
    cellLayout->setSpacing(0);
    item->setParent(cell);
    cellLayout->addWidget(item);
    const int count = m_gridLayout->count();
    m_gridLayout->addWidget(cell, count / 3, count % 3);
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("grid"));
}

void AntCard::clearGridItems()
{
    if (m_gridLayout)
    {
        while (QLayoutItem* item = m_gridLayout->takeAt(0))
        {
            if (item->widget())
                item->widget()->deleteLater();
            delete item;
        }
    }
    invalidateCardPaintCache();
    requestCardUpdate(rect(), QStringLiteral("grid"));
}

void AntCard::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntCard::changeEvent(QEvent* event)
{
    QFrame::changeEvent(event);
    if (!m_rootLayout || !m_header || !m_body)
    {
        return;
    }
    if (event->type() == QEvent::EnabledChange)
    {
        updateLoadingTimer();
        requestCardUpdate(rect(), QStringLiteral("enabled"));
    }
    else if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
    {
        invalidateCardPaintCache();
        rebuildChrome();
        updateTheme();
        requestCardUpdate(rect(), QStringLiteral("style"));
    }
}

void AntCard::enterEvent(AntEnterEvent* event)
{
    if (!m_hovered)
    {
        m_hovered = true;
        invalidateCardPaintCache();
        requestCardUpdate(rect(), QStringLiteral("hover"));
    }
    QFrame::enterEvent(event);
}

void AntCard::leaveEvent(QEvent* event)
{
    if (m_hovered)
    {
        m_hovered = false;
        invalidateCardPaintCache();
        requestCardUpdate(rect(), QStringLiteral("hover"));
    }
    QFrame::leaveEvent(event);
}

void AntCard::showEvent(QShowEvent* event)
{
    updateLoadingTimer();
    QFrame::showEvent(event);
}

void AntCard::hideEvent(QHideEvent* event)
{
    m_spinner.stop();
    syncCardPerfCounters();
    QFrame::hideEvent(event);
}

void AntCard::rebuildChrome()
{
    const auto& token = antTheme->tokens();
    const bool small = m_cardSize == Ant::CardSize::Small;
    const int headerHeight = small ? cardHeaderHeightSM() : cardHeaderHeight();
    // 上游 headerPadding/bodyPadding：default 取 paddingLG，small 固定 12（compact 不收缩）。
    const int headerPadding = small ? 12 : token.paddingLG;
    const int bodyPadding = m_bodyPadding >= 0 ? m_bodyPadding : (small ? 12 : token.paddingLG);
    const int border = m_bordered ? token.lineWidth : 0;
    m_rootLayout->setContentsMargins(border, border, border, border);

    const bool headerVisible = !m_title.isEmpty() || !m_extra.isEmpty();
    const bool extraVisible = !m_extra.isEmpty();
    const bool actionsVisible = m_actionsLayout->count() > 0;
    m_header->setVisible(headerVisible);
    m_extraLabel->setVisible(extraVisible && !m_extraClickable);
    if (m_extraLink)
        m_extraLink->setVisible(extraVisible && m_extraClickable);
    m_actions->setVisible(actionsVisible);
    if (m_header->minimumHeight() != headerHeight)
        m_header->setMinimumHeight(headerHeight);
    if (m_header->maximumHeight() != headerHeight)
        m_header->setMaximumHeight(headerHeight);

    if (auto* layout = qobject_cast<QHBoxLayout*>(m_header->layout()))
    {
        // The divider is inside the header's border box, below the centered text.
        const QMargins target(headerPadding, 0, headerPadding, token.lineWidth);
        if (layout->contentsMargins() != target)
            layout->setContentsMargins(target);
    }
    // The web header overlaps the next section by its one-pixel divider.
    const int overlap = headerVisible && !m_cover ? qMin(bodyPadding, token.lineWidth) : 0;
    const QMargins metaMargins(bodyPadding, bodyPadding - overlap, bodyPadding, bodyPadding);
    const QMargins bodyMargins(bodyPadding, bodyPadding - (m_meta->isHidden() ? overlap : 0),
                               bodyPadding, bodyPadding);
    if (m_metaLayout->contentsMargins() != metaMargins)
        m_metaLayout->setContentsMargins(metaMargins);
    if (m_bodyLayout)
    {
        if (m_bodyLayout->contentsMargins() != bodyMargins)
            m_bodyLayout->setContentsMargins(bodyMargins);
    }
    else if (m_gridLayout)
    {
        // contain-grid：body 无内边距（cell 自带 cardPaddingBase），与上游一致。
        const QMargins gridMargins(0, 0, 0, 0);
        if (m_gridLayout->contentsMargins() != gridMargins)
            m_gridLayout->setContentsMargins(gridMargins);
    }
    if (m_actions->minimumHeight() != 48)
        m_actions->setMinimumHeight(48);
    if (m_actions->maximumHeight() != 48)
        m_actions->setMaximumHeight(48);
    invalidateCardPaintCache();
    updateGeometry();
}

int AntCard::cardHeaderHeight() const
{
    const QVariant override = antTheme->componentToken(QStringLiteral("Card"), QStringLiteral("headerHeight"));
    if (override.isValid())
    {
        return qMax(0, override.toInt());
    }
    const auto& token = antTheme->tokens();
    // antd: token.fontSizeLG * token.lineHeightLG + token.padding * 2（16*1.5+16*2=56）
    return qRound(token.fontSizeLG * 1.5) + token.padding * 2;
}

int AntCard::cardHeaderHeightSM() const
{
    const QVariant override = antTheme->componentToken(QStringLiteral("Card"), QStringLiteral("headerHeightSM"));
    if (override.isValid())
    {
        return qMax(0, override.toInt());
    }
    const auto& token = antTheme->tokens();
    // antd: token.fontSize * token.lineHeight + token.paddingXS * 2（14*1.5715+8*2=38）
    return qRound(token.fontSize * token.lineHeight) + token.paddingXS * 2;
}

void AntCard::updateTheme()
{
    const auto& token = antTheme->tokens();
    const bool small = m_cardSize == Ant::CardSize::Small;
    QFont titleFont = m_titleLabel->font();
    titleFont.setPixelSize(small ? token.fontSize : token.fontSizeLG);
    titleFont.setWeight(QFont::DemiBold);
    m_titleLabel->setFont(titleFont);
    // Center a single title line inside the header's available content height.
    const int lineHeight = qRound(titleFont.pixelSize() * (small ? token.lineHeight : 1.5));
    m_titleLabel->setMaximumHeight(qMax(m_titleLabel->fontMetrics().height(), lineHeight));
    QPalette titlePal = m_titleLabel->palette();
    titlePal.setColor(QPalette::WindowText, token.colorText);
    m_titleLabel->setPalette(titlePal);

    QFont extraFont = m_extraLabel->font();
    extraFont.setPixelSize(token.fontSize);
    m_extraLabel->setFont(extraFont);
    QPalette extraPal = m_extraLabel->palette();
    // 上游 v6 extraColor 默认 colorText（v5 为 colorTextDescription），不再是主色。
    extraPal.setColor(QPalette::WindowText, token.colorText);
    m_extraLabel->setPalette(extraPal);

    // Meta labels
    QFont metaTitleFont = m_metaTitleLabel->font();
    metaTitleFont.setPixelSize(token.fontSizeLG);
    metaTitleFont.setWeight(QFont::DemiBold);
    m_metaTitleLabel->setFont(metaTitleFont);
    QPalette metaTitlePal = m_metaTitleLabel->palette();
    metaTitlePal.setColor(QPalette::WindowText, token.colorText);
    m_metaTitleLabel->setPalette(metaTitlePal);

    QFont metaDescFont = m_metaDescLabel->font();
    metaDescFont.setPixelSize(token.fontSize);
    m_metaDescLabel->setFont(metaDescFont);
    QPalette metaDescPal = m_metaDescLabel->palette();
    metaDescPal.setColor(QPalette::WindowText, token.colorTextSecondary);
    m_metaDescLabel->setPalette(metaDescPal);

    // Ensure container widgets don't paint their own backgrounds
    for (auto* w : {m_header, m_meta, m_body, m_actions})
    {
        if (w)
            w->setAutoFillBackground(false);
    }
}

void AntCard::updateLoadingTimer()
{
    const bool shouldRun = m_loading && isVisible() && isEnabled();
    m_spinner.setRunning(shouldRun);
    syncCardPerfCounters();
}

const AntCard::CardPaintCache& AntCard::cardPaintCache(const QRect& widgetRect) const
{
    const int actionCount = m_actionsLayout ? m_actionsLayout->count() : 0;
    const bool headerVisible = m_header && m_header->isVisible();
    const bool actionsVisible = m_actions && m_actions->isVisible();
    const bool gridMode = m_gridLayout && m_gridLayout->count() > 0;

    QVector<int> gridColumnXs;
    QVector<int> gridRowYs;
    if (gridMode)
    {
        const QRect bodyRect = m_body->geometry();
        const int columnCount = m_gridLayout->columnCount();
        const int rowCount = m_gridLayout->rowCount();
        for (int col = 0; col < columnCount - 1; ++col)
        {
            gridColumnXs.append(bodyRect.left() + m_gridLayout->cellRect(0, col).right());
        }
        for (int row = 0; row < rowCount - 1; ++row)
        {
            gridRowYs.append(bodyRect.top() + m_gridLayout->cellRect(row, 0).bottom());
        }
    }
    for (int& x : gridColumnXs)
    {
        x = qBound(widgetRect.left(), x, widgetRect.right());
    }
    for (int& y : gridRowYs)
    {
        y = qBound(widgetRect.top(), y, widgetRect.bottom());
    }

    if (m_paintCache.valid &&
        m_paintCache.widgetRect == widgetRect &&
        m_paintCache.headerVisible == headerVisible &&
        m_paintCache.actionsVisible == actionsVisible &&
        m_paintCache.actionCount == actionCount &&
        m_paintCache.gridMode == gridMode &&
        m_paintCache.gridColumnXs == gridColumnXs &&
        m_paintCache.gridRowYs == gridRowYs &&
        m_paintCache.headerSeparatorY == (headerVisible ? m_header->geometry().bottom() : -1) &&
        m_paintCache.actionsSeparatorY == (actionsVisible ? m_actions->geometry().top() : -1))
    {
        ++m_paintCacheHitCount;
        syncCardPerfCounters();
        return m_paintCache;
    }

    ++m_paintCacheBuildCount;
    CardPaintCache cache;
    cache.valid = true;
    cache.widgetRect = widgetRect;
    cache.cardRect = widgetRect;
    cache.headerVisible = headerVisible;
    cache.actionsVisible = actionsVisible;
    cache.actionCount = actionCount;
    cache.headerSeparatorY = headerVisible ? m_header->geometry().bottom() : -1;
    cache.actionsSeparatorY = actionsVisible ? m_actions->geometry().top() : -1;
    cache.gridMode = gridMode;
    cache.gridColumnXs = gridColumnXs;
    cache.gridRowYs = gridRowYs;
    if (actionsVisible && actionCount > 1)
    {
        const QRect actionsRect = m_actions->geometry();
        cache.actionSeparatorXs.reserve(actionCount - 1);
        for (int i = 1; i < actionCount; ++i)
        {
            cache.actionSeparatorXs.append(actionsRect.left() + actionsRect.width() * i / actionCount);
        }
    }
    cache.spinnerRect = QRectF(widgetRect.width() / 2.0 - 14,
                               widgetRect.height() / 2.0 - 14,
                               28,
                               28);

    m_paintCache = cache;
    syncCardPerfCounters();
    return m_paintCache;
}

void AntCard::invalidateCardPaintCache() const
{
    m_paintCache.valid = false;
}

QRect AntCard::spinnerDirtyRect() const
{
    return cardPaintCache(rect()).spinnerRect.toAlignedRect().adjusted(-5, -5, 5, 5).intersected(rect());
}

void AntCard::requestCardUpdate(const QRect& region, const QString& mode, bool spinnerScoped)
{
    QRect dirty = region.isValid() && !region.isEmpty() ? region : rect();
    dirty = dirty.intersected(rect());
    if (dirty.isEmpty())
    {
        dirty = rect();
    }

    ++m_regionUpdateCount;
    if (spinnerScoped)
    {
        ++m_spinnerRegionUpdateCount;
    }
    m_lastUpdateMode = mode;
    syncCardPerfCounters();
    update(dirty);
}

void AntCard::syncCardPerfCounters() const
{
    auto* self = const_cast<AntCard*>(this);
    self->setProperty("antCardPaintCacheBuildCount", m_paintCacheBuildCount);
    self->setProperty("antCardPaintCacheHitCount", m_paintCacheHitCount);
    self->setProperty("antCardRegionUpdateCount", m_regionUpdateCount);
    self->setProperty("antCardSpinnerRegionUpdateCount", m_spinnerRegionUpdateCount);
    self->setProperty("antCardLastUpdateMode", m_lastUpdateMode);
    self->setProperty("antCardSpinnerTimerActive", m_spinner.isRunning());
}
