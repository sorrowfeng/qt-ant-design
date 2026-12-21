#include "AntPopconfirm.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include "AntButton.h"
#include "AntFeedbackOverlay_p.h"
#include "AntPopover.h"
#include "core/AntLocale.h"
#include "core/AntTheme.h"
#include "styles/AntPopconfirmStyle.h"

AntPopconfirm::AntPopconfirm(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntPopconfirmStyle>(this);
    m_okText = antLocale->text(QStringLiteral("Popconfirm.okText"));
    m_cancelText = antLocale->text(QStringLiteral("Popconfirm.cancelText"));
    connect(antLocale, &AntLocale::languageChanged, this, [this](Ant::LocaleLanguage) {
        if (!m_okTextCustomized)
        {
            m_okText = antLocale->text(QStringLiteral("Popconfirm.okText"));
        }
        if (!m_cancelTextCustomized)
        {
            m_cancelText = antLocale->text(QStringLiteral("Popconfirm.cancelText"));
        }
        rebuildActionWidget();
        syncPopoverContent();
    });
    m_popover = new AntPopover(this);
    m_popover->setTrigger(Ant::PopoverTrigger::Click);
    m_popover->setTitle(QString());
    m_popover->setTitleIconType(Ant::IconType::ExclamationCircle);
    connect(m_popover, &AntPopover::openChanged, this, &AntPopconfirm::openChanged);

    rebuildActionWidget();
    syncPopoverContent();
    syncPopconfirmPerfCounters();
}

QString AntPopconfirm::title() const { return m_title; }

void AntPopconfirm::setTitle(const QString& title)
{
    if (m_title == title)
    {
        return;
    }
    m_title = title;
    syncPopoverContent();
    Q_EMIT titleChanged(m_title);
}

QString AntPopconfirm::description() const { return m_description; }

void AntPopconfirm::setDescription(const QString& description)
{
    if (m_description == description)
    {
        return;
    }
    m_description = description;
    syncPopoverContent();
    Q_EMIT descriptionChanged(m_description);
}

QString AntPopconfirm::okText() const { return m_okText; }

void AntPopconfirm::setOkText(const QString& text)
{
    if (m_okText == text)
    {
        return;
    }
    m_okText = text;
    m_okTextCustomized = true;
    rebuildActionWidget();
    Q_EMIT okTextChanged(m_okText);
}

QString AntPopconfirm::cancelText() const { return m_cancelText; }

void AntPopconfirm::setCancelText(const QString& text)
{
    if (m_cancelText == text)
    {
        return;
    }
    m_cancelText = text;
    m_cancelTextCustomized = true;
    rebuildActionWidget();
    Q_EMIT cancelTextChanged(m_cancelText);
}

bool AntPopconfirm::showCancel() const { return m_showCancel; }

void AntPopconfirm::setShowCancel(bool show)
{
    if (m_showCancel == show)
    {
        return;
    }
    m_showCancel = show;
    rebuildActionWidget();
    Q_EMIT showCancelChanged(m_showCancel);
}

bool AntPopconfirm::isDisabled() const { return m_disabled; }

void AntPopconfirm::setDisabled(bool disabled)
{
    if (isEnabled() != !disabled)
    {
        QWidget::setEnabled(!disabled);
    }
    syncDisabledState(disabled);
}

void AntPopconfirm::syncDisabledState(bool disabled)
{
    if (m_disabled == disabled)
    {
        return;
    }
    m_disabled = disabled;
    if (m_disabled && !m_embedded)
    {
        m_popover->setOpen(false);
        m_popover->setTarget(nullptr);
    }
    else if (!m_embedded)
    {
        m_popover->setTarget(m_target.data());
    }
    Q_EMIT disabledChanged(m_disabled);
}

void AntPopconfirm::changeEvent(QEvent* event)
{
    if (event && event->type() == QEvent::EnabledChange)
    {
        syncDisabledState(!isEnabled());
    }
    QWidget::changeEvent(event);
}

Ant::Placement AntPopconfirm::placement() const
{
    return m_popover->placement();
}

void AntPopconfirm::setPlacement(Ant::Placement placement)
{
    if (m_popover->placement() == placement)
    {
        return;
    }
    m_popover->setPlacement(placement);
    Q_EMIT placementChanged(placement);
}

QWidget* AntPopconfirm::target() const
{
    return m_target.data();
}

void AntPopconfirm::setTarget(QWidget* target)
{
    if (m_target == target)
    {
        return;
    }
    m_target = target;
    m_popover->setTarget(m_disabled || m_embedded ? nullptr : m_target.data());
}

void AntPopconfirm::setEmbedded(bool embedded)
{
    if (m_embedded == embedded)
        return;

    m_popover->setOpen(false);
    m_embedded = embedded;
    m_popover->setTarget(m_embedded || m_disabled ? nullptr : m_target.data());
    if (m_embedded)
    {
        m_popover->setWindowFlags(Qt::Widget);
        m_popover->setGeometry(rect());
        if (!graphicsEffect())
        {
            AntFeedbackOverlay::installPanelShadow(this, [popover = QPointer<AntPopover>(m_popover)] {
                return popover && popover->isVisible() ? QRectF(popover->bubbleRect()) : QRectF();
            });
            m_panelShadow = graphicsEffect();
        }
        m_popover->show();
    }
    else
    {
        if (m_panelShadow)
            setGraphicsEffect(nullptr);
        m_popover->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    }
    updateGeometry();
    Q_EMIT embeddedChanged(m_embedded);
}

