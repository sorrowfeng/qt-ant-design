#include "AntCascader.h"
#include "styles/AntPickerStyle_p.h"

#include <QApplication>
#include <QFocusEvent>
#include <QFrame>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QScreen>
#include <QScrollBar>
#include <QSizePolicy>

#include <algorithm>

#include "../styles/AntCascaderStyle.h"
#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"
#include "styles/AntPalette.h"

#include "CascaderPopup.h"

AntCascader::AntCascader(QWidget* parent)
    : QWidget(parent)
{
    AntFieldStyle::initialize(m_frameTransition, this, 300);
    connect(antTheme, &AntTheme::themeChanged, this, &AntCascader::updateFrame);
    connect(this, &AntCascader::sizeChanged, this, &AntCascader::updateFrame);
    connect(this, &AntCascader::variantChanged, this, &AntCascader::updateFrame);
    connect(this, &AntCascader::statusChanged, this, &AntCascader::updateFrame);
    connect(this, &AntCascader::openChanged, this, &AntCascader::updateFrame);

    setAttribute(Qt::WA_Hover, true);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_popup = new CascaderPopup(this);

    m_arrowAnimation = new QPropertyAnimation(this, "arrowRotation", this);
    m_arrowAnimation->setDuration(160);
    m_arrowAnimation->setEasingCurve(QEasingCurve::OutCubic);

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        if (m_popup)
        {
            auto* popup = static_cast<CascaderPopup*>(m_popup);
            popup->invalidateCaches();
            if (m_popup->isVisible())
            {
                popup->rebuildColumns();
                popup->updateSizeAndPosition();
                m_popup->update();
            }
        }
        update();
    });

    auto* cascaderStyle = new AntCascaderStyle(style());
    cascaderStyle->setParent(this);
    setStyle(cascaderStyle);

    updateCursor();
    syncCascaderPerfCounters();
}

AntCascader::~AntCascader()
{
    if (qApp)
    {
        qApp->removeEventFilter(this);
    }
    delete m_popup;
    m_popup = nullptr;
}

QVector<AntCascaderOption> AntCascader::options() const
{
    return m_options;
}

void AntCascader::setOptions(const QVector<AntCascaderOption>& options)
{
    m_options = options;
    resolveLeafFlags(m_options);
    ++m_optionsRevision;
    if (m_optionsRevision == 0)
    {
        m_optionsRevision = 1;
    }
    if (m_popup)
    {
        static_cast<CascaderPopup*>(m_popup)->invalidateCaches();
        updatePopupPosition();
    }
    update();
    emit optionsChanged();
}

QStringList AntCascader::value() const
{
    return m_value;
}

void AntCascader::setValue(const QStringList& path)
{
    if (m_value == path)
    {
        return;
    }

    m_value = path;
    update();
    emit valueChanged(m_value);
}

QString AntCascader::placeholder() const
{
    return m_placeholder;
}

void AntCascader::setPlaceholder(const QString& placeholder)
{
    if (m_placeholder == placeholder)
    {
        return;
    }
    m_placeholder = placeholder;
    update();
    emit placeholderChanged(m_placeholder);
}

bool AntCascader::allowClear() const
{
    return m_allowClear;
}

void AntCascader::setAllowClear(bool allowClear)
{
    if (m_allowClear == allowClear)
    {
        return;
    }
    m_allowClear = allowClear;
    update();
    emit allowClearChanged(m_allowClear);
}

Ant::Size AntCascader::size() const
{
    return m_size;
}

void AntCascader::setSize(Ant::Size size)
{
    if (m_size == size)
    {
        return;
    }
    m_size = size;
    updateGeometry();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT cascaderSizeChanged(m_size);
}

Ant::Status AntCascader::status() const
{
    return m_status;
}

void AntCascader::setStatus(Ant::Status status)
{
    if (m_status == status)
    {
        return;
    }
    m_status = status;
    update();
    emit statusChanged(m_status);
}

Ant::Variant AntCascader::variant() const
{
    return m_variant;
}

void AntCascader::setVariant(Ant::Variant variant)
{
    if (m_variant == variant)
    {
        return;
    }
    m_variant = variant;
    update();
    emit variantChanged(m_variant);
}

Ant::Trigger AntCascader::expandTrigger() const
{
    return m_expandTrigger;
}

void AntCascader::setExpandTrigger(Ant::Trigger trigger)
{
    if (m_expandTrigger == trigger)
    {
        return;
    }
    m_expandTrigger = trigger;
    emit expandTriggerChanged(m_expandTrigger);
}

bool AntCascader::isOpen() const
{
    return m_open;
}

