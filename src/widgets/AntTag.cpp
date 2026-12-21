#include "AntTag.h"

#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "core/AntTheme.h"
#include "core/AntFocusRing_p.h"
#include "styles/AntPalette.h"
#include "styles/AntTagStyle.h"

AntTag::AntTag(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntTagStyle>(this);
    setMouseTracking(true);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

AntTag::AntTag(const QString& text, QWidget* parent)
    : AntTag(parent)
{
    m_text = text;
}

QString AntTag::text() const { return m_text; }

void AntTag::setText(const QString& text)
{
    if (m_text == text)
    {
        return;
    }
    m_text = text;
    invalidateSizeHintCache();
    updateGeometry();
    update();
    Q_EMIT textChanged(m_text);
}

QString AntTag::color() const { return m_color; }

void AntTag::setColor(const QString& color)
{
    if (m_color == color)
    {
        return;
    }
    m_color = color;
    invalidateColorCache();
    update();
    Q_EMIT colorChanged(m_color);
}

QString AntTag::iconText() const { return m_iconText; }

void AntTag::setIconName(const QString& name)
{
    if (m_iconName == name) return;
    m_iconName = name;
    invalidateSizeHintCache();
    updateGeometry();
    update();
    Q_EMIT iconNameChanged(name);
}

void AntTag::setStrong(bool strong)
{
    if (m_strong == strong) return;
    m_strong = strong;
    invalidateSizeHintCache();
    updateGeometry();
    update();
    Q_EMIT strongChanged(strong);
}

void AntTag::setIconText(const QString& iconText)
{
    if (m_iconText == iconText)
    {
        return;
    }
    m_iconText = iconText;
    invalidateSizeHintCache();
    updateGeometry();
    update();
    Q_EMIT iconTextChanged(m_iconText);
}

bool AntTag::isClosable() const { return m_closable; }

void AntTag::setClosable(bool closable)
{
    if (m_closable == closable)
    {
        return;
    }
    m_closable = closable;
    updateInteraction();
    invalidateSizeHintCache();
    updateGeometry();
    update();
    Q_EMIT closableChanged(m_closable);
}

bool AntTag::isCheckable() const { return m_checkable; }

void AntTag::setCheckable(bool checkable)
{
    if (m_checkable == checkable)
    {
        return;
    }
    m_checkable = checkable;
    updateInteraction();
    update();
    Q_EMIT checkableChanged(m_checkable);
}

bool AntTag::isChecked() const { return m_checked; }

void AntTag::setChecked(bool checked)
{
    if (m_checked == checked)
    {
        return;
    }
    m_checked = checked;
    update();
    Q_EMIT checkedChanged(m_checked);
}

Ant::TagVariant AntTag::variant() const { return m_variant; }

void AntTag::setVariant(Ant::TagVariant variant)
{
    if (m_variant == variant)
    {
        return;
    }
    m_variant = variant;
    invalidateColorCache();
    update();
    Q_EMIT variantChanged(m_variant);
}

QSize AntTag::sizeHint() const
{
    if (!m_sizeHintDirty)
    {
        return m_cachedSizeHint;
    }

    const auto& token = antTheme->tokens();
    QFont f = font();
    f.setPixelSize(token.fontSizeSM);
    if (m_strong)
        f.setWeight(QFont::DemiBold);
    const int textWidth = QFontMetrics(f).horizontalAdvance(m_text);
    const int iconWidth = m_iconText.isEmpty() && m_iconName.isEmpty() ? 0
        : token.fontSizeSM + token.paddingXXS + token.lineWidth;
    const int closeWidth = m_closable ? token.fontSizeSM + token.paddingXXS - 3 * token.lineWidth : 0;
    m_cachedSizeHint = QSize(textWidth + iconWidth + closeWidth + 2 * token.paddingXS,
                             token.fontSizeSM + token.paddingXS + 2 * token.lineWidth);
    m_sizeHintDirty = false;
    return m_cachedSizeHint;
}

QSize AntTag::minimumSizeHint() const
{
    return sizeHint();
}

void AntTag::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::FontChange
        || event->type() == QEvent::ApplicationFontChange
        || event->type() == QEvent::StyleChange)
    {
        invalidateSizeHintCache();
        updateGeometry();
    }
    if (event->type() == QEvent::EnabledChange)
    {
        m_pressed = m_closePressed = m_closeHovered = false;
        updateInteraction();
    }
    QWidget::changeEvent(event);
}

