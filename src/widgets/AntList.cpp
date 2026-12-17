#include "AntList.h"

#include <QApplication>
#include <QChildEvent>
#include <QContextMenuEvent>
#include <QFrame>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScreen>
#include <QVBoxLayout>
#include <QtMath>
#include <QWheelEvent>
#include <QWindow>
#include <utility>

#include "../styles/AntListStyle.h"
#include "AntMenu.h"
#include "core/AntCompat.h"
#include "core/AntStyleBase.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"
#include "styles/AntPalette.h"
#include "widgets/AntIcon.h"

namespace
{
constexpr int kListContextMenuShadowMargin = 18;
constexpr int kListContextMenuPanelInset = 1;
constexpr int kListContextMenuMinWidth = 148;
constexpr int kListContextMenuMaxWidth = 320;

const AntList* parentListForItem(const QWidget* widget)
{
    return widget ? qobject_cast<const AntList*>(widget->parentWidget()) : nullptr;
}

QRect availableScreenGeometryForListPopup(const QPoint& globalPos, const QWidget* fallback)
{
    QScreen* screen = QGuiApplication::screenAt(globalPos);
    if (!screen && fallback && fallback->windowHandle())
    {
        screen = fallback->windowHandle()->screen();
    }
    if (!screen)
    {
        screen = QGuiApplication::primaryScreen();
    }
    return screen ? screen->availableGeometry() : QRect(globalPos - QPoint(400, 300), QSize(800, 600));
}

int listItemPaddingV(const AntList* list)
{
    const auto& token = antTheme->tokens();
    if (list)
    {
        switch (list->listSize())
        {
        case AntList::Small:
            return token.paddingXS;
        case AntList::Large:
            return token.padding;
        default:
            break;
        }
    }
    return token.paddingSM;
}

int listItemPaddingH(const AntList* list)
{
    const auto& token = antTheme->tokens();
    if (list && list->listSize() == AntList::Small)
        return token.padding;
    return list && (list->isBordered() || list->listSize() == AntList::Large) ? token.paddingLG : 0;
}

int listItemSeparator(const AntListItem* item)
{
    const auto* list = parentListForItem(item);
    if (!list || !list->isSplit())
        return 0;
    if (list->footerWidget())
        return antTheme->tokens().lineWidth;
    for (int i = list->itemCount() - 1; i >= 0; --i)
    {
        const auto* last = list->itemAt(i);
        if (last && !last->isHidden())
            return last == item ? 0 : antTheme->tokens().lineWidth;
    }
    return 0;
}

int tokenLineHeight(int fontSize)
{
    return qRound(fontSize * antTheme->tokens().lineHeight);
}

class AntListContextMenuPopup : public QFrame
{
public:
    explicit AntListContextMenuPopup(QWidget* parent)
        : QFrame(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
    {
        setObjectName(QStringLiteral("AntListContextMenuPopup"));
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_ShowWithoutActivating, true);
        setAutoFillBackground(false);
        setMouseTracking(true);

        auto* layout = new QVBoxLayout(this);
        const int margin = kListContextMenuShadowMargin + kListContextMenuPanelInset;
        layout->setContentsMargins(margin, margin, margin, margin);
        layout->setSpacing(0);

        m_menu = new AntMenu(this);
        m_menu->setObjectName(QStringLiteral("AntListContextMenu"));
        m_menu->setMode(Ant::MenuMode::Vertical);
        m_menu->setCompact(true);
        layout->addWidget(m_menu);

        connect(m_menu, &AntMenu::itemClicked, this, [this](const QString& key) {
            handleItemClicked(key);
        });
        connect(antTheme, &AntTheme::themeChanged, this, [this]() {
            syncTheme();
            update();
        });
    }

    ~AntListContextMenuPopup() override
    {
        uninstallGlobalEventFilter();
    }

    void setSourceMenu(AntMenu* menu)
    {
        m_sourceMenu = menu;
        rebuildMenu();
    }

    AntMenu* menu() const { return m_menu; }

    void popupAt(const QPoint& globalPos)
    {
        rebuildGeometry();
        QRect geometry(globalPos, size());
        const QRect screenRect = availableScreenGeometryForListPopup(globalPos, parentWidget());
        geometry.moveLeft(qBound(screenRect.left() + 4, geometry.left(), screenRect.right() - geometry.width() - 4));
        geometry.moveTop(qBound(screenRect.top() + 4, geometry.top(), screenRect.bottom() - geometry.height() - 4));
        setGeometry(geometry);
        installGlobalEventFilter();
        show();
        raise();
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (!isVisible())
        {
            return QFrame::eventFilter(watched, event);
        }

        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick)
        {
            auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (!geometry().contains(antEventGlobalPosition(mouseEvent)))
            {
                close();
            }
            return false;
        }

        if (event->type() == QEvent::KeyPress)
        {
            auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Escape)
            {
                close();
                return true;
            }
        }

        if (event->type() == QEvent::WindowDeactivate)
        {
            close();
        }

        return QFrame::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)
        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);

        const QRect panel = rect().adjusted(kListContextMenuShadowMargin,
                                            kListContextMenuShadowMargin,
                                            -kListContextMenuShadowMargin,
                                            -kListContextMenuShadowMargin);
        antTheme->drawEffectShadow(&painter, panel, 12, token.borderRadiusLG, 0.72);
        const QColor border = antTheme->isDarkMode()
                                  ? AntPalette::alpha(token.colorTextLightSolid, 0.18)
                                  : token.colorBorder;
        painter.setPen(QPen(border, token.lineWidth));
        painter.setBrush(token.colorBgElevated);
        painter.drawRoundedRect(QRectF(panel).adjusted(0.5, 0.5, -0.5, -0.5),
                                token.borderRadiusLG,
                                token.borderRadiusLG);
    }

    void hideEvent(QHideEvent* event) override
    {
        uninstallGlobalEventFilter();
        QFrame::hideEvent(event);
        deleteLater();
    }