QSize AntPopconfirm::sizeHint() const
{
    return m_embedded ? m_popover->sizeHint() : QWidget::sizeHint();
}

void AntPopconfirm::resizeEvent(QResizeEvent* event)
{
    if (m_embedded)
        m_popover->setGeometry(rect());
    QWidget::resizeEvent(event);
}

bool AntPopconfirm::isOpen() const
{
    return m_embedded ? !m_popover->isHidden() : m_popover->isOpen();
}

void AntPopconfirm::setOpen(bool open)
{
    if (m_embedded)
    {
        if (isOpen() != open)
        {
            m_popover->setVisible(open);
            Q_EMIT openChanged(open);
        }
        return;
    }
    if (m_disabled)
    {
        m_popover->setOpen(false);
        return;
    }
    m_popover->setOpen(open);
}

void AntPopconfirm::rebuildActionWidget()
{
    const QString key = m_cancelText + QLatin1Char('|') + m_okText + QLatin1Char('|') +
                        QString::number(m_showCancel ? 1 : 0);
    if (m_actionContainer && m_actionSyncKey == key)
    {
        ++m_actionSyncSkipCount;
        m_lastSyncMode = QStringLiteral("actionSkip");
        syncPopconfirmPerfCounters();
        return;
    }

    if (!m_actionContainer)
    {
        m_actionContainer = new QWidget(m_popover);
        m_actionContainer->setObjectName(QStringLiteral("AntPopconfirmActionContainer"));
        auto* layout = new QHBoxLayout(m_actionContainer);
        const int gap = antTheme->tokens().marginXS;
        layout->setContentsMargins(gap, 0, 0, 0);
        layout->setSpacing(gap);

        m_cancelButton = new AntButton(m_cancelText, m_actionContainer);
        m_cancelButton->setObjectName(QStringLiteral("AntPopconfirmCancelButton"));
        m_cancelButton->setButtonType(Ant::ButtonType::Default);
        m_cancelButton->setButtonSize(Ant::Size::Small);
        connect(m_cancelButton, &AntButton::clicked, this, [this]() {
            if (!m_embedded)
                m_popover->setOpen(false);
            Q_EMIT cancelRequested();
        });
        layout->addWidget(m_cancelButton);

        m_okButton = new AntButton(m_okText, m_actionContainer);
        m_okButton->setObjectName(QStringLiteral("AntPopconfirmOkButton"));
        m_okButton->setButtonType(Ant::ButtonType::Primary);
        m_okButton->setButtonSize(Ant::Size::Small);
        connect(m_okButton, &AntButton::clicked, this, [this]() {
            if (!m_embedded)
                m_popover->setOpen(false);
            Q_EMIT confirmRequested();
        });
        layout->addWidget(m_okButton);

        ++m_actionBuildCount;
    }

    if (m_cancelButton)
    {
        m_cancelButton->setText(m_cancelText);
        m_cancelButton->setVisible(m_showCancel);
    }
    if (m_okButton)
    {
        m_okButton->setText(m_okText);
    }

    if (m_popover->actionWidget() != m_actionContainer)
    {
        m_popover->setActionWidget(m_actionContainer);
        ++m_actionAttachCount;
    }
    else
    {
        m_actionContainer->updateGeometry();
        if (m_embedded)
        {
            m_popover->syncActionGeometry();
            updateGeometry();
        }
        else
            m_popover->adjustSize();
        m_popover->update();
    }

    m_actionSyncKey = key;
    ++m_actionSyncApplyCount;
    m_lastSyncMode = QStringLiteral("action");
    syncPopconfirmPerfCounters();
}

void AntPopconfirm::syncPopoverContent()
{
    const QString titleText = m_title.isEmpty() ? QStringLiteral("Are you sure?") : m_title;
    if (m_syncedTitle == titleText && m_syncedDescription == m_description)
    {
        ++m_contentSyncSkipCount;
        m_lastSyncMode = QStringLiteral("contentSkip");
        syncPopconfirmPerfCounters();
        return;
    }

    m_popover->setTitle(titleText);
    m_popover->setContent(m_description);
    if (m_embedded)
        updateGeometry();
    m_syncedTitle = titleText;
    m_syncedDescription = m_description;
    ++m_contentSyncApplyCount;
    m_lastSyncMode = QStringLiteral("content");
    syncPopconfirmPerfCounters();
}

void AntPopconfirm::syncPopconfirmPerfCounters() const
{
    auto* that = const_cast<AntPopconfirm*>(this);
    that->setProperty("antPopconfirmActionBuildCount", m_actionBuildCount);
    that->setProperty("antPopconfirmActionSyncApplyCount", m_actionSyncApplyCount);
    that->setProperty("antPopconfirmActionSyncSkipCount", m_actionSyncSkipCount);
    that->setProperty("antPopconfirmActionAttachCount", m_actionAttachCount);
    that->setProperty("antPopconfirmContentSyncApplyCount", m_contentSyncApplyCount);
    that->setProperty("antPopconfirmContentSyncSkipCount", m_contentSyncSkipCount);
    that->setProperty("antPopconfirmLastSyncMode", m_lastSyncMode);
}
