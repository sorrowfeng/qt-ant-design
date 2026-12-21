#include "AntInput.h"
#include "AntIcon.h"
#include "core/AntFocusRing_p.h"
#include "styles/AntFieldStyle_p.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QRegion>
#include <QSizePolicy>

#include "../styles/AntInputStyle.h"
#include "core/AntTheme.h"

namespace
{
class AntInputIconButton : public QToolButton
{
public:
    enum class Kind
    {
        Clear,
        Password,
        Search
    };

    explicit AntInputIconButton(Kind kind, QWidget* parent = nullptr)
        : QToolButton(parent),
          m_kind(kind)
    {
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
    }

    void setActive(bool active)
    {
        if (m_active == active)
        {
            return;
        }
        m_active = active;
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event);

        const auto& token = antTheme->tokens();
        const auto* input = qobject_cast<const AntInput*>(parentWidget());
        const int fontSize = input && input->inputSize() == Ant::Size::Large ? token.fontSizeLG : token.fontSize;
        const int extent = m_kind == Kind::Clear ? token.fontSizeSM : fontSize;
        QString name;
        QColor iconColor;
        switch (m_kind)
        {
        case Kind::Clear:
            name = QStringLiteral("CloseCircleFilled");
            iconColor = isDown() ? token.colorText : underMouse() ? token.colorTextTertiary : token.colorTextPlaceholder;
            break;
        case Kind::Password:
            name = m_active ? QStringLiteral("EyeOutlined") : QStringLiteral("EyeInvisibleOutlined");
            iconColor = underMouse() ? token.colorText : token.colorTextTertiary;
            break;
        case Kind::Search:
            name = QStringLiteral("SearchOutlined");
            iconColor = isDown() ? token.colorPrimaryActive : underMouse() ? token.colorPrimaryHover : token.colorText;
            break;
        }
        if (!isEnabled())
            iconColor = token.colorTextDisabled;

        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        const auto pixmap = AntIcon::renderPixmap(name, qRound(extent * devicePixelRatioF()), iconColor);
        if (!pixmap.isNull())
        {
            QRectF target(0, 0, extent, extent);
            target.moveCenter(QRectF(rect()).center());
            painter.drawPixmap(target, pixmap, QRectF(pixmap.rect()));
            return;
        }
        // A standalone static-library consumer may not have registered the SVG resources.
        painter.setPen(QPen(iconColor, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);

        QRectF iconRect(0, 0, extent, extent);
        iconRect.moveCenter(QRectF(rect()).center());

        if (m_kind == Kind::Clear)
        {
            const QPointF center = iconRect.center();
            painter.setPen(Qt::NoPen);
            painter.setBrush(iconColor);
            painter.drawEllipse(center, 5.0, 5.0);

            painter.setPen(QPen(antTheme->tokens().colorBgContainer, 1.3, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(center + QPointF(-2.2, -2.2), center + QPointF(2.2, 2.2));
            painter.drawLine(center + QPointF(2.2, -2.2), center + QPointF(-2.2, 2.2));
            return;
        }

        if (m_kind == Kind::Search)
        {
            const QPointF center = iconRect.center() - QPointF(1.2, 1.2);
            painter.setPen(QPen(iconColor, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.drawEllipse(center, 4.8, 4.8);
            painter.drawLine(center + QPointF(3.6, 3.6), center + QPointF(7.0, 7.0));
            return;
        }

        QPainterPath eye;
        const QPointF center = iconRect.center();
        eye.moveTo(iconRect.left() + 1.2, center.y());
        eye.cubicTo(iconRect.left() + 4.0, iconRect.top() + 3.6,
                    iconRect.right() - 4.0, iconRect.top() + 3.6,
                    iconRect.right() - 1.2, center.y());
        eye.cubicTo(iconRect.right() - 4.0, iconRect.bottom() - 3.6,
                    iconRect.left() + 4.0, iconRect.bottom() - 3.6,
                    iconRect.left() + 1.2, center.y());
        painter.drawPath(eye);
        painter.drawEllipse(center, 2.0, 2.0);

        if (!m_active)
        {
            painter.drawLine(iconRect.topRight() + QPointF(-1.5, 1.5),
                             iconRect.bottomLeft() + QPointF(1.5, -1.5));
        }
    }

private:
    Kind m_kind;
    bool m_active = false;
};
}

AntInput::AntInput(QWidget* parent)
    : QWidget(parent)
{
    AntFieldStyle::initialize(m_frameTransition, this, 200);
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* inputStyle = new AntInputStyle(style());
    inputStyle->setParent(this);
    setStyle(inputStyle);

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_lineEdit = new QLineEdit(this);
    m_lineEdit->setFrame(false);
    m_lineEdit->setAttribute(Qt::WA_MacShowFocusRect, false);
    setFocusProxy(m_lineEdit);
    setCursor(Qt::IBeamCursor);
    m_lineEdit->setClearButtonEnabled(false);
    m_lineEdit->setAttribute(Qt::WA_TranslucentBackground, true);
    m_lineEdit->setAttribute(Qt::WA_NoSystemBackground, true);
    m_lineEdit->setAutoFillBackground(false);
    m_lineEdit->installEventFilter(this);

    m_clearButton = new AntInputIconButton(AntInputIconButton::Kind::Clear, this);
    m_clearButton->setAccessibleName(tr("Clear"));
    connect(m_clearButton, &QToolButton::clicked, this, [this]() {
        if (!m_allowClear || !isEnabled() || isReadOnly() || text().isEmpty())
            return;
        QPointer<AntInput> guard(this);
        const bool search = m_searchMode;
        m_lineEdit->clear();
        if (!guard)
            return;
        m_lineEdit->setFocus(Qt::MouseFocusReason);
        if (guard)
            Q_EMIT cleared();
        if (guard && search)
            Q_EMIT searchTriggered(QString());
    });

    m_passwordButton = new AntInputIconButton(AntInputIconButton::Kind::Password, this);
    m_passwordButton->setAccessibleName(tr("Toggle password visibility"));
    m_passwordButton->hide();
    connect(m_passwordButton, &QToolButton::clicked, this, [this]() {
        m_passwordVisible = !m_passwordVisible;
        m_lineEdit->setEchoMode(m_passwordVisible ? QLineEdit::Normal : QLineEdit::Password);
        static_cast<AntInputIconButton*>(m_passwordButton)->setActive(m_passwordVisible);
    });

    m_searchButton = new AntInputIconButton(AntInputIconButton::Kind::Search, this);
    m_searchButton->setAccessibleName(tr("Search"));
    m_searchButton->hide();
    connect(m_searchButton, &QToolButton::clicked, this, [this]() {
        Q_EMIT searchTriggered(m_lineEdit->text());
    });
    connect(m_lineEdit, &QLineEdit::returnPressed, this, [this]() {
        if (m_searchMode) Q_EMIT searchTriggered(m_lineEdit->text());
    });
    connect(m_lineEdit, &QLineEdit::textEdited, this, &AntInput::textEdited);
    connect(m_lineEdit, &QLineEdit::returnPressed, this, &AntInput::returnPressed);
    connect(m_lineEdit, &QLineEdit::editingFinished, this, &AntInput::editingFinished);
    connect(m_lineEdit, &QLineEdit::selectionChanged, this, &AntInput::selectionChanged);
    connect(m_lineEdit, &QLineEdit::inputRejected, this, &AntInput::inputRejected);

    connect(m_lineEdit, &QLineEdit::textChanged, this, [this](const QString& value) {
        updateButtonVisibility();
        Q_EMIT textChanged(value);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        const Metrics oldMetrics = metrics();
        invalidateMetricsCache();
        const Metrics newMetrics = metrics();
        if (oldMetrics.height != newMetrics.height || oldMetrics.fontSize != newMetrics.fontSize ||
            oldMetrics.paddingX != newMetrics.paddingX || oldMetrics.radius != newMetrics.radius ||
            oldMetrics.iconSize != newMetrics.iconSize)
        {
            rebuildLayout();
            updateGeometry();
        }
        updateVisualState();
        updateFocusFrame();
        update();
    });

    rebuildLayout();
    updateVisualState();
    syncInputPerfCounters();
}

AntInput::~AntInput()
{
    // QWidget clears the focus proxy during base destruction. A focused editor
    // can still emit editingFinished at that point, after AntInput is gone.
    m_lineEdit->removeEventFilter(this);
    disconnect(m_lineEdit, nullptr, this, nullptr);
}

QLineEdit* AntInput::lineEdit() const { return m_lineEdit; }
QString AntInput::text() const { return m_lineEdit->text(); }
void AntInput::setText(const QString& text) { m_lineEdit->setText(text); }
void AntInput::clear() { m_lineEdit->clear(); }
QString AntInput::placeholderText() const { return m_lineEdit->placeholderText(); }
void AntInput::setPlaceholderText(const QString& text) { m_lineEdit->setPlaceholderText(text); }
bool AntInput::isReadOnly() const { return m_lineEdit->isReadOnly(); }
void AntInput::setReadOnly(bool readOnly) { m_lineEdit->setReadOnly(readOnly); }
int AntInput::maxLength() const { return m_lineEdit->maxLength(); }
void AntInput::setMaxLength(int length) { m_lineEdit->setMaxLength(length); }
QLineEdit::EchoMode AntInput::echoMode() const { return m_lineEdit->echoMode(); }
void AntInput::setEchoMode(QLineEdit::EchoMode mode) { m_lineEdit->setEchoMode(mode); }
Qt::Alignment AntInput::alignment() const { return m_lineEdit->alignment(); }
void AntInput::setAlignment(Qt::Alignment alignment) { m_lineEdit->setAlignment(alignment); }
int AntInput::cursorPosition() const { return m_lineEdit->cursorPosition(); }
void AntInput::setCursorPosition(int position) { m_lineEdit->setCursorPosition(position); }
void AntInput::setSelection(int start, int length) { m_lineEdit->setSelection(start, length); }
void AntInput::selectAll() { m_lineEdit->selectAll(); }
void AntInput::deselect() { m_lineEdit->deselect(); }
QString AntInput::selectedText() const { return m_lineEdit->selectedText(); }
bool AntInput::hasSelectedText() const { return m_lineEdit->hasSelectedText(); }
void AntInput::copy() const { m_lineEdit->copy(); }
void AntInput::cut() { m_lineEdit->cut(); }
void AntInput::paste() { m_lineEdit->paste(); }
void AntInput::undo() { m_lineEdit->undo(); }
void AntInput::redo() { m_lineEdit->redo(); }
Ant::Size AntInput::size() const { return m_size; }
Ant::Status AntInput::status() const { return m_status; }
Ant::Variant AntInput::variant() const { return m_variant; }
bool AntInput::allowClear() const { return m_allowClear; }
bool AntInput::isPasswordMode() const { return m_passwordMode; }

void AntInput::setSize(Ant::Size size)
{
    if (m_size == size)
        return;
    m_size = size;
    invalidateMetricsCache();
    rebuildLayout();
    updateGeometry();
    update();
    updateFocusFrame();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT inputSizeChanged(m_size);
}

void AntInput::setStatus(Ant::Status status)
{
    if (m_status == status)
        return;
    m_status = status;
    updateVisualState();
    updateFrameChrome();
    Q_EMIT statusChanged(m_status);
}

void AntInput::setError(bool error)
{
    setStatus(error ? Ant::Status::Error : Ant::Status::Normal);
}

void AntInput::setVariant(Ant::Variant variant)
{
    if (m_variant == variant)
        return;
    const bool hadSideBorders = m_variant == Ant::Variant::Outlined || m_variant == Ant::Variant::Filled;
    m_variant = variant;
    const bool hasSideBorders = m_variant == Ant::Variant::Outlined || m_variant == Ant::Variant::Filled;
    if (hadSideBorders != hasSideBorders)
        rebuildLayout();
    else
        updateVisualState();
    updateFocusFrame();
    ++m_scopedUpdateCount;
    syncInputPerfCounters();
    update();
    Q_EMIT variantChanged(m_variant);
}

void AntInput::setAllowClear(bool allowClear)
{
    if (m_allowClear == allowClear)
        return;
    m_allowClear = allowClear;
    updateButtonVisibility();
    Q_EMIT allowClearChanged(m_allowClear);
}

void AntInput::setPasswordMode(bool passwordMode)
{
    if (m_passwordMode == passwordMode)
        return;
    m_passwordMode = passwordMode;
    m_passwordVisible = false;
    m_lineEdit->setEchoMode(passwordMode ? QLineEdit::Password : QLineEdit::Normal);
    static_cast<AntInputIconButton*>(m_passwordButton)->setActive(false);
    updateButtonVisibility();
    Q_EMIT passwordModeChanged(m_passwordMode);
}

bool AntInput::isSearchMode() const { return m_searchMode; }
void AntInput::setSearchMode(bool searchMode)
{
    if (m_searchMode == searchMode) return;
    m_searchMode = searchMode;
    rebuildLayout();
    updateGeometry();
    update();
}

void AntInput::setAddonBefore(const QString& text)
{
    if (!m_addonBefore && text.isEmpty())
    {
        return;
    }
    if (!m_addonBefore)
    {
        m_addonBefore = new QLabel(this);
        m_addonBefore->setAlignment(Qt::AlignCenter);
    }
    const bool visible = !text.isEmpty();
    if (m_addonBefore->text() == text && (!m_addonBefore->isHidden()) == visible)
    {
        return;
    }
    m_addonBefore->setText(text);
    m_addonBefore->setVisible(visible);
    rebuildLayout();
}

void AntInput::setAddonAfter(const QString& text)
{
    if (!m_addonAfter && text.isEmpty())
    {
        return;
    }
    if (!m_addonAfter)
    {
        m_addonAfter = new QLabel(this);
        m_addonAfter->setAlignment(Qt::AlignCenter);
    }
    const bool visible = !text.isEmpty();
    if (m_addonAfter->text() == text && (!m_addonAfter->isHidden()) == visible)
    {
        return;
    }
    m_addonAfter->setText(text);
    m_addonAfter->setVisible(visible);
    rebuildLayout();
}

void AntInput::setPrefixIcon(const QIcon& icon)
{
    if (!m_prefixIconLabel && icon.isNull())
    {
        return;
    }
    const qint64 cacheKey = icon.cacheKey();
    if (m_prefixIconCacheKey == cacheKey && m_prefixIconLabel)
    {
        return;
    }
    const bool wasVisible = m_prefixIconLabel && !m_prefixIconLabel->isHidden();
    m_prefixIcon = icon;
    m_prefixIconCacheKey = cacheKey;
    if (!m_prefixIconLabel)
    {
        m_prefixIconLabel = new QLabel(this);
        m_prefixIconLabel->setAlignment(Qt::AlignCenter);
    }
    updateIconLabel(m_prefixIconLabel, m_prefixIcon);
    m_prefixIconLabel->setVisible(!icon.isNull());
    if (wasVisible != !m_prefixIconLabel->isHidden())
    {
        rebuildLayout();
    }
    else
    {
        updateActionRegion(m_prefixIconLabel->geometry(), m_prefixIconLabel->geometry());
    }
}

void AntInput::setSuffixIcon(const QIcon& icon)
{
    if (!m_suffixIconLabel && icon.isNull())
    {
        return;
    }
    const qint64 cacheKey = icon.cacheKey();
    if (m_suffixIconCacheKey == cacheKey && m_suffixIconLabel)
    {
        return;
    }
    const bool wasVisible = m_suffixIconLabel && !m_suffixIconLabel->isHidden();
    m_suffixIcon = icon;
    m_suffixIconCacheKey = cacheKey;
    if (!m_suffixIconLabel)
    {
        m_suffixIconLabel = new QLabel(this);
        m_suffixIconLabel->setAlignment(Qt::AlignCenter);
    }
    updateIconLabel(m_suffixIconLabel, m_suffixIcon);
    m_suffixIconLabel->setVisible(!icon.isNull());
    if (wasVisible != !m_suffixIconLabel->isHidden())
    {
        rebuildLayout();
    }
    else
    {
        updateActionRegion(m_suffixIconLabel->geometry(), m_suffixIconLabel->geometry());
    }
}

void AntInput::setPrefixWidget(QWidget* widget)
{
    if (m_prefixWidget == widget)
    {
        return;
    }
    if (m_prefixWidget && m_prefixWidget->parent() == this)
        m_prefixWidget->deleteLater();
    m_prefixWidget = widget;
    if (m_prefixWidget)
        m_prefixWidget->setParent(this);
    rebuildLayout();
}

void AntInput::setSuffixWidget(QWidget* widget)
{
    if (m_suffixWidget == widget)
    {
        return;
    }
    if (m_suffixWidget && m_suffixWidget->parent() == this)
        m_suffixWidget->deleteLater();
    m_suffixWidget = widget;
    if (m_suffixWidget)
        m_suffixWidget->setParent(this);
    rebuildLayout();
}

QSize AntInput::sizeHint() const
{
    if (m_sizeHintDirty || !m_cachedSizeHint.isValid())
    {
        const Metrics m = metrics();
        m_cachedSizeHint = QSize(220, m.height);
        m_cachedMinimumSizeHint = QSize(80, m.height);
        m_sizeHintDirty = false;
        ++m_sizeHintResolveCount;
        syncInputPerfCounters();
    }
    return m_cachedSizeHint;
}

QSize AntInput::minimumSizeHint() const
{
    if (m_sizeHintDirty || !m_cachedMinimumSizeHint.isValid())
    {
        const Metrics m = metrics();
        m_cachedSizeHint = QSize(220, m.height);
        m_cachedMinimumSizeHint = QSize(80, m.height);
        m_sizeHintDirty = false;
        ++m_sizeHintResolveCount;
        syncInputPerfCounters();
    }
    return m_cachedMinimumSizeHint;
}

void AntInput::enterEvent(AntEnterEvent* event)
{
    if (m_hovered)
    {
        QWidget::enterEvent(event);
        return;
    }
    m_hovered = true;
    updateFrameChrome();
    QWidget::enterEvent(event);
}

void AntInput::leaveEvent(QEvent* event)
{
    if (!m_hovered)
    {
        QWidget::leaveEvent(event);
        return;
    }
    m_hovered = false;
    updateFrameChrome();
    QWidget::leaveEvent(event);
}

bool AntInput::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_lineEdit)
    {
        if (event->type() == QEvent::ReadOnlyChange)
        {
            updateButtonVisibility();
        }
        else if (event->type() == QEvent::FocusIn)
        {
            if (m_focused)
            {
                return QWidget::eventFilter(watched, event);
            }
            m_focused = true;
            updateFrameChrome();
            Q_EMIT focusIn();
        }
        else if (event->type() == QEvent::FocusOut)
        {
            if (!m_focused)
            {
                return QWidget::eventFilter(watched, event);
            }
            m_focused = false;
            updateFrameChrome();
            Q_EMIT focusOut();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntInput::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        m_lineEdit->setEnabled(isEnabled());
        updateButtonVisibility();
        updateVisualState();
        updateFrameChrome();
    }
    QWidget::changeEvent(event);
}

AntInput::Metrics AntInput::metrics() const
{
    if (!m_metricsDirty)
    {
        return m_cachedMetrics;
    }

    const auto& token = antTheme->tokens();
    Metrics m;
    switch (m_size)
    {
    case Ant::Size::Large:
        m.height = token.controlHeightLG;
        m.fontSize = token.fontSizeLG;
        m.paddingX = token.paddingSM - token.lineWidth;
        m.radius = token.borderRadiusLG;
        m.iconSize = m.fontSize;
        break;
    case Ant::Size::Small:
        m.height = token.controlHeightSM;
        m.fontSize = token.fontSize;
        m.paddingX = token.paddingXS - token.lineWidth;
        m.radius = token.borderRadiusSM;
        m.iconSize = m.fontSize;
        break;
    case Ant::Size::Middle:
        m.height = token.controlHeight;
        m.fontSize = token.fontSize;
        m.paddingX = token.paddingSM - token.lineWidth;
        m.radius = token.borderRadius;
        m.iconSize = m.fontSize;
        break;
    }
    if (m_otpCell)
    {
        m.paddingX = m_size == Ant::Size::Large ? token.paddingXS :
                     m_size == Ant::Size::Small ? token.paddingXXS / 2 : token.paddingXXS;
    }
    m_cachedMetrics = m;
    m_metricsDirty = false;
    ++m_metricsResolveCount;
    syncInputPerfCounters();
    return m_cachedMetrics;
}

void AntInput::invalidateMetricsCache() const
{
    m_metricsDirty = true;
    invalidateSizeHintCache();
    syncInputPerfCounters();
}

void AntInput::invalidateSizeHintCache() const
{
    m_sizeHintDirty = true;
    syncInputPerfCounters();
}

void AntInput::rebuildLayout()
{
    ++m_layoutRebuildCount;
    while (QLayoutItem* item = m_layout->takeAt(0))
        delete item;

    const Metrics m = metrics();
    const int contentHeight = qMax(1, m.height - 2 * antTheme->tokens().lineWidth);
    auto setupLabel = [&](QLabel* label) {
        if (!label)
            return;
        label->setMinimumHeight(contentHeight);
        label->setMaximumHeight(contentHeight);
        label->setContentsMargins(m.paddingX, 0, m.paddingX, 0);
    };
    setupLabel(m_addonBefore);
    setupLabel(m_addonAfter);
    const auto& token = antTheme->tokens();
    const bool hasSideBorders = m_variant == Ant::Variant::Outlined || m_variant == Ant::Variant::Filled;
    const int inset = m.paddingX + (hasSideBorders ? token.lineWidth : 0);
    // A frameless QLineEdit still reserves two pixels on each side of its text.
    constexpr int editMargin = 2;
    const bool prefix = (m_prefixIconLabel && !m_prefixIconLabel->isHidden()) || m_prefixWidget;
    const bool suffix = (m_suffixIconLabel && !m_suffixIconLabel->isHidden()) || m_suffixWidget;
    m_searchButton->setFixedSize(m.height, contentHeight);
    m_clearButton->setFixedSize(token.fontSizeSM + token.paddingXXS, contentHeight);
    m_passwordButton->setFixedSize(m.fontSize + token.paddingXXS, contentHeight);
    updateIconLabel(m_prefixIconLabel, m_prefixIcon);
    updateIconLabel(m_suffixIconLabel, m_suffixIcon);

    if (m_addonBefore && !m_addonBefore->isHidden())
        m_layout->addWidget(m_addonBefore);
    m_layout->addSpacing(inset - (prefix ? 0 : editMargin));
    if (m_prefixIconLabel && !m_prefixIconLabel->isHidden())
    {
        m_layout->addWidget(m_prefixIconLabel);
        m_layout->addSpacing(token.paddingXXS - editMargin);
    }
    if (m_prefixWidget)
    {
        m_layout->addWidget(m_prefixWidget);
        m_layout->addSpacing(token.paddingXXS - editMargin);
    }
    m_layout->addWidget(m_lineEdit, 1);
    if (m_suffixWidget)
    {
        m_layout->addSpacing(token.paddingXXS - editMargin);
        m_layout->addWidget(m_suffixWidget);
    }
    if (m_suffixIconLabel && !m_suffixIconLabel->isHidden())
    {
        m_layout->addSpacing(token.paddingXXS - editMargin);
        m_layout->addWidget(m_suffixIconLabel);
    }
    m_layout->addWidget(m_clearButton);
    m_layout->addWidget(m_passwordButton);
    m_layout->addSpacing(inset - (suffix ? 0 : editMargin));
    m_layout->addWidget(m_searchButton);
    if (m_addonAfter && !m_addonAfter->isHidden())
        m_layout->addWidget(m_addonAfter);

    updateButtonVisibility();
    updateVisualState();
    invalidateSizeHintCache();
    syncInputPerfCounters();
}

void AntInput::updateButtonVisibility()
{
    const QRect oldRegion = clearButtonRect().united(passwordButtonRect()).united(searchButtonRect());
    const bool clearVisible = m_allowClear && !isReadOnly() && !m_lineEdit->text().isEmpty() && isEnabled();
    const bool passwordVisible = m_passwordMode;
    const bool searchVisible = m_searchMode;
    const bool changed = (!m_clearButton->isHidden()) != clearVisible ||
                         (!m_passwordButton->isHidden()) != passwordVisible ||
                         (!m_searchButton->isHidden()) != searchVisible;
    if (!changed)
    {
        return;
    }

    m_clearButton->setVisible(clearVisible);
    m_passwordButton->setVisible(passwordVisible);
    m_searchButton->setVisible(searchVisible);
    ++m_buttonVisibilityChangeCount;
    syncInputPerfCounters();
    updateActionRegion(oldRegion, clearButtonRect().united(passwordButtonRect()).united(searchButtonRect()));
}

void AntInput::updateVisualState()
{
    const auto& token = antTheme->tokens();
    const Metrics m = metrics();
    const int contentHeight = qMax(1, m.height - 2 * token.lineWidth);
    QFont f = m_lineEdit->font();
    bool changed = false;
    if (f.pixelSize() != m.fontSize)
    {
        f.setPixelSize(m.fontSize);
        m_lineEdit->setFont(f);
        changed = true;
    }
    if (m_lineEdit->minimumHeight() != contentHeight)
    {
        m_lineEdit->setMinimumHeight(contentHeight);
        changed = true;
    }
    if (m_lineEdit->maximumHeight() != contentHeight)
    {
        m_lineEdit->setMaximumHeight(contentHeight);
        changed = true;
    }
    if (minimumHeight() != m.height)
    {
        setMinimumHeight(m.height);
        changed = true;
    }
    if (maximumHeight() != m.height)
    {
        setMaximumHeight(m.height);
        changed = true;
    }

    // LineEdit colors via QPalette
    QPalette lePalette = m_lineEdit->palette();
    lePalette.setColor(QPalette::Base, Qt::transparent);
    QColor textColor = token.colorText;
    if (m_variant == Ant::Variant::Borderless || m_variant == Ant::Variant::Filled)
    {
        if (m_status == Ant::Status::Error)
            textColor = token.colorError;
        else if (m_status == Ant::Status::Warning)
            textColor = token.colorWarning;
    }
    lePalette.setColor(QPalette::Text, textColor);
    const bool retainStatus = m_variant == Ant::Variant::Borderless && m_status != Ant::Status::Normal;
    lePalette.setColor(QPalette::Disabled, QPalette::Text, retainStatus ? textColor : AntFieldStyle::mutedText());
    lePalette.setColor(QPalette::PlaceholderText, AntFieldStyle::mutedText());
    lePalette.setColor(QPalette::Highlight, AntFieldStyle::selectionBackground());
    lePalette.setColor(QPalette::HighlightedText, token.colorText);
    if (m_lineEdit->palette() != lePalette)
    {
        m_lineEdit->setPalette(lePalette);
        changed = true;
    }
    if (!m_lineEdit->testAttribute(Qt::WA_TranslucentBackground))
    {
        m_lineEdit->setAttribute(Qt::WA_TranslucentBackground, true);
        changed = true;
    }
    if (!m_lineEdit->testAttribute(Qt::WA_NoSystemBackground))
    {
        m_lineEdit->setAttribute(Qt::WA_NoSystemBackground, true);
        changed = true;
    }
    if (m_lineEdit->autoFillBackground())
    {
        m_lineEdit->setAutoFillBackground(false);
        changed = true;
    }

    // Icons are rendered directly from current theme tokens.
    for (auto* btn : {m_clearButton, m_passwordButton, m_searchButton})
    {
        btn->update();
    }

    // Addon label colors via QPalette
    if (m_addonBefore)
    {
        QPalette abPalette = m_addonBefore->palette();
        abPalette.setColor(QPalette::WindowText, token.colorText);
        if (m_addonBefore->palette() != abPalette)
        {
            m_addonBefore->setPalette(abPalette);
            changed = true;
        }
    }
    if (m_addonAfter)
    {
        QPalette aaPalette = m_addonAfter->palette();
        aaPalette.setColor(QPalette::WindowText, token.colorText);
        if (m_addonAfter->palette() != aaPalette)
        {
            m_addonAfter->setPalette(aaPalette);
            changed = true;
        }
    }

    if (changed)
    {
        ++m_visualStateApplyCount;
        syncInputPerfCounters();
    }
}

void AntInput::updateFocusFrame()
{
    AntFieldStyle::transition(m_frameTransition, this, m_hovered, m_focused);
    const auto& token = antTheme->tokens();
    const QColor fill = m_status == Ant::Status::Error ? token.colorErrorBg
        : m_status == Ant::Status::Warning ? token.colorWarningBg : token.colorPrimaryBg;
    AntFocusRing::sync(m_focusRing, this, m_focused && m_variant == Ant::Variant::Outlined,
                       metrics().radius, fill);
}

void AntInput::updateFrameChrome()
{
    updateFocusFrame();
    if (m_variant == Ant::Variant::Filled || m_variant == Ant::Variant::Borderless)
    {
        ++m_scopedUpdateCount;
        syncInputPerfCounters();
        update();
        return;
    }

    const int inset = antTheme->tokens().controlOutlineWidth + antTheme->tokens().lineWidth + 2;
    const QRect r = rect();
    if (r.isEmpty())
    {
        update();
        return;
    }

    QRegion region;
    if (m_variant == Ant::Variant::Underlined)
    {
        region += QRect(r.left(), qMax(r.top(), r.bottom() - inset), r.width(), inset + 1);
    }
    else
    {
        region += QRect(r.left(), r.top(), r.width(), inset);
        region += QRect(r.left(), qMax(r.top(), r.bottom() - inset + 1), r.width(), inset);
        region += QRect(r.left(), r.top(), inset, r.height());
        region += QRect(qMax(r.left(), r.right() - inset + 1), r.top(), inset, r.height());
    }
    ++m_scopedUpdateCount;
    syncInputPerfCounters();
    update(region);
}

void AntInput::updateActionRegion(const QRect& oldRect, const QRect& newRect)
{
    QRect dirty = oldRect.united(newRect);
    if (!dirty.isValid() || dirty.isEmpty())
    {
        dirty = rect();
    }
    dirty = dirty.adjusted(-2, -2, 2, 2).intersected(rect());
    ++m_scopedUpdateCount;
    syncInputPerfCounters();
    update(dirty);
}

void AntInput::updateIconLabel(QLabel* label, const QIcon& icon)
{
    if (!label)
    {
        return;
    }
    const Metrics m = metrics();
    if (icon.isNull())
    {
        label->clear();
        return;
    }
    label->setPixmap(icon.pixmap(m.iconSize, m.iconSize));
}

void AntInput::syncInputPerfCounters() const
{
    auto* self = const_cast<AntInput*>(this);
    self->setProperty("antInputMetricsResolveCount", m_metricsResolveCount);
    self->setProperty("antInputSizeHintResolveCount", m_sizeHintResolveCount);
    self->setProperty("antInputLayoutRebuildCount", m_layoutRebuildCount);
    self->setProperty("antInputButtonVisibilityChangeCount", m_buttonVisibilityChangeCount);
    self->setProperty("antInputScopedUpdateCount", m_scopedUpdateCount);
    self->setProperty("antInputVisualStateApplyCount", m_visualStateApplyCount);
}

QColor AntInput::borderColor() const
{
    // Disabled outlined and underlined inputs retain their validation border.
    if (!isEnabled() && m_status != Ant::Status::Normal &&
        (m_variant == Ant::Variant::Outlined || m_variant == Ant::Variant::Underlined))
        return AntFieldStyle::borderColor(m_status, true, false, false);
    return AntFieldStyle::borderColor(m_status, isEnabled(), m_hovered, m_focused);
}

bool AntInput::isInputFocused() const
{
    return m_focused;
}

bool AntInput::isInputHovered() const
{
    return m_hovered;
}

QRect AntInput::addonBeforeRect() const
{
    return m_addonBefore && !m_addonBefore->isHidden() ? m_addonBefore->geometry() : QRect();
}

QRect AntInput::addonAfterRect() const
{
    return m_addonAfter && !m_addonAfter->isHidden() ? m_addonAfter->geometry() : QRect();
}

QRect AntInput::searchButtonRect() const
{
    return m_searchMode && m_searchButton && !m_searchButton->isHidden() ? m_searchButton->geometry() : QRect();
}

QRect AntInput::clearButtonRect() const
{
    return m_clearButton && !m_clearButton->isHidden() ? m_clearButton->geometry() : QRect();
}

QRect AntInput::passwordButtonRect() const
{
    return m_passwordButton && !m_passwordButton->isHidden() ? m_passwordButton->geometry() : QRect();
}

AntInputOTP::AntInputOTP(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    setLength(6);
    connect(antTheme, &AntTheme::themeChanged, this, &AntInputOTP::configureCells);
}

AntInputOTP::~AntInputOTP()
{
    for (auto* cell : m_cells)
        cell->lineEdit()->removeEventFilter(this);
}

int AntInputOTP::length() const { return m_cells.size(); }

void AntInputOTP::setLength(int length)
{
    // Bound widget allocation for values coming from a dynamic Qt property.
    length = qBound(1, length, 64);
    if (this->length() == length)
        return;
    while (this->length() > length)
    {
        auto* cell = m_cells.takeLast();
        cell->lineEdit()->removeEventFilter(this);
        disconnect(cell, nullptr, this, nullptr);
        layout()->removeWidget(cell);
        cell->hide();
        cell->deleteLater();
    }
    while (this->length() < length)
    {
        const int index = this->length();
        auto* cell = new AntInput(this);
        cell->m_otpCell = true;
        cell->invalidateMetricsCache();
        cell->rebuildLayout();
        cell->setAlignment(Qt::AlignCenter);
        auto* editor = cell->lineEdit();
        editor->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        editor->installEventFilter(this);
        // The whole OTP is one tab stop. Arrow keys navigate individual cells.
        if (index > 0)
            cell->setFocusPolicy(Qt::ClickFocus);
        connect(cell, &AntInput::textEdited, this, [this, index](const QString& value) {
            editCell(index, value);
        });
        m_cells.append(cell);
        layout()->addWidget(cell);
    }
    setFocusProxy(m_cells.first());
    configureCells();
    const QString old = m_text;
    m_text.clear();
    for (auto* cell : m_cells)
        m_text += cell->text();
    QPointer<AntInputOTP> guard(this);
    Q_EMIT lengthChanged(length);
    if (guard && old != m_text)
        Q_EMIT textChanged(m_text);
}

QString AntInputOTP::text() const { return m_text; }

void AntInputOTP::setText(const QString& text)
{
    const QString value = text.left(length());
    for (int i = 0; i < length(); ++i)
        m_cells[i]->setText(value.mid(i, 1));
    if (m_text == value)
        return;
    m_text = value;
    Q_EMIT textChanged(value);
}

void AntInputOTP::clear() { setText(QString()); }

Ant::Size AntInputOTP::size() const { return m_size; }

void AntInputOTP::setSize(Ant::Size size)
{
    if (size == m_size)
        return;
    m_size = size;
    configureCells();
    Q_EMIT sizeChanged(size);
}

Ant::Variant AntInputOTP::variant() const { return m_variant; }

void AntInputOTP::setVariant(Ant::Variant variant)
{
    if (variant == m_variant)
        return;
    m_variant = variant;
    configureCells();
    Q_EMIT variantChanged(variant);
}

Ant::Status AntInputOTP::status() const { return m_status; }

void AntInputOTP::setStatus(Ant::Status status)
{
    if (status == m_status)
        return;
    m_status = status;
    configureCells();
    Q_EMIT statusChanged(status);
}

bool AntInputOTP::isMasked() const { return m_masked; }

void AntInputOTP::setMasked(bool masked)
{
    if (masked == m_masked)
        return;
    m_masked = masked;
    configureCells();
    Q_EMIT maskedChanged(masked);
}

void AntInputOTP::configureCells()
{
    const auto& token = antTheme->tokens();
    layout()->setSpacing(token.paddingXS);
    for (int i = 0; i < length(); ++i)
    {
        auto* cell = m_cells[i];
        cell->setSize(m_size);
        cell->setStatus(m_status);
        cell->setVariant(m_variant);
        cell->setEchoMode(m_masked ? QLineEdit::Password : QLineEdit::Normal);
        // Native paste and IME commits can contain the entire remaining code.
        cell->setMaxLength(length() - i);
        cell->lineEdit()->setAccessibleName(tr("Character %1 of %2").arg(i + 1).arg(length()));
        const auto metrics = cell->metrics();
        const int width = qRound(metrics.fontSize * 0.75) + 2 * (metrics.paddingX + token.lineWidth);
        cell->setFixedSize(width, metrics.height);
    }
    updateGeometry();
}

void AntInputOTP::focusCell(int index)
{
    index = qBound(0, index, length() - 1);
    for (int i = 0; i < index; ++i)
        if (m_cells[i]->text().isEmpty())
        {
            index = i;
            break;
        }
    m_cells[index]->setFocus(Qt::OtherFocusReason);
    m_cells[index]->selectAll();
}

void AntInputOTP::editCell(int index, const QString& value)
{
    // A multi-character edit replaces the tail, a single keystroke edits one cell.
    const QString inserted = value.left(length() - index);
    if (inserted.size() > 1)
        for (int i = index; i < length(); ++i)
            m_cells[i]->setText(inserted.mid(i - index, 1));

    QString next;
    for (auto* cell : m_cells)
        next += cell->text();
    const bool changed = m_text != next;
    m_text = next;
    QPointer<AntInputOTP> guard(this);
    if (!inserted.isEmpty())
        focusCell(index + inserted.size());
    if (guard && changed)
        Q_EMIT textChanged(next);
    if (guard)
        Q_EMIT textEdited(next);
    if (guard && changed && next == m_text && next.size() == length())
        Q_EMIT completed(next);
}

bool AntInputOTP::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::FocusIn &&
        event->type() != QEvent::MouseButtonRelease)
        return QWidget::eventFilter(watched, event);
    for (int i = 0; i < length(); ++i)
    {
        auto* cell = m_cells[i];
        if (watched != cell->lineEdit())
            continue;
        if (event->type() != QEvent::KeyPress)
        {
            focusCell(i);
            return event->type() == QEvent::FocusIn && !cell->lineEdit()->hasFocus();
        }
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Left || key->key() == Qt::Key_Right ||
            (key->key() == Qt::Key_Backspace && cell->text().isEmpty()))
        {
            focusCell(i + (key->key() == Qt::Key_Right ? 1 : -1));
            return true;
        }
        if (key->matches(QKeySequence::Undo) || key->matches(QKeySequence::Redo))
            return true;
        if (!key->text().isEmpty() || key->matches(QKeySequence::Paste))
            cell->selectAll();
        break;
    }
    return QWidget::eventFilter(watched, event);
}
