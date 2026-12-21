#include "AntModal.h"

#include "core/AntLocale.h"

#include <QAbstractButton>
#include <QApplication>
#include <QEnterEvent>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QScreen>
#include <QShowEvent>
#include <QTimer>

#include "AntFeedbackOverlay_p.h"
#include "AntFeedbackBackdrop_p.h"
#include <QVariantAnimation>
#include <QVBoxLayout>

#include "AntButton.h"
#include "AntIcon.h"
#include "core/AntTheme.h"
#include "styles/AntModalStyle.h"
#include "styles/AntPalette.h"

namespace
{
constexpr int kModalShadowMargin = 44;
constexpr int kModalVisibleTopOffset = 100;

const auto kModalOkTextKey = QStringLiteral("Modal.okText");
const auto kModalCancelTextKey = QStringLiteral("Modal.cancelText");

// Scaling a captured source avoids a relayout on every animation frame.
class ModalZoomEffect final : public QGraphicsOpacityEffect
{
public:
    using QGraphicsOpacityEffect::QGraphicsOpacityEffect;

protected:
    void draw(QPainter* painter) override
    {
        if (opacity() >= 1)
        {
            drawSource(painter);
            return;
        }
        if (opacity() <= 0)
            return;
        QPoint offset;
        const QPixmap image = sourcePixmap(Qt::LogicalCoordinates, &offset, NoPad);
        const QPointF center = sourceBoundingRect().center();
        const qreal scale = 0.2 + 0.8 * opacity();
        painter->save();
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        painter->setOpacity(opacity());
        painter->translate(center);
        painter->scale(scale, scale);
        painter->translate(-center);
        painter->drawPixmap(offset, image);
        painter->restore();
    }
};

class ModalPanel : public QWidget
{
public:
    explicit ModalPanel(bool embedded, QWidget* parent)
        : QWidget(parent), m_embedded(embedded)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)
        const auto& token = antTheme->tokens();
        const int inset = m_embedded ? 0 : kModalShadowMargin;
        const QRect card = rect().adjusted(inset, inset, -inset, -inset);

        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
        if (!m_embedded)
            painter.drawPixmap(QPoint(0, 0), cachedShadowPixmap(card));
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorBgElevated);
        painter.drawRoundedRect(card, token.borderRadiusLG, token.borderRadiusLG);
    }

private:
    QPixmap cachedShadowPixmap(const QRect& card) const
    {
        const auto& token = antTheme->tokens();
        const qreal ratio = devicePixelRatioF();
        const QString key = QStringLiteral("%1x%2:%3:%4:%5:%6")
            .arg(width())
            .arg(height())
            .arg(qRound(ratio * 100.0))
            .arg(static_cast<int>(antTheme->themeMode()))
            .arg(token.colorShadow.rgba())
            .arg(token.borderRadiusLG);

        if (!m_shadowPixmap.isNull() && m_shadowKey == key)
        {
            ++m_shadowCacheHitCount;
            syncPerfCounters();
            return m_shadowPixmap;
        }

        ++m_shadowBuildCount;
        m_shadowKey = key;
        m_shadowPixmap = AntFeedbackOverlay::panelShadowPixmap(size(), ratio, card);
        syncPerfCounters();
        return m_shadowPixmap;
    }

    void syncPerfCounters() const
    {
        auto* that = const_cast<ModalPanel*>(this);
        that->setProperty("antModalShadowBuildCount", m_shadowBuildCount);
        that->setProperty("antModalShadowCacheHitCount", m_shadowCacheHitCount);
    }

    const bool m_embedded;
    mutable QPixmap m_shadowPixmap;
    mutable QString m_shadowKey;
    mutable int m_shadowBuildCount = 0;
    mutable int m_shadowCacheHitCount = 0;
};

QRect fallbackGeometry()
{
    if (QScreen* screen = QGuiApplication::primaryScreen())
    {
        return screen->availableGeometry();
    }
    return QRect(0, 0, 1280, 720);
}
} // namespace

AntModal::AntModal(QWidget* parent)
    : AntModal(DisplayMode::Overlay, parent)
{
}