void AntCascader::setOpen(bool open)
{
    if (m_open == open || (open && !isEnabled()))
    {
        return;
    }

    m_open = open;
    animateArrow(m_open);

    if (m_open)
    {
        if (qApp)
        {
            qApp->installEventFilter(this);
        }
        auto* popup = static_cast<CascaderPopup*>(m_popup);
        popup->rebuildColumns();
        popup->updateSizeAndPosition();
        AntPopupMotion::show(m_popup, AntPickerStyle::popupPlacement(this, m_popup));
    }
    else
    {
        if (qApp)
        {
            qApp->removeEventFilter(this);
        }
        if (m_popup->isVisible())
        {
            AntPopupMotion::hide(m_popup, AntPickerStyle::popupPlacement(this, m_popup));
        }
    }

    update();
    emit openChanged(m_open);
}

qreal AntCascader::arrowRotation() const
{
    return m_arrowRotation;
}

void AntCascader::setArrowRotation(qreal rotation)
{
    if (qFuzzyCompare(m_arrowRotation, rotation))
    {
        return;
    }
    m_arrowRotation = rotation;
    update();
}

QString AntCascader::displayText() const
{
    if (m_value.isEmpty())
    {
        return QString();
    }

    QStringList labels;
    if (buildLabelPath(m_options, m_value, labels, 0))
    {
        return labels.join(QStringLiteral(" / "));
    }

    return m_value.join(QStringLiteral(" / "));
}

bool AntCascader::isHoveredState() const
{
    return m_hovered;
}

bool AntCascader::isPressedState() const
{
    return m_pressed;
}

QSize AntCascader::sizeHint() const
{
    const Metrics m = metrics();
    return QSize(220, m.height);
}

QSize AntCascader::minimumSizeHint() const
{
    const Metrics m = metrics();
    return QSize(120, m.height);
}