void AntTag::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntTag::mouseMoveEvent(QMouseEvent* event)
{
    const bool hovered = rect().contains(event->pos());
    const bool closeHovered = m_closable && closeRect().contains(event->pos());
    const bool hoveredChanged = m_hovered != hovered;
    const bool closeChanged = m_closeHovered != closeHovered;
    if (hoveredChanged)
    {
        m_hovered = hovered;
    }
    if (m_closeHovered != closeHovered)
    {
        m_closeHovered = closeHovered;
        updateInteraction();
    }
    if (hoveredChanged)
    {
        update();
    }
    else if (closeChanged)
    {
        update(closeRect().adjusted(-2, -2, 2, 2));
    }
    QWidget::mouseMoveEvent(event);
}

void AntTag::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_keyboardFocus = false;
        m_pressed = true;
        m_closePressed = m_closable && closeRect().contains(event->pos());
        updateInteraction();
        update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntTag::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_pressed)
    {
        m_pressed = false;
        const bool onClose = m_closable && closeRect().contains(event->pos());
        const bool sameTarget = onClose == m_closePressed;
        m_closePressed = false;
        event->accept();
        update();
        if (!sameTarget || !rect().contains(event->pos()) || !isEnabled())
            return;
        if (onClose)
        {
            requestClose();
            return;
        }
        QPointer<AntTag> guard(this);
        if (m_checkable)
            setChecked(!m_checked);
        if (guard)
            Q_EMIT clicked();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AntTag::leaveEvent(QEvent* event)
{
    m_hovered = false;
    m_closeHovered = false;
    m_pressed = m_closePressed = false;
    updateInteraction();
    update();
    QWidget::leaveEvent(event);
}

QRect AntTag::closeRect() const
{
    const auto& token = antTheme->tokens();
    const int side = token.fontSizeSM - 2 * token.lineWidth;
    return QRect(isRightToLeft() ? token.paddingXS : width() - token.paddingXS - side,
                 (height() - side) / 2, side, side);
}

bool AntTag::isPressedState() const
{
    return m_pressed;
}

bool AntTag::isCloseHoveredState() const
{
    return m_closeHovered;
}

void AntTag::requestClose()
{
    QPointer<AntTag> guard(this);
    Q_EMIT closeRequested();
    if (guard)
        hide();
}

void AntTag::keyPressEvent(QKeyEvent* event)
{
    const bool space = event->key() == Qt::Key_Space;
    const bool close = m_closable && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter
                                     || (space && !m_checkable));
    if (isEnabled() && (close || (space && m_checkable)))
    {
        event->accept();
        if (!event->isAutoRepeat())
        {
            if (close)
                requestClose();
            else
                setChecked(!m_checked);
        }
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntTag::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    m_keyboardFocus = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason;
    updateInteraction();
    update();
}

void AntTag::focusOutEvent(QFocusEvent* event)
{
    m_keyboardFocus = false;
    updateInteraction();
    update();
    QWidget::focusOutEvent(event);
}

void AntTag::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateInteraction();
}