AntModal::AntModal(DisplayMode mode, QWidget* parent)
    : QWidget(parent), m_displayMode(mode)
{
    const bool embedded = mode == DisplayMode::Embedded;
    m_backdrop = new AntFeedbackOverlay::Backdrop(this);
    installAntStyle<AntModalStyle>(this);
    setAttribute(Qt::WA_StyledBackground, false);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setFocusPolicy(embedded ? Qt::NoFocus : Qt::StrongFocus);
    if (!embedded)
        hide();

    m_dialog = new ModalPanel(embedded, this);
    m_headerWidget = new QWidget(m_dialog);
    m_bodyWidget = new QWidget(m_dialog);
    m_footerWidgetHost = new QWidget(m_dialog);

    auto* dialogLayout = new QVBoxLayout(m_dialog);
    dialogLayout->setContentsMargins(36, 32, 36, 32);
    dialogLayout->setSpacing(20);

    auto* headerLayout = new QHBoxLayout(m_headerWidget);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(12);

    m_commandIcon = new AntIcon(m_headerWidget);
    m_commandIcon->setIconTheme(Ant::IconTheme::Filled);
    m_commandIcon->setIconSize(22);
    m_commandIcon->setVisible(false);
    headerLayout->addWidget(m_commandIcon, 0, Qt::AlignTop);

    m_titleLabel = new QLabel(m_headerWidget);
    m_titleLabel->setWordWrap(true);
    headerLayout->addWidget(m_titleLabel, 1);

    m_closeButton = new AntFeedbackOverlay::CloseButton(antTheme->tokens().controlHeight, m_dialog);
    connect(m_closeButton, &QAbstractButton::clicked, this, [this]() { closeByCancel(); });
    m_closeButton->raise();

    auto* bodyLayout = new QVBoxLayout(m_bodyWidget);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(12);

    m_contentLabel = new QLabel(m_bodyWidget);
    m_contentLabel->setWordWrap(true);
    m_contentLabel->setTextFormat(Qt::PlainText);
    bodyLayout->addWidget(m_contentLabel);

    m_defaultFooterWidget = new QWidget(m_footerWidgetHost);
    auto* defaultFooterLayout = new QHBoxLayout(m_defaultFooterWidget);
    defaultFooterLayout->setContentsMargins(0, 0, 0, 0);
    defaultFooterLayout->setSpacing(8);
    defaultFooterLayout->addStretch();

    m_cancelButton = new AntButton(antLocale->text(kModalCancelTextKey), m_defaultFooterWidget);
    m_cancelButton->setButtonType(Ant::ButtonType::Default);
    connect(m_cancelButton, &AntButton::clicked, this, [this]() { closeByCancel(); });
    defaultFooterLayout->addWidget(m_cancelButton);

    m_okButton = new AntButton(antLocale->text(kModalOkTextKey), m_defaultFooterWidget);
    m_okButton->setButtonType(Ant::ButtonType::Primary);
    connect(m_okButton, &AntButton::clicked, this, [this]() {
        setOpen(false);
        Q_EMIT confirmed();
    });
    defaultFooterLayout->addWidget(m_okButton);

    m_okText = antLocale->text(kModalOkTextKey);
    m_cancelText = antLocale->text(kModalCancelTextKey);
    connect(antLocale, &AntLocale::languageChanged, this, [this](Ant::LocaleLanguage) {
        // 未被用户显式覆盖的按钮文案跟随语言切换
        if (!m_okTextCustomized)
        {
            m_okText = antLocale->text(kModalOkTextKey);
        }
        if (!m_cancelTextCustomized)
        {
            m_cancelText = antLocale->text(kModalCancelTextKey);
        }
        syncFooter();
        updateDialogGeometry();
    });

    auto* footerHostLayout = new QVBoxLayout(m_footerWidgetHost);
    footerHostLayout->setContentsMargins(0, 0, 0, 0);
    footerHostLayout->setSpacing(0);
    footerHostLayout->addWidget(m_defaultFooterWidget);

    dialogLayout->addWidget(m_headerWidget);
    dialogLayout->addWidget(m_bodyWidget);
    dialogLayout->addWidget(m_footerWidgetHost);

    // Animation: drives mask opacity (via style) and dialog scale/fade.
    if (embedded)
    {
        m_open = true;
        m_animProgress = 1.0;
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->addWidget(m_dialog);
        AntFeedbackOverlay::installPanelShadow(this);
    }
    else
    {
        m_dialogOpacity = new ModalZoomEffect(m_dialog);
        m_dialogOpacity->setOpacity(0.0);
        m_dialog->setGraphicsEffect(m_dialogOpacity);
    }

    m_animation = new QVariantAnimation(this);
    m_animation->setDuration(200);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_animProgress = v.toReal();
        applyAnimationProgress();
    });
    connect(m_animation, &QVariantAnimation::finished, this, [this]() {
        if (!m_open)
        {
            AntFeedbackOverlay::hideAndRestoreFocus(this, m_previousFocus);
        }
        else if (m_mask.blur)
            m_backdrop->schedule(m_hostWidget, true);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        refreshBackdrop();
        m_themeKey.clear();
        invalidateDialogGeometry();
        syncTheme();
        updateDialogGeometry();
        if (m_dialog)
        {
            m_dialog->update();
        }
        requestModalUpdate(rect(), QStringLiteral("theme"));
    });

    syncBody();
    syncFooter();
    syncTheme();
    syncModalPerfCounters();
}