private:
    void installGlobalEventFilter()
    {
        if (!qApp || m_eventFilterInstalled)
        {
            return;
        }
        qApp->installEventFilter(this);
        m_eventFilterInstalled = true;
    }

    void uninstallGlobalEventFilter()
    {
        if (!qApp || !m_eventFilterInstalled)
        {
            return;
        }
        qApp->removeEventFilter(this);
        m_eventFilterInstalled = false;
    }

    void syncTheme()
    {
        if (!m_menu)
        {
            return;
        }
        m_menu->setMenuTheme(antTheme->isDarkMode()
                                 ? Ant::MenuTheme::Dark
                                 : Ant::MenuTheme::Light);
    }

    void addClonedItem(const AntMenuItem& item)
    {
        if (!m_menu)
        {
            return;
        }

        if (item.divider)
        {
            m_menu->addDivider();
            return;
        }

        const bool hasAntIcon = item.iconType != Ant::IconType::None;
        if (item.subMenu)
        {
            if (hasAntIcon)
            {
                m_menu->addSubMenu(item.key, item.label, item.iconType, item.disabled);
            }
            else
            {
                m_menu->addSubMenu(item.key, item.label, item.iconText, item.disabled);
            }
            return;
        }

        if (!item.parentKey.isEmpty())
        {
            if (hasAntIcon)
            {
                m_menu->addSubItem(item.parentKey,
                                   item.key,
                                   item.label,
                                   item.iconType,
                                   item.extra,
                                   item.disabled,
                                   item.danger);
            }
            else
            {
                m_menu->addSubItem(item.parentKey,
                                   item.key,
                                   item.label,
                                   item.iconText,
                                   item.extra,
                                   item.disabled,
                                   item.danger);
            }
            return;
        }

        if (hasAntIcon)
        {
            m_menu->addItem(item.key, item.label, item.iconType, item.extra, item.disabled, item.danger);
        }
        else
        {
            m_menu->addItem(item.key, item.label, item.iconText, item.extra, item.disabled, item.danger);
        }
    }

    void rebuildMenu()
    {
        if (!m_menu)
        {
            return;
        }

        m_menu->clearItems();
        if (!m_sourceMenu)
        {
            return;
        }

        syncTheme();
        m_menu->setSelectable(m_sourceMenu->isSelectable());
        m_menu->setSelectedKey(m_sourceMenu->selectedKey());
        for (int i = 0; i < m_sourceMenu->itemCount(); ++i)
        {
            addClonedItem(m_sourceMenu->itemAt(i));
        }
    }

    void rebuildGeometry()
    {
        if (!m_menu)
        {
            return;
        }

        rebuildMenu();

        const auto& token = antTheme->tokens();
        QFont textFont = m_menu->font();
        textFont.setPixelSize(token.fontSize);
        const QFontMetrics fm(textFont);

        int maxTextWidth = 96;
        bool hasIcon = false;
        for (int i = 0; m_sourceMenu && i < m_sourceMenu->itemCount(); ++i)
        {
            const AntMenuItem item = m_sourceMenu->itemAt(i);
            if (item.divider || !item.parentKey.isEmpty())
            {
                continue;
            }
            maxTextWidth = qMax(maxTextWidth, fm.horizontalAdvance(item.label));
            hasIcon = hasIcon || item.iconType != Ant::IconType::None || !item.iconText.isEmpty();
        }

        const int iconSpace = hasIcon ? 48 : 28;
        const int menuWidth = qBound(kListContextMenuMinWidth,
                                     maxTextWidth + token.paddingLG * 2 + iconSpace,
                                     kListContextMenuMaxWidth);
        m_menu->setFixedWidth(menuWidth);
        m_menu->adjustSize();

        const int margin = kListContextMenuShadowMargin + kListContextMenuPanelInset;
        setFixedSize(menuWidth + margin * 2, m_menu->sizeHint().height() + margin * 2);
        update();
    }

    AntMenuItem sourceItemForKey(const QString& key) const
    {
        if (!m_sourceMenu)
        {
            return {};
        }
        for (int i = 0; i < m_sourceMenu->itemCount(); ++i)
        {
            const AntMenuItem item = m_sourceMenu->itemAt(i);
            if (item.key == key)
            {
                return item;
            }
        }
        return {};
    }

    void handleItemClicked(const QString& key)
    {
        if (!m_sourceMenu)
        {
            close();
            return;
        }

        const AntMenuItem item = sourceItemForKey(key);
        if (item.subMenu)
        {
            return;
        }

        QPointer<AntMenu> sourceGuard = m_sourceMenu;
        QPointer<QAction> action = item.action;
        Q_EMIT sourceGuard->itemClicked(key);
        if (sourceGuard && sourceGuard->isSelectable())
        {
            sourceGuard->setSelectedKey(key);
            Q_EMIT sourceGuard->itemSelected(key);
        }
        if (action)
        {
            action->trigger();
        }
        close();
    }

    QPointer<AntMenu> m_sourceMenu;
    AntMenu* m_menu = nullptr;
    bool m_eventFilterInstalled = false;
};
} // namespace

// ─── AntListItemMeta ───

AntListItemMeta::AntListItemMeta(QWidget* parent)
    : QWidget(parent)
{
    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        update();
    });
}

void AntListItemMeta::setAvatar(QWidget* widget)
{
    if (m_avatar == widget)
    {
        return;
    }
    if (m_avatar)
    {
        m_avatar->setParent(nullptr);
    }
    m_avatar = widget;
    if (m_avatar)
    {
        m_avatar->setParent(this);
        m_avatar->show();
    }
    syncAvatarGeometry();
    updateGeometry();
    update();
}

QWidget* AntListItemMeta::avatar() const { return m_avatar.data(); }

void AntListItemMeta::setTitle(const QString& title)
{
    if (m_title == title)
    {
        return;
    }
    m_title = title;
    updateGeometry();
    update();
}

QString AntListItemMeta::title() const { return m_title; }

void AntListItemMeta::setDescription(const QString& description)
{
    if (m_description == description)
    {
        return;
    }
    m_description = description;
    updateGeometry();
    update();
}

QString AntListItemMeta::description() const { return m_description; }

QSize AntListItemMeta::sizeHint() const
{
    const auto& token = antTheme->tokens();
    const int avatarSpace = m_avatar ? m_avatar->sizeHint().width() + token.padding : 0;

    QFont titleFont = font();
    titleFont.setPixelSize(token.fontSize);
    titleFont.setWeight(QFont::DemiBold);
    QFontMetrics titleFm(titleFont);

    QFont descFont = font();
    descFont.setPixelSize(token.fontSize);
    QFontMetrics descFm(descFont);

    int height = tokenLineHeight(token.fontSize);
    if (!m_description.isEmpty())
    {
        height += token.paddingXXS + tokenLineHeight(token.fontSize);
    }

    int width = avatarSpace;
    width += qMax(titleFm.horizontalAdvance(m_title),
                  m_description.isEmpty() ? 0 : descFm.horizontalAdvance(m_description));
    width = qMax(width, 80);

    return QSize(width, qMax(height, m_avatar ? m_avatar->sizeHint().height() : 0));
}

void AntListItemMeta::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    const auto& token = antTheme->tokens();
    const QRect tr = textRect();

    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    QFont titleFont = painter.font();
    titleFont.setPixelSize(token.fontSize);
    titleFont.setWeight(QFont::DemiBold);
    painter.setFont(titleFont);
    painter.setPen(token.colorText);

    QFontMetrics titleFm(titleFont);
    const int titleLineHeight = tokenLineHeight(token.fontSize);
    const int titleBaseline = tr.top() + (titleLineHeight - titleFm.height()) / 2 + titleFm.ascent();
    painter.drawText(tr.left(), titleBaseline, m_title);

    if (!m_description.isEmpty())
    {
        QFont descFont = painter.font();
        descFont.setPixelSize(token.fontSize);
        descFont.setWeight(QFont::Normal);
        painter.setFont(descFont);
        painter.setPen(token.colorTextSecondary);

        QFontMetrics descFm(descFont);
        const int descTop = tr.top() + titleLineHeight + token.paddingXXS;
        const int descBaseline = descTop + (tokenLineHeight(token.fontSize) - descFm.height()) / 2 + descFm.ascent();
        painter.drawText(tr.left(), descBaseline, m_description);
    }
}

void AntListItemMeta::resizeEvent(QResizeEvent* event)
{
    syncAvatarGeometry();
    QWidget::resizeEvent(event);
}

QRect AntListItemMeta::avatarRect() const
{
    if (!m_avatar)
    {
        return {};
    }
    const QSize sz = m_avatar->sizeHint();
    return QRect(0, (height() - sz.height()) / 2, sz.width(), sz.height());
}

QRect AntListItemMeta::textRect() const
{
    const int left = m_avatar ? avatarRect().right() + antTheme->tokens().padding : 0;
    return QRect(left, 0, width() - left, height());
}

void AntListItemMeta::syncAvatarGeometry()
{
    if (m_avatar)
    {
        m_avatar->setGeometry(avatarRect());
        m_avatar->show();
    }
}

// ─── AntListItem ───

AntListItem::AntListItem(QWidget* parent)
    : QWidget(parent)
{
    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        update();
    });
}

void AntListItem::setText(const QString& text)
{
    if (m_text == text)
    {
        return;
    }
    m_text = text;
    updateGeometry();
    update();
    Q_EMIT textChanged(m_text);
    Q_EMIT changed();
}

QString AntListItem::text() const { return m_text; }