void AntTag::updateInteraction()
{
    setFocusPolicy(m_closable || m_checkable ? Qt::StrongFocus : Qt::NoFocus);
    setCursor(!isEnabled() ? Qt::ForbiddenCursor
              : (m_checkable || m_closeHovered) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (m_keyboardFocus || m_focusRing)
        AntFocusRing::syncButton(m_focusRing, this, m_keyboardFocus && m_checkable,
                                 antTheme->tokens().borderRadiusSM);
}

QColor AntTag::backgroundColor() const
{
    const auto& t = antTheme->tokens();
    if (!isEnabled())
        return m_checkable && !m_checked ? QColor(Qt::transparent) : t.colorBgContainerDisabled;
    if (m_checkable)
    {
        if (m_pressed)
            return t.colorPrimaryActive;
        if (m_checked)
            return m_hovered ? t.colorPrimaryHover : t.colorPrimary;
        return m_hovered ? t.colorFillSecondary : QColor(Qt::transparent);
    }
    ensureColorCache();
    return m_cachedBackground;
}

QColor AntTag::borderColor() const
{
    if (m_checkable || m_variant != Ant::TagVariant::Outlined)
        return Qt::transparent;
    if (!isEnabled())
        return antTheme->tokens().colorBorderDisabled;
    ensureColorCache();
    return m_cachedBorder;
}

QColor AntTag::textColor() const
{
    const auto& t = antTheme->tokens();
    if (!isEnabled())
        return t.colorTextDisabled;
    if (m_checkable)
        return m_checked || m_pressed ? t.colorTextLightSolid : m_hovered ? t.colorPrimary : t.colorText;
    ensureColorCache();
    return m_cachedText;
}

void AntTag::invalidateSizeHintCache()
{
    m_sizeHintDirty = true;
    m_cachedSizeHint = QSize();
}

void AntTag::invalidateColorCache()
{
    m_colorCacheDirty = true;
}

namespace
{
// antd 6.7.4 genPresetColor selects steps 1, 3, 6 and 7. These palettes are
// independent of the application's configurable primary colour.
struct TagPalette { const char* background; const char* border; const char* solid; const char* text; };
struct TagPreset { const char* name; TagPalette light; TagPalette dark; };
constexpr TagPreset presets[] = {
    {"blue", {"#e6f4ff", "#91caff", "#1677ff", "#0958d9"}, {"#111a2c", "#15325b", "#1668dc", "#3c89e8"}},
    {"cyan", {"#e6fffb", "#87e8de", "#13c2c2", "#08979c"}, {"#112123", "#144848", "#13a8a8", "#33bcb7"}},
    {"red", {"#fff1f0", "#ffa39e", "#f5222d", "#cf1322"}, {"#2a1215", "#58181c", "#d32029", "#e84749"}},
    {"purple", {"#f9f0ff", "#d3adf7", "#722ed1", "#531dab"}, {"#1a1325", "#301c4d", "#642ab5", "#854eca"}},
    {"green", {"#f6ffed", "#b7eb8f", "#52c41a", "#389e0d"}, {"#162312", "#274916", "#49aa19", "#6abe39"}},
    {"magenta", {"#fff0f6", "#ffadd2", "#eb2f96", "#c41d7f"}, {"#291321", "#551c3b", "#cb2b83", "#e0529c"}},
    {"orange", {"#fff7e6", "#ffd591", "#fa8c16", "#d46b08"}, {"#2b1d11", "#593815", "#d87a16", "#e89a3c"}},
    {"yellow", {"#feffe6", "#fffb8f", "#fadb14", "#d4b106"}, {"#2b2611", "#595014", "#d8bd14", "#e8d639"}},
    {"volcano", {"#fff2e8", "#ffbb96", "#fa541c", "#d4380d"}, {"#2b1611", "#592716", "#d84a1b", "#e87040"}},
    {"geekblue", {"#f0f5ff", "#adc6ff", "#2f54eb", "#1d39c4"}, {"#131629", "#1c2755", "#2b4acb", "#5273e0"}},
    {"gold", {"#fffbe6", "#ffe58f", "#faad14", "#d48806"}, {"#2b2111", "#594214", "#d89614", "#e8b339"}},
    {"lime", {"#fcffe6", "#eaff8f", "#a0d911", "#7cb305"}, {"#1f2611", "#3e4f13", "#8bbb11", "#a9d134"}},
};
}

void AntTag::ensureColorCache() const
{
    if (!m_colorCacheDirty)
        return;
    m_colorCacheDirty = false;
    const auto& t = antTheme->tokens();
    const bool dark = antTheme->isDarkMode();
    const bool solid = m_variant == Ant::TagVariant::Solid;
    QString key = m_color.trimmed().toLower();
    if (key == QLatin1String("pink"))
        key = QStringLiteral("magenta");

    m_cachedBackground = solid ? (dark ? AntPalette::alpha(t.colorTextLightSolid, 0.95) : QColor(Qt::black))
                               : t.colorFillTertiary;
    m_cachedText = solid ? t.colorBgBase : t.colorText;
    m_cachedBorder = t.colorBorder;
    if (key.isEmpty() || key == QLatin1String("default"))
        return;

    auto assign = [this, solid, &t](const QColor& bg, const QColor& border, const QColor& base, const QColor& text) {
        m_cachedBackground = solid ? base : bg;
        m_cachedText = solid ? t.colorTextLightSolid : text;
        m_cachedBorder = border;
    };
    if (key == QLatin1String("success"))
        assign(t.colorSuccessBg, t.colorSuccessBorder, t.colorSuccess, t.colorSuccess);
    else if (key == QLatin1String("warning"))
        assign(t.colorWarningBg, t.colorWarningBorder, t.colorWarning, t.colorWarning);
    else if (key == QLatin1String("error"))
        assign(t.colorErrorBg, t.colorErrorBorder, t.colorError, t.colorError);
    else
    {
        const bool info = key == QLatin1String("processing");
        if (info)
            key = QStringLiteral("blue");
        for (const auto& entry : presets)
        {
            if (key != QLatin1String(entry.name))
                continue;
            const auto& p = dark ? entry.dark : entry.light;
            assign(QColor(p.background), QColor(p.border),
                   info ? t.colorInfo : QColor(p.solid), info ? t.colorInfo : QColor(p.text));
            return;
        }
        const QColor color(key);
        if (color.isValid())
            assign(AntPalette::alpha(color, dark ? 0.2 : 0.1), color, color, color);
    }
}