qreal AntModal::animationProgress() const { return m_animProgress; }

// ── Command-style static API ──

static AntModal* createCommandModal(const QString& title, const QString& content,
                                     Ant::IconType icon, bool showCancel, QWidget* parent)
{
    auto* modal = new AntModal(parent ? parent : qApp->activeWindow());
    modal->setTitle(title);
    modal->setContent(content);
    modal->setShowCancel(showCancel);
    modal->setCommandIconType(icon);
    modal->setDialogWidth(416);
    modal->setClosable(false);
    modal->setMaskClosable(false);
    modal->setCentered(false);
    modal->setOkText(antLocale->text(kModalOkTextKey));
    modal->setOpen(true);
    return modal;
}

AntModal* AntModal::info(const QString& title, const QString& content, QWidget* parent)
{
    return createCommandModal(title, content, Ant::IconType::InfoCircle, false, parent);
}

AntModal* AntModal::success(const QString& title, const QString& content, QWidget* parent)
{
    return createCommandModal(title, content, Ant::IconType::CheckCircle, false, parent);
}

AntModal* AntModal::warning(const QString& title, const QString& content, QWidget* parent)
{
    return createCommandModal(title, content, Ant::IconType::ExclamationCircle, false, parent);
}

AntModal* AntModal::error(const QString& title, const QString& content, QWidget* parent)
{
    return createCommandModal(title, content, Ant::IconType::CloseCircle, false, parent);
}

AntModal* AntModal::confirm(const QString& title, const QString& content, QWidget* parent)
{
    return createCommandModal(title, content, Ant::IconType::ExclamationCircle, true, parent);
}

AntModal::~AntModal()
{
    releaseHostWidget();
}

void AntModal::setKeyboard(bool enabled)
{
    if (m_keyboard == enabled)
        return;
    m_keyboard = enabled;
    Q_EMIT keyboardChanged(enabled);
}

bool AntModal::focusNextPrevChild(bool next)
{
    return m_displayMode == DisplayMode::Overlay && isVisible()
        ? AntFeedbackOverlay::cycleFocus(this, next) : QWidget::focusNextPrevChild(next);
}

void AntModal::refreshBackdrop()
{
    if (m_displayMode == DisplayMode::Overlay && m_open && m_mask.blur)
        m_backdrop->schedule(m_hostWidget);
    else
        m_backdrop->clear();
}

QString AntModal::title() const { return m_title; }

void AntModal::setTitle(const QString& title)
{
    if (m_title == title)
    {
        return;
    }
    m_title = title;
    syncTheme();
    updateDialogGeometry();
    if (m_dialog)
    {
        requestModalUpdate(m_dialog->geometry(), QStringLiteral("title"));
    }
    Q_EMIT titleChanged(m_title);
}

QString AntModal::content() const { return m_content; }

void AntModal::setContent(const QString& content)
{
    if (m_content == content)
    {
        return;
    }
    m_content = content;
    syncBody();
    updateDialogGeometry();
    if (m_dialog)
    {
        requestModalUpdate(m_dialog->geometry(), QStringLiteral("content"));
    }
    Q_EMIT contentChanged(m_content);
}

bool AntModal::isOpen() const { return m_open; }