bool AntCascader::eventFilter(QObject* watched, QEvent* event)
{
    Q_UNUSED(watched)

    if (m_open && event->type() == QEvent::MouseButtonPress)
    {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        const QPoint globalPos = mouseEvent->globalPos();
        const bool insideControl = rect().contains(mapFromGlobal(globalPos));
        const bool insidePopup = m_popup && m_popup->rect().contains(m_popup->mapFromGlobal(globalPos));
        if (!insideControl && !insidePopup)
        {
            setOpen(false);
        }
    }
    else if (m_open && event->type() == QEvent::KeyPress)
    {
        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Escape)
        {
            setOpen(false);
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

void AntCascader::enterEvent(AntEnterEvent* event)
{
    m_hovered = true;
    updateFrame();
    QWidget::enterEvent(event);
}

void AntCascader::leaveEvent(QEvent* event)
{
    m_hovered = false;
    m_pressed = false;
    updateFrame();
    QWidget::leaveEvent(event);
}

void AntCascader::keyPressEvent(QKeyEvent* event)
{
    const int key = event->key();
    if (m_open && static_cast<CascaderPopup*>(m_popup)->navigate(key))
    {
        event->accept();
        return;
    }
    if (!m_open && isEnabled() && (key == Qt::Key_Down || key == Qt::Key_Up || key == Qt::Key_Space
        || key == Qt::Key_Enter || key == Qt::Key_Return))
    {
        setOpen(true);
        if (key == Qt::Key_Down || key == Qt::Key_Up)
            static_cast<CascaderPopup*>(m_popup)->navigate(key);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntCascader::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && isEnabled())
    {
        const Metrics m = metrics();
        if (canClear() && clearButtonRect(m).contains(antEventPosition(event)))
        {
            setValue(QStringList());
            event->accept();
            return;
        }

        m_pressed = true;
        setFocus(Qt::MouseFocusReason);
        setOpen(!m_open);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntCascader::focusInEvent(QFocusEvent* event)
{
    updateFrame();
    QWidget::focusInEvent(event);
}

void AntCascader::focusOutEvent(QFocusEvent* event)
{
    if (!m_popup->isVisible())
    {
        setOpen(false);
    }
    updateFrame();
    QWidget::focusOutEvent(event);
}

void AntCascader::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        updateCursor();
        if (!isEnabled())
        {
            setOpen(false);
        }
        updateFrame();
    }
    QWidget::changeEvent(event);
}

AntCascader::Metrics AntCascader::metrics() const
{
    const auto& token = antTheme->tokens();
    Metrics m;
    m.height = token.controlHeight;
    m.fontSize = token.fontSize;
    m.radius = token.borderRadius;
    m.paddingX = token.paddingSM;
    m.arrowWidth = token.fontSize + token.paddingXS * 2;

    if (m_size == Ant::Size::Large)
    {
        m.height = token.controlHeightLG;
        m.fontSize = token.fontSizeLG;
        m.radius = token.borderRadiusLG;
    }
    else if (m_size == Ant::Size::Small)
    {
        m.height = token.controlHeightSM;
        m.fontSize = token.fontSize;
        m.radius = token.borderRadiusSM;
        m.paddingX = token.paddingXS;
    }
    return m;
}

QRectF AntCascader::controlRect() const
{
    const Metrics m = metrics();
    return QRectF(0, (height() - m.height) / 2.0, width(), m.height);
}

QRectF AntCascader::clearButtonRect(const Metrics& m) const
{
    const QRectF control = controlRect();
    const qreal size = std::min<qreal>(antTheme->tokens().fontSizeSM, control.height() - 2);
    return QRectF(control.right() - m.paddingX - size,
                  control.center().y() - size / 2.0,
                  size,
                  size);
}

bool AntCascader::canClear() const
{
    return isEnabled() && m_allowClear && (m_hovered || hasFocus() || m_open) && !m_value.isEmpty();
}

void AntCascader::updateCursor()
{
    setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void AntCascader::animateArrow(bool open)
{
    m_arrowAnimation->stop();
    m_arrowAnimation->setStartValue(m_arrowRotation);
    m_arrowAnimation->setEndValue(open ? 180.0 : 0.0);
    m_arrowAnimation->start();
}

void AntCascader::updatePopupPosition()
{
    if (m_popup && m_popup->isVisible())
    {
        auto* popup = static_cast<CascaderPopup*>(m_popup);
        popup->rebuildColumns();
        popup->updateSizeAndPosition();
    }
}

void AntCascader::syncCascaderPerfCounters() const
{
    auto* self = const_cast<AntCascader*>(this);
    self->setProperty("antCascaderPopupColumnBuildCount", m_popupColumnBuildCount);
    self->setProperty("antCascaderPopupColumnCacheHitCount", m_popupColumnCacheHitCount);
    self->setProperty("antCascaderPopupMetricsBuildCount", m_popupMetricsBuildCount);
    self->setProperty("antCascaderPopupMetricsCacheHitCount", m_popupMetricsCacheHitCount);
    self->setProperty("antCascaderPopupGeometryApplyCount", m_popupGeometryApplyCount);
    self->setProperty("antCascaderPopupGeometrySkipCount", m_popupGeometrySkipCount);
    self->setProperty("antCascaderPopupScopedRowUpdateCount", m_popupScopedRowUpdateCount);
    self->setProperty("antCascaderPopupScopedColumnUpdateCount", m_popupScopedColumnUpdateCount);
}

void AntCascader::resolveLeafFlags(QVector<AntCascaderOption>& options)
{
    for (auto& opt : options)
    {
        if (opt.children.isEmpty())
        {
            opt.isLeaf = true;
        }
        else
        {
            opt.isLeaf = false;
            resolveLeafFlags(opt.children);
        }
    }
}

const AntCascaderOption* AntCascader::findOptionByValue(const QVector<AntCascaderOption>& options, const QVariant& value)
{
    for (const auto& opt : options)
    {
        if (opt.value == value)
        {
            return &opt;
        }
    }
    return nullptr;
}

bool AntCascader::buildLabelPath(const QVector<AntCascaderOption>& options, const QStringList& valuePath, QStringList& labelPath, int depth)
{
    if (depth >= valuePath.size())
    {
        return true;
    }

    const QString& val = valuePath.at(depth);
    for (const auto& opt : options)
    {
        if (opt.value.toString() == val)
        {
            labelPath.push_back(opt.label);
            if (depth + 1 == valuePath.size())
            {
                return true;
            }
            return buildLabelPath(opt.children, valuePath, labelPath, depth + 1);
        }
    }
    return false;
}

bool AntCascader::buildValuePathFromLabels(const QVector<AntCascaderOption>& options, const QStringList& labelPath, QStringList& valuePath, int depth)
{
    if (depth >= labelPath.size())
    {
        return true;
    }

    const QString& lbl = labelPath.at(depth);
    for (const auto& opt : options)
    {
        if (opt.label == lbl)
        {
            valuePath.push_back(opt.value.toString());
            if (depth + 1 == labelPath.size())
            {
                return true;
            }
            return buildValuePathFromLabels(opt.children, labelPath, valuePath, depth + 1);
        }
    }
    return false;
}

void AntCascader::updateFrame()
{
    AntPickerStyle::sync(this, m_frameTransition, m_focusRing, m_size, m_status, m_variant,
                         m_hovered, hasFocus() || m_open);
    update();
}