void AntListItem::setIcon(const QIcon& icon)
{
    m_icon = icon;
    m_iconSource = m_icon.isNull() ? IconSource::None : IconSource::QtIcon;
    m_iconType = Ant::IconType::None;
    m_iconName.clear();
    m_iconPixmap = QPixmap();
    syncAntIconWidget();
    updateGeometry();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

QIcon AntListItem::icon() const { return m_icon; }

void AntListItem::setIcon(Ant::IconType iconType, Ant::IconTheme theme)
{
    if (m_iconSource == IconSource::AntIconType && m_iconType == iconType && m_iconTheme == theme)
    {
        return;
    }
    m_iconSource = iconType == Ant::IconType::None ? IconSource::None : IconSource::AntIconType;
    m_icon = QIcon();
    m_iconType = iconType;
    m_iconName.clear();
    m_iconPixmap = QPixmap();
    m_iconTheme = theme;
    syncAntIconWidget();
    updateGeometry();
    update();
    Q_EMIT iconSizeChanged(m_iconSize);
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

Ant::IconType AntListItem::iconType() const { return m_iconType; }

void AntListItem::setIconName(const QString& iconName, Ant::IconTheme theme)
{
    if (m_iconSource == IconSource::AntIconName && m_iconName == iconName && m_iconTheme == theme)
    {
        return;
    }
    m_iconSource = iconName.isEmpty() ? IconSource::None : IconSource::AntIconName;
    m_icon = QIcon();
    m_iconName = iconName;
    m_iconType = Ant::IconType::None;
    m_iconPixmap = QPixmap();
    m_iconTheme = theme;
    syncAntIconWidget();
    updateGeometry();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

QString AntListItem::iconName() const { return m_iconName; }

void AntListItem::setIconTheme(Ant::IconTheme theme)
{
    if (m_iconTheme == theme)
    {
        return;
    }
    m_iconTheme = theme;
    syncAntIconWidget();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

Ant::IconTheme AntListItem::iconTheme() const { return m_iconTheme; }

void AntListItem::setIconColor(const QColor& color)
{
    if (m_iconColor == color)
    {
        return;
    }
    m_iconColor = color;
    syncAntIconWidget();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

QColor AntListItem::iconColor() const { return m_iconColor; }

void AntListItem::setIconTwoToneColor(const QColor& color)
{
    if (m_iconTwoToneColor == color)
    {
        return;
    }
    m_iconTwoToneColor = color;
    syncAntIconWidget();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

QColor AntListItem::iconTwoToneColor() const { return m_iconTwoToneColor; }

void AntListItem::setIconPixmap(const QPixmap& pixmap)
{
    if (m_iconSource == IconSource::Pixmap && m_iconPixmap.cacheKey() == pixmap.cacheKey())
    {
        return;
    }
    m_iconPixmap = pixmap;
    m_iconSource = m_iconPixmap.isNull() ? IconSource::None : IconSource::Pixmap;
    m_icon = QIcon();
    m_iconType = Ant::IconType::None;
    m_iconName.clear();
    syncAntIconWidget();
    updateGeometry();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

QPixmap AntListItem::iconPixmap() const { return m_iconPixmap; }

void AntListItem::setIconImage(const QImage& image)
{
    setIconPixmap(image.isNull() ? QPixmap() : QPixmap::fromImage(image));
}

QImage AntListItem::iconImage() const
{
    return m_iconPixmap.isNull() ? QImage() : m_iconPixmap.toImage();
}

void AntListItem::setIconSize(const QSize& size)
{
    const QSize normalized(qMax(0, size.width()), qMax(0, size.height()));
    if (m_iconSize == normalized)
    {
        return;
    }
    m_iconSize = normalized;
    syncAntIconWidget();
    updateGeometry();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

QSize AntListItem::iconSize() const { return m_iconSize; }

bool AntListItem::hasIcon() const
{
    switch (m_iconSource)
    {
    case IconSource::QtIcon:
        return !m_icon.isNull();
    case IconSource::AntIconType:
        return m_iconType != Ant::IconType::None;
    case IconSource::AntIconName:
        return !m_iconName.isEmpty();
    case IconSource::Pixmap:
        return !m_iconPixmap.isNull();
    case IconSource::None:
    default:
        return false;
    }
}

void AntListItem::clearIcon()
{
    if (!hasIcon() && m_iconSource == IconSource::None)
    {
        return;
    }
    m_iconSource = IconSource::None;
    m_icon = QIcon();
    m_iconType = Ant::IconType::None;
    m_iconName.clear();
    m_iconPixmap = QPixmap();
    syncAntIconWidget();
    updateGeometry();
    update();
    Q_EMIT iconChanged();
    Q_EMIT changed();
}

void AntListItem::setData(int role, const QVariant& value)
{
    if (role == Qt::DisplayRole || role == Qt::EditRole)
    {
        setText(value.toString());
        return;
    }
    if (role == Qt::DecorationRole && value.canConvert<QIcon>())
    {
        setIcon(value.value<QIcon>());
        return;
    }
    if (role == Qt::DecorationRole && value.canConvert<QPixmap>())
    {
        setIconPixmap(value.value<QPixmap>());
        return;
    }
    if (role == Qt::DecorationRole && value.canConvert<QImage>())
    {
        setIconImage(value.value<QImage>());
        return;
    }
    if (role == Qt::CheckStateRole)
    {
        setCheckState(static_cast<Qt::CheckState>(value.toInt()));
        return;
    }

    if (m_roleData.value(role) == value)
    {
        return;
    }
    m_roleData.insert(role, value);
    Q_EMIT dataChanged(role, value);
    Q_EMIT changed();
}

QVariant AntListItem::data(int role) const
{
    if (role == Qt::DisplayRole || role == Qt::EditRole)
    {
        return m_text;
    }
    if (role == Qt::DecorationRole)
    {
        switch (m_iconSource)
        {
        case IconSource::Pixmap:
            return QVariant::fromValue(m_iconPixmap);
        case IconSource::AntIconType:
            return QVariant::fromValue(static_cast<int>(m_iconType));
        case IconSource::AntIconName:
            return m_iconName;
        case IconSource::QtIcon:
        case IconSource::None:
        default:
            return QVariant::fromValue(m_icon);
        }
    }
    if (role == Qt::CheckStateRole)
    {
        return m_checkState;
    }
    return m_roleData.value(role);
}

void AntListItem::setCheckState(Qt::CheckState state)
{
    if (m_checkState == state)
    {
        return;
    }
    m_checkState = state;
    update();
    Q_EMIT checkStateChanged(m_checkState);
    Q_EMIT changed();
}

Qt::CheckState AntListItem::checkState() const { return m_checkState; }

void AntListItem::setFlags(Qt::ItemFlags flags)
{
    if (m_flags == flags)
    {
        return;
    }
    m_flags = flags;
    update();
    Q_EMIT flagsChanged(m_flags);
    Q_EMIT changed();
}

Qt::ItemFlags AntListItem::flags() const { return m_flags; }

void AntListItem::setSelected(bool selected)
{
    if (m_selected == selected)
    {
        return;
    }
    m_selected = selected;
    update();
    Q_EMIT selectedChanged(m_selected);
}

bool AntListItem::isSelected() const { return m_selected; }

void AntListItem::setMeta(AntListItemMeta* meta)
{
    if (m_meta == meta)
    {
        return;
    }
    if (m_meta)
    {
        m_meta->setParent(nullptr);
    }
    m_meta = meta;
    if (m_meta)
    {
        m_meta->setParent(this);
        m_meta->show();
    }
    syncLayout();
    updateGeometry();
    update();
}

AntListItemMeta* AntListItem::meta() const { return m_meta.data(); }

void AntListItem::setExtraWidget(QWidget* widget)
{
    if (m_extra == widget)
    {
        return;
    }
    if (m_extra)
    {
        m_extra->setParent(nullptr);
    }
    m_extra = widget;
    if (m_extra)
    {
        m_extra->setParent(this);
        m_extra->show();
    }
    syncLayout();
    updateGeometry();
    update();
}

QWidget* AntListItem::extraWidget() const { return m_extra.data(); }

void AntListItem::addActionWidget(QWidget* widget)
{
    if (!widget)
    {
        return;
    }
    widget->setParent(this);
    widget->show();
    m_actions.append(widget);
    syncLayout();
    updateGeometry();
    update();
}

QList<QWidget*> AntListItem::actionWidgets() const
{
    QList<QWidget*> result;
    for (const auto& a : m_actions)
    {
        if (a)
        {
            result.append(a.data());
        }
    }
    return result;
}

void AntListItem::setContentWidget(QWidget* widget)
{
    if (m_content == widget)
    {
        return;
    }
    if (m_content)
    {
        m_content->setParent(nullptr);
    }
    m_content = widget;
    if (m_content)
    {
        m_content->setParent(this);
        m_content->show();
    }
    syncLayout();
    updateGeometry();
    update();
}

QWidget* AntListItem::contentWidget() const { return m_content.data(); }

QSize AntListItem::sizeHint() const
{
    const auto& token = antTheme->tokens();
    const int paddingV = listItemPaddingV(parentListForItem(this));

    int contentHeight = tokenLineHeight(token.fontSize);
    if (m_meta)
    {
        contentHeight = m_meta->sizeHint().height();
    }
    if (!m_text.isEmpty())
    {
        contentHeight = qMax(contentHeight, tokenLineHeight(token.fontSize));
    }
    if (hasIcon())
    {
        contentHeight = qMax(contentHeight, effectiveIconSize().height());
    }
    if (m_content)
    {
        contentHeight = qMax(contentHeight, m_content->sizeHint().height());
    }
    if (m_extra)
    {
        contentHeight = qMax(contentHeight, m_extra->sizeHint().height());
    }
    for (const auto& a : m_actions)
    {
        if (a)
        {
            contentHeight = qMax(contentHeight, a->sizeHint().height());
        }
    }

    return QSize(200, contentHeight + paddingV * 2 + listItemSeparator(this));
}

void AntListItem::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

    const auto& token = antTheme->tokens();
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    if (m_selected)
    {
        const QRectF selectedRect = rect().adjusted(2, 2, -2, -2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorPrimaryBg);
        painter.drawRoundedRect(selectedRect, token.borderRadiusSM, token.borderRadiusSM);
    }

    const auto* list = parentListForItem(this);
    if (list && list->m_keyboardFocus && list->currentItem() == this && isEnabled())
        AntStyleBase::drawButtonFocusOutline(&painter, QRectF(rect()).adjusted(5, 5, -5, -5), token.borderRadiusSM);

    if (usesPaintedIcon())
    {
        drawPaintedIcon(&painter, leadingIconRect());
    }

    if (!m_text.isEmpty() && !m_meta && !m_content)
    {
        const int paddingV = listItemPaddingV(list);
        const int paddingH = listItemPaddingH(list);
        const int checkSize = m_checkState == Qt::Unchecked && !(m_flags & Qt::ItemIsUserCheckable) ? 0 : token.fontSizeLG;
        int x = paddingH;
        const int centerY = height() / 2;

        if (checkSize > 0)
        {
            const QRect checkRect(x, centerY - checkSize / 2, checkSize, checkSize);
            const bool checked = m_checkState == Qt::Checked;
            const bool enabled = isEnabled() && (m_flags & Qt::ItemIsEnabled);
            const QColor border = checked && enabled ? token.colorPrimary : token.colorBorder;
            const QColor bg = !enabled ? token.colorBgContainerDisabled : checked ? token.colorPrimary : token.colorBgContainer;
            AntStyleBase::drawCrispRoundedRect(&painter, checkRect, QPen(border, token.lineWidth), bg,
                                                token.borderRadiusSM, token.borderRadiusSM);
            if (checked)
            {
                painter.setPen(QPen(enabled ? token.colorTextLightSolid : token.colorTextDisabled, 2));
                const auto mark = [&](qreal x, qreal y) { return QPointF(checkRect.x() + x * checkSize, checkRect.y() + y * checkSize); };
                const QPointF points[] = {mark(.24, .48), mark(.43, .68), mark(.77, .30)};
                painter.drawPolyline(points, 3);
            }
            else if (m_checkState == Qt::PartiallyChecked)
            {
                painter.fillRect(checkRect.adjusted(checkSize / 4, checkSize / 4, -checkSize / 4, -checkSize / 4),
                                 enabled ? token.colorPrimary : token.colorTextDisabled);
            }
            x += checkSize + token.paddingXS;
        }

        if (hasIcon())
        {
            const QSize iconSize = effectiveIconSize();
            x += iconSize.width() + token.paddingXS;
        }

        QFont textFont = painter.font();
        textFont.setPixelSize(token.fontSize);
        painter.setFont(textFont);
        painter.setPen(isEnabled() && (m_flags & Qt::ItemIsEnabled) ? token.colorText : token.colorTextDisabled);
        painter.drawText(QRect(x,
                               paddingV,
                               qMax(0, width() - x - paddingH),
                               height() - paddingV * 2 - listItemSeparator(this)),
                         Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                         m_text);
    }

    if (m_actions.size() <= 1)
    {
        return;
    }

    painter.setPen(QPen(token.colorSplit, token.lineWidth));

    const QRect ar = actionsRect();
    int x = ar.left();
    for (int i = 0; i < m_actions.size() - 1; ++i)
    {
        const auto& action = m_actions.at(i);
        if (!action)
        {
            continue;
        }
        x += action->sizeHint().width() + token.paddingXS;
        const int lineHeight = qMax(1, tokenLineHeight(token.fontSize) - token.paddingXS);
        const int lineTop = ar.center().y() - lineHeight / 2;
        painter.drawLine(QPoint(x, lineTop), QPoint(x, lineTop + lineHeight));
        x += token.paddingXS;
    }
}

void AntListItem::resizeEvent(QResizeEvent* event)
{
    syncLayout();
    QWidget::resizeEvent(event);
}

QRect AntListItem::metaRect() const
{
    if (!m_meta)
    {
        return {};
    }
    const auto& token = antTheme->tokens();
    const auto* list = parentListForItem(this);
    const int paddingV = listItemPaddingV(list);
    const int paddingH = listItemPaddingH(list);
    const QSize sz = m_meta->sizeHint();
    int left = paddingH;
    if (hasIcon())
    {
        const QRect iconRect = leadingIconRect();
        left = iconRect.left() + iconRect.width() + token.paddingXS;
    }
    int right = width() - paddingH;
    if (m_extra)
    {
        right = extraRect().left() - token.padding;
    }
    if (!m_actions.isEmpty())
    {
        right = qMin(right, actionsRect().left() - token.paddingXL);
    }
    return QRect(left, paddingV, qMax(0, qMin(sz.width(), right - left)), height() - paddingV * 2);
}

QRect AntListItem::extraRect() const
{
    if (!m_extra)
    {
        return {};
    }
    const auto& token = antTheme->tokens();
    const auto* list = parentListForItem(this);
    const int paddingV = listItemPaddingV(list);
    const int paddingH = listItemPaddingH(list);
    const QSize sz = m_extra->sizeHint();
    return QRect(width() - paddingH - sz.width(), paddingV, sz.width(), height() - paddingV * 2);
}

QRect AntListItem::actionsRect() const
{
    if (m_actions.isEmpty())
    {
        return {};
    }
    const auto& token = antTheme->tokens();
    const auto* list = parentListForItem(this);
    const int paddingH = listItemPaddingH(list);
    const int h = tokenLineHeight(token.fontSize);
    const int w = actionsWidth();
    return QRect(width() - paddingH - w, (height() - h) / 2, w, h);
}

int AntListItem::actionsWidth() const
{
    const auto& token = antTheme->tokens();
    int width = 0;
    int count = 0;
    for (const auto& action : m_actions)
    {
        if (!action)
        {
            continue;
        }
        width += action->sizeHint().width();
        ++count;
    }
    if (count > 1)
    {
        width += (count - 1) * token.padding;
    }
    return width;
}

QRect AntListItem::leadingIconRect() const
{
    if (!hasIcon())
    {
        return {};
    }

    const auto& token = antTheme->tokens();
    const auto* list = parentListForItem(this);
    const int paddingH = listItemPaddingH(list);
    const int checkSize = m_checkState == Qt::Unchecked && !(m_flags & Qt::ItemIsUserCheckable) ? 0 : token.fontSizeLG;
    int x = paddingH;
    if (checkSize > 0)
    {
        x += checkSize + token.paddingXS;
    }

    const QSize iconSize = effectiveIconSize();
    return QRect(x, height() / 2 - iconSize.height() / 2, iconSize.width(), iconSize.height());
}

void AntListItem::syncAntIconWidget()
{
    if (!usesAntIconWidget())
    {
        if (m_antIconWidget)
        {
            m_antIconWidget->hide();
        }
        return;
    }

    if (!m_antIconWidget)
    {
        m_antIconWidget = new AntIcon(this);
        m_antIconWidget->hide();
    }

    if (m_iconSource == IconSource::AntIconType)
    {
        m_antIconWidget->setIconType(m_iconType);
    }
    else
    {
        m_antIconWidget->setIconName(m_iconName);
    }
    m_antIconWidget->setIconTheme(m_iconTheme);
    m_antIconWidget->setColor(m_iconColor);
    m_antIconWidget->setTwoToneColor(m_iconTwoToneColor);

    const QRect iconRect = leadingIconRect();
    const int squareSize = qMax(1, qMin(iconRect.width(), iconRect.height()));
    m_antIconWidget->setIconSize(squareSize);
    if (!iconRect.isEmpty())
    {
        m_antIconWidget->setGeometry(iconRect);
        m_antIconWidget->show();
    }
}

bool AntListItem::usesAntIconWidget() const
{
    return m_iconSource == IconSource::AntIconType || m_iconSource == IconSource::AntIconName;
}

bool AntListItem::usesPaintedIcon() const
{
    return m_iconSource == IconSource::QtIcon || m_iconSource == IconSource::Pixmap;
}

QSize AntListItem::effectiveIconSize() const
{
    if (m_iconSize.isValid() && !m_iconSize.isEmpty())
    {
        return m_iconSize;
    }
    return QSize(16, 16);
}

void AntListItem::drawPaintedIcon(QPainter* painter, const QRect& iconRect) const
{
    if (!painter || iconRect.isEmpty() || !usesPaintedIcon())
    {
        return;
    }

    if (m_iconSource == IconSource::QtIcon)
    {
        m_icon.paint(painter, iconRect);
        return;
    }

    if (m_iconPixmap.isNull())
    {
        return;
    }
    const qreal dpr = painter->device() ? qMax<qreal>(1.0, painter->device()->devicePixelRatioF()) : devicePixelRatioF();
    const QSize pixelSize(qMax(1, qCeil(iconRect.width() * dpr)),
                          qMax(1, qCeil(iconRect.height() * dpr)));
    QPixmap scaled = m_iconPixmap.scaled(pixelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(dpr);

    const QSizeF logicalSize(static_cast<qreal>(scaled.width()) / dpr,
                             static_cast<qreal>(scaled.height()) / dpr);
    const QPointF topLeft(iconRect.left() + (iconRect.width() - logicalSize.width()) / 2.0,
                          iconRect.top() + (iconRect.height() - logicalSize.height()) / 2.0);
    painter->drawPixmap(topLeft, scaled);
}

void AntListItem::syncLayout()
{
    syncAntIconWidget();

    if (m_meta)
    {
        m_meta->setGeometry(metaRect());
        m_meta->show();
    }
    if (m_extra)
    {
        m_extra->setGeometry(extraRect());
        m_extra->show();
    }
    if (m_content)
    {
        const auto* list = parentListForItem(this);
        const int paddingV = listItemPaddingV(list);
        const int paddingH = listItemPaddingH(list);
        const QRect mr = metaRect();
        const QRect er = m_extra ? extraRect() : QRect(width(), 0, 0, 0);
        int left = m_meta ? mr.right() + antTheme->tokens().padding : paddingH;
        if (!m_meta && hasIcon())
        {
            const QRect iconRect = leadingIconRect();
            left = iconRect.left() + iconRect.width() + antTheme->tokens().paddingXS;
        }
        int right = er.left() - antTheme->tokens().padding;
        if (!m_actions.isEmpty())
        {
            right = qMin(right, actionsRect().left() - antTheme->tokens().paddingXL);
        }
        m_content->setGeometry(QRect(left, paddingV, qMax(0, right - left), height() - paddingV * 2));
        m_content->show();
    }

    if (!m_actions.isEmpty())
    {
        const QRect ar = actionsRect();
        int x = ar.left();
        for (const auto& a : m_actions)
        {
            if (a)
            {
                const QSize sz = a->sizeHint();
                a->setGeometry(x, ar.top(), sz.width(), ar.height());
                a->show();
                x += sz.width() + antTheme->tokens().padding;
            }
        }
    }
}

// ─── AntList ───

AntList::AntList(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntListStyle>(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setFocusPolicy(Qt::StrongFocus);
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        syncLayout();
        updateGeometry();
        update();
    });
}

AntList::~AntList()
{
    if (m_contextMenuPopup)
    {
        m_contextMenuPopup->removeEventFilter(this);
    }
    for (const auto& item : std::as_const(m_items))
    {
        uninstallContextMenuFilters(item);
    }
}

bool AntList::isBordered() const { return m_bordered; }

void AntList::setBordered(bool bordered)
{
    if (m_bordered == bordered)
    {
        return;
    }
    m_bordered = bordered;
    syncLayout();
    updateGeometry();
    update();
    Q_EMIT borderedChanged(m_bordered);
}

bool AntList::isSplit() const { return m_split; }

void AntList::setSplit(bool split)
{
    if (m_split == split)
    {
        return;
    }
    m_split = split;
    syncLayout();
    updateGeometry();
    update();
    Q_EMIT splitChanged(m_split);
}

int AntList::listSize() const { return m_listSize; }

void AntList::setListSize(int size)
{
    if (m_listSize == size)
    {
        return;
    }
    m_listSize = size;
    syncLayout();
    updateGeometry();
    update();
    Q_EMIT listSizeChanged(m_listSize);
}

void AntList::setHeaderWidget(QWidget* widget)
{
    if (m_header == widget)
    {
        return;
    }
    if (m_header)
    {
        m_header->setParent(nullptr);
    }
    m_header = widget;
    if (m_header)
    {
        m_header->setParent(this);
        m_header->show();
    }
    syncLayout();
    updateGeometry();
    update();
}

QWidget* AntList::headerWidget() const { return m_header.data(); }

void AntList::setFooterWidget(QWidget* widget)
{
    if (m_footer == widget)
    {
        return;
    }
    if (m_footer)
    {
        m_footer->setParent(nullptr);
    }
    m_footer = widget;
    if (m_footer)
    {
        m_footer->setParent(this);
        m_footer->show();
    }
    syncLayout();
    updateGeometry();
    update();
}

QWidget* AntList::footerWidget() const { return m_footer.data(); }

void AntList::addItem(AntListItem* item)
{
    if (!item)
    {
        return;
    }
    adoptItem(item);
    m_items.append(item);
    syncLayout();
    updateGeometry();
    update();
}

void AntList::addItem(const QString& text)
{
    auto* listItem = new AntListItem;
    listItem->setText(text);
    addItem(listItem);
}

void AntList::addItems(const QStringList& labels)
{
    if (labels.isEmpty())
    {
        return;
    }
    for (const QString& label : labels)
    {
        auto* listItem = new AntListItem;
        listItem->setText(label);
        adoptItem(listItem);
        m_items.append(listItem);
    }
    syncLayout();
    updateGeometry();
    update();
    setProperty("antListLastBulkOperation", QStringLiteral("addItems"));
    setProperty("antListLastBulkItemCount", labels.size());
    setProperty("antListLastBulkLayoutCount", 1);
}

void AntList::insertItem(int index, AntListItem* item)
{
    if (!item)
    {
        return;
    }
    index = qBound(0, index, m_items.size());
    adoptItem(item);
    m_items.insert(index, item);
    syncLayout();
    updateGeometry();
    update();
}

void AntList::insertItem(int index, const QString& text)
{
    auto* listItem = new AntListItem;
    listItem->setText(text);
    insertItem(index, listItem);
}

void AntList::insertItems(int index, const QStringList& labels)
{
    if (labels.isEmpty())
    {
        return;
    }
    int insertIndex = qBound(0, index, m_items.size());
    for (const QString& label : labels)
    {
        auto* listItem = new AntListItem;
        listItem->setText(label);
        adoptItem(listItem);
        m_items.insert(insertIndex, listItem);
        ++insertIndex;
    }
    syncLayout();
    updateGeometry();
    update();
    setProperty("antListLastBulkOperation", QStringLiteral("insertItems"));
    setProperty("antListLastBulkItemCount", labels.size());
    setProperty("antListLastBulkLayoutCount", 1);
}

void AntList::removeItem(AntListItem* item)
{
    if (!item)
    {
        return;
    }
    if (m_items.removeAll(item) > 0)
    {
        detachItem(item);
    }
    syncLayout();
    updateGeometry();
    update();
}

int AntList::itemCount() const { return m_items.size(); }

int AntList::count() const { return itemCount(); }

bool AntList::isEmpty() const { return m_items.isEmpty(); }

AntListItem* AntList::itemAt(int index) const
{
    if (index < 0 || index >= m_items.size())
    {
        return nullptr;
    }
    return m_items.at(index).data();
}

AntListItem* AntList::item(int index) const
{
    return itemAt(index);
}

AntListItem* AntList::itemAt(const QPoint& pos) const
{
    if (!contentRect().contains(pos))
        return nullptr;
    for (const auto& item : m_items)
    {
        if (item && item->isVisible() && item->geometry().contains(pos))
        {
            return item.data();
        }
    }
    return nullptr;
}

QRect AntList::visualItemRect(AntListItem* item) const
{
    if (!item || item->parentWidget() != this)
    {
        return {};
    }
    return item->geometry();
}

int AntList::row(const AntListItem* item) const
{
    if (!item)
    {
        return -1;
    }
    for (int i = 0; i < m_items.size(); ++i)
    {
        if (m_items.at(i).data() == item)
        {
            return i;
        }
    }
    return -1;
}

QList<AntListItem*> AntList::findItems(const QString& text, Qt::MatchFlags flags) const
{
    QList<AntListItem*> result;
    const Qt::CaseSensitivity cs = flags.testFlag(Qt::MatchCaseSensitive) ? Qt::CaseSensitive : Qt::CaseInsensitive;
    const bool contains = flags.testFlag(Qt::MatchContains);
    const bool startsWith = flags.testFlag(Qt::MatchStartsWith);
    const bool endsWith = flags.testFlag(Qt::MatchEndsWith);
    const bool wildcard = flags.testFlag(Qt::MatchWildcard);
    bool regexp = flags.testFlag(Qt::MatchRegularExpression);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    regexp = regexp || flags.testFlag(Qt::MatchRegExp);
#endif
    QRegularExpression regularExpression;
    if (regexp)
    {
        regularExpression = QRegularExpression(text, cs == Qt::CaseSensitive
                                                       ? QRegularExpression::NoPatternOption
                                                       : QRegularExpression::CaseInsensitiveOption);
    }
    else if (wildcard)
    {
        regularExpression = QRegularExpression(QRegularExpression::wildcardToRegularExpression(text),
                                               cs == Qt::CaseSensitive
                                                   ? QRegularExpression::NoPatternOption
                                                   : QRegularExpression::CaseInsensitiveOption);
    }

    for (const auto& item : m_items)
    {
        if (!item)
        {
            continue;
        }

        const QString itemText = item->text();
        bool match = false;
        if (regexp || wildcard)
        {
            match = regularExpression.match(itemText).hasMatch();
        }
        else if (contains)
        {
            match = itemText.contains(text, cs);
        }
        else if (startsWith)
        {
            match = itemText.startsWith(text, cs);
        }
        else if (endsWith)
        {
            match = itemText.endsWith(text, cs);
        }
        else
        {
            match = itemText.compare(text, cs) == 0;
        }

        if (match)
        {
            result.append(item.data());
        }
    }
    return result;
}

void AntList::sortItems(Qt::SortOrder order)
{
    std::stable_sort(m_items.begin(), m_items.end(), [order](const QPointer<AntListItem>& left, const QPointer<AntListItem>& right) {
        const QString leftText = left ? left->text() : QString();
        const QString rightText = right ? right->text() : QString();
        const int cmp = QString::localeAwareCompare(leftText, rightText);
        return order == Qt::AscendingOrder ? cmp < 0 : cmp > 0;
    });
    syncLayout();
    updateGeometry();
    update();
}

AntListItem* AntList::takeItem(int index)
{
    if (index < 0 || index >= m_items.size())
    {
        return nullptr;
    }

    AntListItem* item = m_items.takeAt(index).data();
    if (item)
    {
        detachItem(item);
    }
    syncLayout();
    updateGeometry();
    update();
    return item;
}

void AntList::clearItems()
{
    for (const auto& item : m_items)
    {
        if (item)
        {
            detachItem(item.data());
        }
    }
    m_items.clear();
    m_currentItem = nullptr;
    m_verticalScrollOffset = 0;
    syncLayout();
    updateGeometry();
    update();
}

void AntList::clear()
{
    clearItems();
}

AntListItem* AntList::currentItem() const
{
    return m_currentItem.data();
}

int AntList::currentRow() const
{
    return row(m_currentItem.data());
}

void AntList::setCurrentItem(AntListItem* item)
{
    setCurrentItemInternal(item);
}

void AntList::setCurrentRow(int row)
{
    setCurrentItemInternal(itemAt(row));
}

QAbstractItemView::SelectionMode AntList::selectionMode() const
{
    return m_selectionMode;
}

void AntList::setSelectionMode(QAbstractItemView::SelectionMode mode)
{
    if (m_selectionMode == mode)
    {
        return;
    }
    m_selectionMode = mode;
    if (m_selectionMode == QAbstractItemView::NoSelection)
    {
        if (clearSelectionExcept(nullptr))
        {
            Q_EMIT itemSelectionChanged();
        }
    }
    else if (m_selectionMode == QAbstractItemView::SingleSelection && selectedItems().size() > 1)
    {
        if (clearSelectionExcept(m_currentItem.data()))
        {
            Q_EMIT itemSelectionChanged();
        }
    }
}

QList<AntListItem*> AntList::selectedItems() const
{
    QList<AntListItem*> selected;
    for (const auto& item : m_items)
    {
        if (item && item->isSelected())
        {
            selected.append(item.data());
        }
    }
    return selected;
}

void AntList::setItemSelected(AntListItem* item, bool selected)
{
    if (setItemSelectedInternal(item, selected, selected && m_selectionMode == QAbstractItemView::SingleSelection))
    {
        Q_EMIT itemSelectionChanged();
    }
}

int AntList::verticalScrollOffset() const
{
    return m_verticalScrollOffset;
}

int AntList::maximumScrollOffset() const
{
    const int viewportHeight = qMax(0, contentRect().height());
    return qMax(0, itemsHeight() - viewportHeight);
}

void AntList::setVerticalScrollOffset(int offset)
{
    const int nextOffset = qBound(0, offset, maximumScrollOffset());
    if (m_verticalScrollOffset == nextOffset)
    {
        return;
    }
    m_verticalScrollOffset = nextOffset;
    syncLayout();
    update();
}

void AntList::scrollToItem(AntListItem* item)
{
    const int itemRow = row(item);
    if (itemRow < 0)
    {
        return;
    }

    int itemTop = 0;
    for (int i = 0; i < itemRow; ++i)
    {
        AntListItem* current = itemAt(i);
        if (current && !current->isHidden())
        {
            itemTop += current->sizeHint().height();
        }
    }

    const int itemHeight = item->sizeHint().height();
    const int itemBottom = itemTop + itemHeight;
    const int viewportHeight = qMax(0, contentRect().height());
    int nextOffset = m_verticalScrollOffset;
    if (itemTop < m_verticalScrollOffset)
    {
        nextOffset = itemTop;
    }
    else if (itemBottom > m_verticalScrollOffset + viewportHeight)
    {
        nextOffset = itemBottom - viewportHeight;
    }
    setVerticalScrollOffset(nextOffset);
}

void AntList::setContextMenu(AntMenu* menu)
{
    if (m_contextMenu == menu)
    {
        return;
    }
    m_contextMenu = menu;
    if (m_contextMenu && !m_contextMenu->parent())
    {
        m_contextMenu->setParent(this);
    }
}

AntMenu* AntList::contextMenu() const
{
    return m_contextMenu.data();
}

void AntList::clearContextMenu()
{
    setContextMenu(nullptr);
}

void AntList::setItemContextMenu(AntListItem* item, AntMenu* menu)
{
    if (!item || row(item) < 0)
    {
        return;
    }
    if (!menu)
    {
        clearItemContextMenu(item);
        return;
    }
    if (!menu->parent())
    {
        menu->setParent(this);
    }
    m_itemContextMenus.insert(item, menu);
}

AntMenu* AntList::itemContextMenu(AntListItem* item) const
{
    if (!item)
    {
        return nullptr;
    }
    const auto it = m_itemContextMenus.constFind(item);
    return it == m_itemContextMenus.constEnd() ? nullptr : it.value().data();
}

void AntList::clearItemContextMenu(AntListItem* item)
{
    if (!item)
    {
        return;
    }
    m_itemContextMenus.remove(item);
}

AntListItem* AntList::contextMenuItem() const
{
    return m_contextMenuItem.data();
}

void AntList::adoptItem(AntListItem* item)
{
    if (!item)
    {
        return;
    }
    item->setParent(this);
    installContextMenuFilters(item);
    item->show();
    disconnect(item, &AntListItem::changed, this, nullptr);
    connect(item, &AntListItem::changed, this, [this, item]() {
        handleItemChanged(item);
    });
}

void AntList::detachItem(AntListItem* item)
{
    if (!item)
    {
        return;
    }
    disconnect(item, &AntListItem::changed, this, nullptr);
    uninstallContextMenuFilters(item);
    const bool wasSelected = item->isSelected();
    m_itemContextMenus.remove(item);
    if (m_contextMenuItem == item)
    {
        m_contextMenuItem = nullptr;
    }
    if (m_currentItem == item)
    {
        AntListItem* previous = m_currentItem.data();
        m_currentItem = nullptr;
        Q_EMIT currentItemChanged(nullptr, previous);
        Q_EMIT currentRowChanged(-1);
    }
    if (wasSelected)
    {
        item->setSelected(false);
        Q_EMIT itemSelectionChanged();
    }
    item->clearMask();
    item->setParent(nullptr);
}

void AntList::handleItemChanged(AntListItem* item)
{
    if (!item || row(item) < 0)
    {
        return;
    }
    syncLayout();
    updateGeometry();
    update();
    Q_EMIT itemChanged(item);
}

void AntList::setCurrentItemInternal(AntListItem* item)
{
    if (item && row(item) < 0)
    {
        item = nullptr;
    }
    if (m_currentItem == item)
    {
        if (item && m_selectionMode != QAbstractItemView::NoSelection && !item->isSelected())
        {
            setItemSelected(item, true);
        }
        if (item)
        {
            scrollToItem(item);
        }
        return;
    }

    AntListItem* previous = m_currentItem.data();
    m_currentItem = item;
    bool selectionChanged = false;
    if (m_selectionMode != QAbstractItemView::NoSelection && item)
    {
        selectionChanged = setItemSelectedInternal(item, true, m_selectionMode == QAbstractItemView::SingleSelection);
    }
    Q_EMIT currentItemChanged(item, previous);
    Q_EMIT currentRowChanged(row(item));
    if (selectionChanged)
    {
        Q_EMIT itemSelectionChanged();
    }
    if (item)
    {
        scrollToItem(item);
    }
}

bool AntList::setItemSelectedInternal(AntListItem* item, bool selected, bool clearOthers)
{
    if (!item || row(item) < 0 || m_selectionMode == QAbstractItemView::NoSelection)
    {
        return false;
    }
    if (selected && !(item->flags() & Qt::ItemIsSelectable))
    {
        return false;
    }

    bool changed = false;
    if (selected && clearOthers)
    {
        changed = clearSelectionExcept(item);
    }
    if (item->isSelected() != selected)
    {
        item->setSelected(selected);
        changed = true;
    }
    return changed;
}

bool AntList::clearSelectionExcept(AntListItem* keepItem)
{
    bool changed = false;
    for (const auto& item : m_items)
    {
        if (item && item != keepItem && item->isSelected())
        {
            item->setSelected(false);
            changed = true;
        }
    }
    return changed;
}

AntListItem* AntList::enabledSelectableItem(int startRow, int direction) const
{
    if (m_items.isEmpty() || direction == 0)
    {
        return nullptr;
    }

    int index = qBound(0, startRow, m_items.size() - 1);
    for (int step = 0; step < m_items.size(); ++step)
    {
        AntListItem* candidate = itemAt(index);
        if (candidate && candidate->isVisible() &&
            candidate->isEnabled() &&
            (candidate->flags() & Qt::ItemIsEnabled) &&
            (candidate->flags() & Qt::ItemIsSelectable))
        {
            return candidate;
        }
        index += direction;
        if (index < 0 || index >= m_items.size())
        {
            return nullptr;
        }
    }
    return nullptr;
}

QSize AntList::sizeHint() const
{
    const Metrics m = metrics();
    const int edge = m.padding * 2;
    int height = edge;
    if (m_header)
    {
        height += m.headerHeight;
    }
    for (const auto& item : m_items)
    {
        if (item && !item->isHidden())
        {
            height += item->sizeHint().height();
        }
    }
    if (m_footer)
    {
        height += m.footerHeight;
    }

    return QSize(360, height);
}

QSize AntList::minimumSizeHint() const
{
    return QSize(200, 60);
}

bool AntList::eventFilter(QObject* watched, QEvent* event)
{
    if (event && event->type() == QEvent::Hide && watched == m_contextMenuPopup.data())
    {
        // 弹窗隐藏后由 deleteLater 回收。等到子控件 destroyed 时，列表成员可能已经析构。
        watched->removeEventFilter(this);
        m_contextMenuPopup = nullptr;
        m_contextMenuItem = nullptr;
    }
    else if (event && event->type() == QEvent::ContextMenu)
    {
        AntListItem* item = itemForContextObject(watched);
        if (item)
        {
            auto* contextEvent = static_cast<QContextMenuEvent*>(event);
            QPoint listPos = mapFromGlobal(contextEvent->globalPos());
            if (contextEvent->globalPos().isNull())
            {
                if (auto* widget = qobject_cast<QWidget*>(watched))
                {
                    listPos = widget->mapTo(this, contextEvent->pos());
                }
            }
            if (showContextMenuForPosition(listPos, contextEvent->globalPos()))
            {
                contextEvent->accept();
                return true;
            }
        }
    }
    else if (event && event->type() == QEvent::ChildAdded)
    {
        if (itemForContextObject(watched))
        {
            auto* childEvent = static_cast<QChildEvent*>(event);
            installContextMenuFilters(childEvent->child());
        }
    }

    return QWidget::eventFilter(watched, event);
}

void AntList::contextMenuEvent(QContextMenuEvent* event)
{
    if (event && showContextMenuForPosition(event->pos(), event->globalPos()))
    {
        event->accept();
        return;
    }
    QWidget::contextMenuEvent(event);
}

void AntList::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        AntListItem* clickedItem = itemAt(event->pos());
        if (clickedItem && clickedItem->isEnabled() &&
            (clickedItem->flags() & Qt::ItemIsEnabled))
        {
            if (m_keyboardFocus && m_currentItem)
                m_currentItem->update();
            m_keyboardFocus = false;
            setFocus(Qt::MouseFocusReason);
            const bool wasSelected = clickedItem->isSelected();
            setCurrentItemInternal(clickedItem);

            if (m_selectionMode == QAbstractItemView::MultiSelection ||
                (m_selectionMode == QAbstractItemView::ExtendedSelection && event->modifiers().testFlag(Qt::ControlModifier)))
            {
                setItemSelected(clickedItem, !wasSelected);
            }
            else if (m_selectionMode == QAbstractItemView::ExtendedSelection ||
                     m_selectionMode == QAbstractItemView::ContiguousSelection)
            {
                if (setItemSelectedInternal(clickedItem, true, true))
                {
                    Q_EMIT itemSelectionChanged();
                }
            }

            event->accept();
            if ((clickedItem->flags() & Qt::ItemIsUserCheckable) &&
                event->pos().x() - clickedItem->x() >= listItemPaddingH(this) &&
                event->pos().x() - clickedItem->x() < listItemPaddingH(this) + antTheme->tokens().fontSizeLG)
            {
                QPointer<AntListItem> guard(clickedItem);
                QPointer<AntList> self(this);
                clickedItem->setCheckState(clickedItem->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
                if (!guard || !self)
                    return;
            }
            Q_EMIT itemClicked(clickedItem);
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void AntList::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        AntListItem* clickedItem = itemAt(event->pos());
        if (clickedItem && clickedItem->isEnabled() &&
            (clickedItem->flags() & Qt::ItemIsEnabled))
        {
            setCurrentItemInternal(clickedItem);
            Q_EMIT itemDoubleClicked(clickedItem);
            Q_EMIT itemActivated(clickedItem);
            event->accept();
            return;
        }
    }
    QWidget::mouseDoubleClickEvent(event);
}

void AntList::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    m_keyboardFocus = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason;
    if (m_currentItem)
        m_currentItem->update();
}

void AntList::focusOutEvent(QFocusEvent* event)
{
    m_keyboardFocus = false;
    if (m_currentItem)
        m_currentItem->update();
    QWidget::focusOutEvent(event);
}

void AntList::keyPressEvent(QKeyEvent* event)
{
    const int key = event->key();
    const bool home = key == Qt::Key_Home;
    const bool end = key == Qt::Key_End;
    const bool page = key == Qt::Key_PageDown || key == Qt::Key_PageUp;
    if (!m_items.isEmpty() && (home || end || page || key == Qt::Key_Down || key == Qt::Key_Up))
    {
        event->accept();
        const int direction = home || key == Qt::Key_Down || key == Qt::Key_PageDown ? 1 : -1;
        int start = direction > 0 ? 0 : count() - 1;
        if (m_currentItem && !home && !end)
        {
            start = currentRow() + direction;
            if (page)
            {
                const int distance = qMax(1, contentRect().height() - m_currentItem->height());
                for (; start >= 0 && start < count(); start += direction)
                {
                    const auto* candidate = itemAt(start);
                    if (candidate && !candidate->isHidden() && qAbs(candidate->y() - m_currentItem->y()) >= distance)
                        break;
                }
            }
        }
        AntListItem* next = enabledSelectableItem(start, direction);
        if (!next && page)
            next = enabledSelectableItem(direction > 0 ? count() - 1 : 0, -direction);
        if (next)
        {
            m_keyboardFocus = true;
            if (m_currentItem)
                m_currentItem->update();
            next->update();
            setCurrentItemInternal(next);
        }
        return;
    }
    if (m_currentItem && m_currentItem->isEnabled() && !m_currentItem->isHidden() &&
        (m_currentItem->flags() & Qt::ItemIsEnabled))
    {
        if (key == Qt::Key_Return || key == Qt::Key_Enter)
        {
            event->accept();
            Q_EMIT itemActivated(m_currentItem.data());
            return;
        }
        if (key == Qt::Key_Space)
        {
            event->accept();
            if (event->isAutoRepeat())
                return;
            if (m_currentItem->flags() & Qt::ItemIsUserCheckable)
                m_currentItem->setCheckState(m_currentItem->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
            else
                setItemSelected(m_currentItem, m_selectionMode == QAbstractItemView::SingleSelection || !m_currentItem->isSelected());
            return;
        }
    }
    QWidget::keyPressEvent(event);
}

void AntList::wheelEvent(QWheelEvent* event)
{
    const int maxOffset = maximumScrollOffset();
    if (maxOffset <= 0)
    {
        QWidget::wheelEvent(event);
        return;
    }

    int delta = event->pixelDelta().y();
    if (delta == 0)
    {
        const int angleDelta = event->angleDelta().y();
        if (angleDelta == 0)
        {
            QWidget::wheelEvent(event);
            return;
        }
        const int wheelSteps = angleDelta / 120;
        const int direction = wheelSteps != 0 ? wheelSteps : (angleDelta > 0 ? 1 : -1);
        delta = direction * qMax(24, antTheme->tokens().fontSize * 3);
    }

    setVerticalScrollOffset(m_verticalScrollOffset - delta);
    event->accept();
}

AntMenu* AntList::menuForContextItem(AntListItem* item) const
{
    if (item)
    {
        const auto it = m_itemContextMenus.constFind(item);
        if (it != m_itemContextMenus.constEnd() && it.value())
        {
            return it.value().data();
        }
    }
    return m_contextMenu.data();
}

bool AntList::showContextMenuForPosition(const QPoint& pos, const QPoint& globalPos)
{
    if (m_contextMenuPopup)
    {
        m_contextMenuPopup->close();
    }
    AntListItem* clickedItem = itemAt(pos);
    const QPoint popupPos = globalPos.isNull() ? mapToGlobal(pos) : globalPos;
    m_contextMenuItem = clickedItem;

    if (clickedItem && clickedItem->isEnabled() && (clickedItem->flags() & Qt::ItemIsEnabled))
    {
        setFocus(Qt::MouseFocusReason);
        setCurrentItemInternal(clickedItem);
    }

    Q_EMIT contextMenuRequested(clickedItem, popupPos);

    AntMenu* menu = menuForContextItem(clickedItem);
    if (!menu)
    {
        m_contextMenuItem = nullptr;
        return false;
    }

    Q_EMIT contextMenuAboutToShow(menu, clickedItem);
    if (menu->itemCount() <= 0)
    {
        m_contextMenuItem = nullptr;
        return false;
    }

    auto* popup = new AntListContextMenuPopup(this);
    m_contextMenuPopup = popup;
    popup->installEventFilter(this);
    popup->setSourceMenu(menu);
    popup->popupAt(popupPos);
    return true;
}

AntListItem* AntList::itemForContextObject(QObject* object) const
{
    auto* widget = qobject_cast<QWidget*>(object);
    while (widget && widget != this)
    {
        auto* item = qobject_cast<AntListItem*>(widget);
        if (item && row(item) >= 0)
        {
            return item;
        }
        widget = widget->parentWidget();
    }
    return nullptr;
}

void AntList::installContextMenuFilters(QObject* object)
{
    if (!object)
    {
        return;
    }

    if (auto* widget = qobject_cast<QWidget*>(object))
    {
        widget->removeEventFilter(this);
        widget->installEventFilter(this);
        const auto childWidgets = widget->findChildren<QWidget*>();
        for (QWidget* child : childWidgets)
        {
            if (child)
            {
                child->removeEventFilter(this);
                child->installEventFilter(this);
            }
        }
        return;
    }

    object->removeEventFilter(this);
    object->installEventFilter(this);
}

void AntList::uninstallContextMenuFilters(QObject* object)
{
    if (!object)
    {
        return;
    }

    object->removeEventFilter(this);
    if (auto* widget = qobject_cast<QWidget*>(object))
    {
        const auto childWidgets = widget->findChildren<QWidget*>();
        for (QWidget* child : childWidgets)
        {
            if (child)
            {
                child->removeEventFilter(this);
            }
        }
    }
}

void AntList::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntList::resizeEvent(QResizeEvent* event)
{
    syncLayout();
    QWidget::resizeEvent(event);
}

AntList::Metrics AntList::metrics() const
{
    Metrics m;
    const auto& token = antTheme->tokens();
    m.padding = m_bordered ? token.lineWidth : 0;
    m.footerHeight = tokenLineHeight(token.fontSize) + token.paddingSM * 2;
    m.headerHeight = m.footerHeight + (m_split ? token.lineWidth : 0);
    m.radius = antTheme->tokens().borderRadiusLG;
    return m;
}

QRect AntList::headerRect() const
{
    if (!m_header)
    {
        return {};
    }
    const Metrics m = metrics();
    return QRect(m.padding, m.padding, width() - m.padding * 2, m.headerHeight);
}

QRect AntList::footerRect() const
{
    if (!m_footer)
    {
        return {};
    }
    const Metrics m = metrics();
    return QRect(m.padding, height() - m.footerHeight - m.padding, width() - m.padding * 2, m.footerHeight);
}

QRect AntList::contentRect() const
{
    const Metrics m = metrics();
    int top = m.padding;
    int bottom = height() - m.padding;
    if (m_header)
    {
        top = headerRect().bottom() + 1;
    }
    if (m_footer)
    {
        bottom = footerRect().top();
    }
    return QRect(m.padding, top, qMax(0, width() - m.padding * 2), qMax(0, bottom - top));
}

int AntList::itemsHeight() const
{
    int height = 0;
    for (const auto& item : m_items)
    {
        if (item && !item->isHidden())
        {
            height += item->sizeHint().height();
        }
    }
    return height;
}

void AntList::syncLayout()
{
    if (m_header)
    {
        m_header->setGeometry(headerRect());
        m_header->show();
    }
    if (m_footer)
    {
        m_footer->setGeometry(footerRect());
        m_footer->show();
    }

    const QRect cr = contentRect();
    m_verticalScrollOffset = qBound(0, m_verticalScrollOffset, maximumScrollOffset());
    int y = cr.top() - m_verticalScrollOffset;

    for (const auto& item : m_items)
    {
        if (item)
        {
            if (item->isHidden())
            {
                continue;
            }
            const int h = item->sizeHint().height();
            item->setGeometry(cr.left(), y, cr.width(), h);
            if (!cr.contains(item->geometry()) && !cr.isEmpty())
                item->setMask(cr.translated(-item->pos()));
            else if (!item->mask().isEmpty())
                item->clearMask();
            item->show();
            y += h;
        }
    }
}