void AntModal::setOpen(bool open)
{
    if (m_open == open)
    {
        return;
    }

    m_open = open;
    if (m_displayMode == DisplayMode::Embedded)
    {
        m_animProgress = open ? 1.0 : 0.0;
        setVisible(open);
    }
    else if (m_open)
    {
        ensureHostWidget();
        m_maskPressed = false;
        AntFeedbackOverlay::rememberFocus(this, m_previousFocus);
        updateOverlayGeometry();
        show();
        raise();
        activateWindow();
        setFocus(Qt::OtherFocusReason);
        if (m_closeButton->isVisible())
            m_closeButton->setFocus(Qt::OtherFocusReason);
        else if (m_okButton && m_okButton->isVisible())
        {
            m_okButton->setFocus(Qt::OtherFocusReason);
        }
        startOpenAnimation();
    }
    else
    {
        startCloseAnimation();
    }

    Q_EMIT openChanged(m_open);
}

void AntModal::startOpenAnimation()
{
    if (!m_animation || !m_dialog)
    {
        return;
    }
    m_animation->stop();
    m_animation->setStartValue(m_animProgress);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
    m_animation->setEndValue(1.0);
    m_animation->start();
}

void AntModal::startCloseAnimation()
{
    if (!m_animation || !m_dialog)
    {
        hide();
        return;
    }
    m_animation->stop();
    m_animation->setStartValue(m_animProgress);
    m_animation->setEasingCurve(QEasingCurve::InCubic);
    m_animation->setEndValue(0.0);
    m_animation->start();
}

void AntModal::applyAnimationProgress()
{
    if (!m_dialog)
    {
        return;
    }
    if (m_dialogOpacity)
    {
        m_dialogOpacity->setOpacity(m_animProgress);
    }
    requestModalUpdate(rect(), QStringLiteral("animation"), true);
}

bool AntModal::isClosable() const { return m_closable; }

void AntModal::setClosable(bool closable)
{
    if (m_closable == closable)
    {
        return;
    }
    m_closable = closable;
    syncTheme();
    updateDialogGeometry();
    if (m_headerWidget)
    {
        requestModalUpdate(m_headerWidget->geometry().translated(m_dialog ? m_dialog->pos() : QPoint()),
                           QStringLiteral("closable"));
    }
    Q_EMIT closableChanged(m_closable);
}

bool AntModal::isMaskClosable() const { return m_maskClosable; }

void AntModal::setMaskClosable(bool closable)
{
    if (m_maskClosable == closable)
    {
        return;
    }
    m_maskClosable = closable;
    m_mask.closable = closable;
    Q_EMIT maskClosableChanged(m_maskClosable);
    Q_EMIT maskChanged(m_mask);
}

Ant::MaskConfig AntModal::mask() const { return m_mask; }

void AntModal::setMask(const Ant::MaskConfig& mask)
{
    if (m_mask == mask)
    {
        return;
    }
    const bool blurChanged = m_mask.blur != mask.blur;
    const bool closableChanged = m_maskClosable != mask.closable;
    m_mask = mask;
    m_maskClosable = mask.closable;
    if (blurChanged)
    {
        refreshBackdrop();
        requestModalUpdate(rect(), QStringLiteral("mask"), true);
    }
    if (closableChanged)
        Q_EMIT maskClosableChanged(m_maskClosable);
    Q_EMIT maskChanged(m_mask);
}

bool AntModal::isCentered() const { return m_centered; }

void AntModal::setCentered(bool centered)
{
    if (m_centered == centered)
    {
        return;
    }
    m_centered = centered;
    invalidateDialogGeometry();
    updateDialogGeometry();
    Q_EMIT centeredChanged(m_centered);
}

int AntModal::dialogWidth() const { return m_dialogWidth; }

void AntModal::setDialogWidth(int width)
{
    width = qMax(360, width);
    if (m_dialogWidth == width)
    {
        return;
    }
    m_dialogWidth = width;
    invalidateDialogGeometry();
    updateDialogGeometry();
    Q_EMIT dialogWidthChanged(m_dialogWidth);
}

QString AntModal::okText() const { return m_okText; }

void AntModal::setOkText(const QString& text)
{
    if (m_okText == text)
    {
        return;
    }
    m_okText = text;
    m_okTextCustomized = true;
    syncFooter();
    updateDialogGeometry();
    Q_EMIT okTextChanged(m_okText);
}

QString AntModal::cancelText() const { return m_cancelText; }

void AntModal::setCancelText(const QString& text)
{
    if (m_cancelText == text)
    {
        return;
    }
    m_cancelText = text;
    m_cancelTextCustomized = true;
    syncFooter();
    updateDialogGeometry();
    Q_EMIT cancelTextChanged(m_cancelText);
}

bool AntModal::showCancel() const { return m_showCancel; }

void AntModal::setShowCancel(bool show)
{
    if (m_showCancel == show)
    {
        return;
    }
    m_showCancel = show;
    syncFooter();
    updateDialogGeometry();
    Q_EMIT showCancelChanged(m_showCancel);
}

Ant::IconType AntModal::commandIconType() const { return m_commandIconType; }

void AntModal::setCommandIconType(Ant::IconType iconType)
{
    if (m_commandIconType == iconType)
    {
        return;
    }
    m_commandIconType = iconType;
    syncTheme();
    updateDialogGeometry();
    if (m_headerWidget)
    {
        requestModalUpdate(m_headerWidget->geometry().translated(m_dialog ? m_dialog->pos() : QPoint()),
                           QStringLiteral("icon"));
    }
}

QWidget* AntModal::contentWidget() const
{
    return m_customContentWidget;
}

void AntModal::setContentWidget(QWidget* widget)
{
    if (m_customContentWidget == widget)
    {
        return;
    }

    if (m_customContentWidget)
    {
        m_customContentWidget->setParent(nullptr);
    }

    m_customContentWidget = widget;
    if (m_customContentWidget)
    {
        m_customContentWidget->setParent(m_bodyWidget);
        if (auto* layout = qobject_cast<QVBoxLayout*>(m_bodyWidget->layout()))
        {
            layout->addWidget(m_customContentWidget);
        }
        m_customContentWidget->show();
    }

    syncBody();
    updateDialogGeometry();
}

QWidget* AntModal::footerWidget() const
{
    return m_customFooterWidget;
}

void AntModal::setFooterWidget(QWidget* widget)
{
    if (m_customFooterWidget == widget)
    {
        return;
    }

    if (m_customFooterWidget)
    {
        m_customFooterWidget->setParent(nullptr);
    }

    m_customFooterWidget = widget;
    if (m_customFooterWidget)
    {
        m_customFooterWidget->setParent(m_footerWidgetHost);
        if (auto* layout = qobject_cast<QVBoxLayout*>(m_footerWidgetHost->layout()))
        {
            layout->addWidget(m_customFooterWidget);
        }
        m_customFooterWidget->show();
    }

    syncFooter();
    updateDialogGeometry();
}

bool AntModal::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_hostWidget)
    {
        switch (event->type())
        {
        case QEvent::UpdateRequest:
            if (m_open && m_mask.blur && m_animation->state() == QAbstractAnimation::Stopped)
                m_backdrop->schedule(m_hostWidget, true);
            break;
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::Show:
            if (m_open)
            {
                updateOverlayGeometry();
            }
            break;
        case QEvent::Hide:
        case QEvent::Close:
            if (m_open)
            {
                setOpen(false);
            }
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntModal::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntModal::mousePressEvent(QMouseEvent* event)
{
    const QRect panel = m_dialog->geometry().adjusted(kModalShadowMargin, kModalShadowMargin, -kModalShadowMargin, -kModalShadowMargin);
    m_maskPressed = m_displayMode == DisplayMode::Overlay && m_open && m_maskClosable &&
                    event->button() == Qt::LeftButton && !panel.contains(event->pos());
    event->accept();
}

void AntModal::mouseReleaseEvent(QMouseEvent* event)
{
    const QRect panel = m_dialog->geometry().adjusted(kModalShadowMargin, kModalShadowMargin, -kModalShadowMargin, -kModalShadowMargin);
    const bool dismiss = m_maskPressed && m_open && m_maskClosable
        && event->button() == Qt::LeftButton && !panel.contains(event->pos());
    m_maskPressed = false;
    event->accept();
    if (dismiss)
        closeByCancel();
}

void AntModal::mouseMoveEvent(QMouseEvent* event)
{
    QWidget::mouseMoveEvent(event);
}

void AntModal::leaveEvent(QEvent* event)
{
    QWidget::leaveEvent(event);
}

void AntModal::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && m_keyboard && m_open)
    {
        closeByCancel();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntModal::resizeEvent(QResizeEvent* event)
{
    invalidateDialogGeometry();
    QWidget::resizeEvent(event);
    if (m_displayMode == DisplayMode::Embedded)
        updateDialogGeometry();
    refreshBackdrop();
}

void AntModal::showEvent(QShowEvent* event)
{
    updateOverlayGeometry();
    QWidget::showEvent(event);
    refreshBackdrop();
}

void AntModal::hideEvent(QHideEvent* event)
{
    m_backdrop->clear();
    QWidget::hideEvent(event);
}

void AntModal::ensureHostWidget()
{
    QWidget* parent = parentWidget();
    QWidget* host = parent ? parent->window() : nullptr;
    if ((!host || host->size().isEmpty()) && parent && !parent->size().isEmpty())
    {
        host = parent;
    }
    if (!host)
    {
        return;
    }
    if (m_hostWidget == host)
    {
        if (parentWidget() != host)
        {
            setParent(host);
        }
        return;
    }

    releaseHostWidget();
    m_hostWidget = host;
    setParent(m_hostWidget);
    m_hostWidget->installEventFilter(this);
}

void AntModal::releaseHostWidget()
{
    if (m_hostWidget)
    {
        m_hostWidget->removeEventFilter(this);
        m_hostWidget = nullptr;
    }
}

void AntModal::syncBody()
{
    const QString key = m_content + QLatin1Char('|') + QString::number(reinterpret_cast<quintptr>(m_customContentWidget));
    if (m_bodyKey == key)
    {
        ++m_bodySyncSkipCount;
        syncModalPerfCounters();
        return;
    }

    m_bodyKey = key;
    ++m_bodySyncApplyCount;
    m_contentLabel->setText(m_content);
    m_contentLabel->setVisible(!m_content.isEmpty());
    if (m_customContentWidget)
    {
        m_customContentWidget->show();
    }
    m_bodyWidget->setVisible(!m_content.isEmpty() || m_customContentWidget != nullptr);
    invalidateDialogGeometry();
    syncModalPerfCounters();
}

void AntModal::syncFooter()
{
    const QString key = m_cancelText + QLatin1Char('|') + m_okText + QLatin1Char('|') +
                        QString::number(m_showCancel ? 1 : 0) + QLatin1Char('|') +
                        QString::number(reinterpret_cast<quintptr>(m_customFooterWidget));
    if (m_footerKey == key)
    {
        ++m_footerSyncSkipCount;
        syncModalPerfCounters();
        return;
    }

    m_footerKey = key;
    ++m_footerSyncApplyCount;
    m_cancelButton->setText(m_cancelText);
    m_okButton->setText(m_okText);
    m_cancelButton->setVisible(m_showCancel);
    const bool hasDefaultFooter = m_customFooterWidget == nullptr;
    m_defaultFooterWidget->setVisible(hasDefaultFooter);
    if (m_customFooterWidget)
    {
        m_customFooterWidget->show();
    }
    m_footerWidgetHost->setVisible(hasDefaultFooter || m_customFooterWidget != nullptr);
    invalidateDialogGeometry();
    syncModalPerfCounters();
}

void AntModal::syncTheme()
{
    const auto& token = antTheme->tokens();
    const QString key = QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9|%10|%11|%12|%13|%14|%15|%16")
                            .arg(static_cast<int>(antTheme->themeMode()))
                            .arg(m_title)
                            .arg(m_closable ? 1 : 0)
                            .arg(static_cast<int>(m_commandIconType))
                            .arg(token.fontSize)
                            .arg(token.fontSizeLG)
                            .arg(token.paddingLG)
                            .arg(token.paddingMD)
                            .arg(token.marginSM)
                            .arg(token.borderRadiusLG)
                            .arg(token.colorText.rgba())
                            .arg(token.colorPrimary.rgba())
                            .arg(token.colorSuccess.rgba())
                            .arg(token.colorWarning.rgba())
                            .arg(token.colorError.rgba())
                            .arg(font().toString());
    if (m_themeKey == key)
    {
        ++m_themeSkipCount;
        syncModalPerfCounters();
        return;
    }

    m_themeKey = key;
    ++m_themeApplyCount;

    if (auto* dialogLayout = qobject_cast<QVBoxLayout*>(m_dialog->layout()))
    {
        const int inset = m_displayMode == DisplayMode::Embedded ? 0 : kModalShadowMargin;
        dialogLayout->setContentsMargins(token.paddingLG + inset, token.paddingMD + inset,
                                         token.paddingLG + inset, token.paddingMD + inset);
        dialogLayout->setSpacing(0);
        m_headerWidget->layout()->setContentsMargins(0, 0, m_closable ? token.controlHeightSM : 0, token.marginXS);
        m_footerWidgetHost->layout()->setContentsMargins(0, token.marginSM, 0, 0);
        m_titleLabel->setMinimumHeight(token.controlHeightSM);
        m_contentLabel->setMinimumHeight(qRound(token.fontSize * token.lineHeight));
        m_headerWidget->setVisible(!m_title.isEmpty() || m_commandIconType != Ant::IconType::None);
        const int indent = m_commandIconType == Ant::IconType::None ? 0 : 22 + token.marginSM;
        m_bodyWidget->layout()->setContentsMargins(indent, 0, 0, 0);
    }

    QFont titleFont = font();
    titleFont.setPixelSize(token.fontSizeLG);
    titleFont.setWeight(QFont::DemiBold);
    m_titleLabel->setFont(titleFont);
    QPalette titlePalette = m_titleLabel->palette();
    titlePalette.setColor(QPalette::WindowText, token.colorText);
    m_titleLabel->setPalette(titlePalette);
    m_titleLabel->setText(m_title.isEmpty() ? QStringLiteral("Modal") : m_title);

    if (m_commandIcon)
    {
        m_commandIcon->setIconType(m_commandIconType);
        m_commandIcon->setIconTheme(Ant::IconTheme::Filled);
        m_commandIcon->setIconSize(22);
        m_commandIcon->setColor(commandIconColor());
        m_commandIcon->setVisible(m_commandIconType != Ant::IconType::None);
    }

    QFont contentFont = font();
    contentFont.setPixelSize(token.fontSize);
    contentFont.setWeight(QFont::Normal);
    m_contentLabel->setFont(contentFont);
    QPalette contentPalette = m_contentLabel->palette();
    contentPalette.setColor(QPalette::WindowText, token.colorText);
    m_contentLabel->setPalette(contentPalette);

    m_closeButton->setVisible(m_closable);
    m_titleLabel->setVisible(!m_title.isEmpty());

    if (m_cancelButton)
    {
        m_cancelButton->setButtonType(Ant::ButtonType::Default);
    }
    if (m_okButton)
    {
        m_okButton->setButtonType(Ant::ButtonType::Primary);
    }
    invalidateDialogGeometry();
    syncModalPerfCounters();
}

void AntModal::updateOverlayGeometry()
{
    if (m_displayMode == DisplayMode::Embedded)
    {
        updateDialogGeometry();
        return;
    }
    const QRect targetGeometry = m_hostWidget ? QRect(QPoint(0, 0), m_hostWidget->size()) : fallbackGeometry();
    if (geometry() == targetGeometry)
    {
        ++m_overlayGeometrySkipCount;
    }
    else
    {
        setGeometry(targetGeometry);
        invalidateDialogGeometry();
        ++m_overlayGeometryApplyCount;
    }
    syncModalPerfCounters();
    updateDialogGeometry();
}

void AntModal::updateDialogGeometry()
{
    if (!m_dialog)
    {
        return;
    }

    syncTheme();
    if (m_displayMode == DisplayMode::Embedded)
    {
        const int inset = antTheme->tokens().marginSM;
        m_closeButton->move(width() - inset - m_closeButton->width(), inset);
        updateGeometry();
        return;
    }
    const DialogGeometryCache& cache = dialogGeometryCache();
    const int inset = kModalShadowMargin + antTheme->tokens().marginSM;
    m_closeButton->move(cache.geometry.width() - inset - m_closeButton->width(), inset);
    if (m_dialog->geometry() == cache.geometry)
    {
        ++m_dialogGeometrySkipCount;
        syncModalPerfCounters();
        return;
    }

    m_dialog->setGeometry(cache.geometry);
    ++m_dialogGeometryApplyCount;
    syncModalPerfCounters();
}

const AntModal::DialogGeometryCache& AntModal::dialogGeometryCache()
{
    const QSize overlaySize = size();
    if (m_dialogGeometryCache.valid && m_dialogGeometryCache.overlaySize == overlaySize &&
        m_dialogGeometryCache.dialogWidth == m_dialogWidth && m_dialogGeometryCache.centered == m_centered)
    {
        ++m_dialogGeometryCacheHitCount;
        syncModalPerfCounters();
        return m_dialogGeometryCache;
    }

    ++m_dialogGeometryBuildCount;
    m_dialogGeometryCache.valid = true;
    m_dialogGeometryCache.overlaySize = overlaySize;
    m_dialogGeometryCache.dialogWidth = m_dialogWidth;
    m_dialogGeometryCache.centered = m_centered;

    const int horizontalMargin = antTheme->tokens().margin;
    const int maxWidth = qMax(1, width() - horizontalMargin * 2);
    const int targetWidth = qMin(m_dialogWidth, maxWidth);
    const int fullWidth = targetWidth + kModalShadowMargin * 2;

    if (m_dialog->minimumWidth() != fullWidth || m_dialog->maximumWidth() != fullWidth)
    {
        m_dialog->setFixedWidth(fullWidth);
    }
    m_dialog->adjustSize();

    QSize dialogSize = m_dialog->sizeHint();
    dialogSize.setWidth(fullWidth);
    if (m_dialog->layout()->hasHeightForWidth())
        dialogSize.setHeight(m_dialog->layout()->heightForWidth(fullWidth));
    dialogSize.setHeight(qMin(dialogSize.height(), qMax(1, height() + kModalShadowMargin * 2 - 32)));

    const int x = (width() - dialogSize.width()) / 2;
    int y = 64;
    if (m_centered)
    {
        y = (height() - dialogSize.height()) / 2;
    }
    else
    {
        // Keep the visible panel top aligned to AntD's 100px offset while the widget owns a transparent shadow margin.
        y = qMin(kModalVisibleTopOffset - kModalShadowMargin, qMax(16 - kModalShadowMargin, height() - dialogSize.height() + kModalShadowMargin - 16));
    }
    m_dialogGeometryCache.targetWidth = targetWidth;
    m_dialogGeometryCache.size = dialogSize;
    m_dialogGeometryCache.geometry = QRect(QPoint(x, qMax(16 - kModalShadowMargin, y)), dialogSize);
    syncModalPerfCounters();
    return m_dialogGeometryCache;
}

void AntModal::invalidateDialogGeometry() const
{
    m_dialogGeometryCache.valid = false;
}

void AntModal::requestModalUpdate(const QRect& region, const QString& mode, bool maskScoped)
{
    m_lastUpdateMode = mode;
    if (maskScoped)
    {
        ++m_maskRegionUpdateCount;
    }
    syncModalPerfCounters();

    if (!isVisible())
    {
        return;
    }

    const QRect dirty = region.isValid() ? region.intersected(rect()) : rect();
    if (dirty.isEmpty())
    {
        return;
    }
    update(dirty);
}

void AntModal::syncModalPerfCounters() const
{
    auto* that = const_cast<AntModal*>(this);
    that->setProperty("antModalDialogGeometryBuildCount", m_dialogGeometryBuildCount);
    that->setProperty("antModalDialogGeometryCacheHitCount", m_dialogGeometryCacheHitCount);
    that->setProperty("antModalOverlayGeometryApplyCount", m_overlayGeometryApplyCount);
    that->setProperty("antModalOverlayGeometrySkipCount", m_overlayGeometrySkipCount);
    that->setProperty("antModalDialogGeometryApplyCount", m_dialogGeometryApplyCount);
    that->setProperty("antModalDialogGeometrySkipCount", m_dialogGeometrySkipCount);
    that->setProperty("antModalThemeApplyCount", m_themeApplyCount);
    that->setProperty("antModalThemeSkipCount", m_themeSkipCount);
    that->setProperty("antModalBodySyncApplyCount", m_bodySyncApplyCount);
    that->setProperty("antModalBodySyncSkipCount", m_bodySyncSkipCount);
    that->setProperty("antModalFooterSyncApplyCount", m_footerSyncApplyCount);
    that->setProperty("antModalFooterSyncSkipCount", m_footerSyncSkipCount);
    that->setProperty("antModalMaskRegionUpdateCount", m_maskRegionUpdateCount);
    that->setProperty("antModalLastUpdateMode", m_lastUpdateMode);
}

void AntModal::closeByCancel()
{
    setOpen(false);
    Q_EMIT canceled();
}

QColor AntModal::commandIconColor() const
{
    const auto& token = antTheme->tokens();
    switch (m_commandIconType)
    {
    case Ant::IconType::CheckCircle:
        return token.colorSuccess;
    case Ant::IconType::ExclamationCircle:
        return token.colorWarning;
    case Ant::IconType::CloseCircle:
        return token.colorError;
    case Ant::IconType::InfoCircle:
        return token.colorPrimary;
    case Ant::IconType::None:
    default:
        return token.colorText;
    }
}
