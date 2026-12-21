#pragma once

#include "core/QtAntDesignExport.h"

#include <QAction>
#include <QColor>
#include <QList>
#include <QHash>
#include <QPointer>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "core/AntTypes.h"

class QEvent;
class QActionEvent;
class QFocusEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QTimer;
class QVariantAnimation;

struct AntMenuItem
{
    QString key;
    QString label;
    QString iconText;
    Ant::IconType iconType = Ant::IconType::None;
    QString extra;
    QString parentKey;
    int level = 0;
    bool disabled = false;
    bool danger = false;
    bool divider = false;
    bool subMenu = false;
    QPointer<QAction> action;
    QString iconName;
};

class QT_ANT_DESIGN_EXPORT AntMenu : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(Ant::MenuMode mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(Ant::MenuTheme menuTheme READ menuTheme WRITE setMenuTheme NOTIFY menuThemeChanged)
    Q_PROPERTY(bool inlineCollapsed READ isInlineCollapsed WRITE setInlineCollapsed NOTIFY inlineCollapsedChanged)
    Q_PROPERTY(bool selectable READ isSelectable WRITE setSelectable NOTIFY selectableChanged)
    Q_PROPERTY(QString selectedKey READ selectedKey WRITE setSelectedKey NOTIFY selectedKeyChanged)
    Q_PROPERTY(QStringList openKeys READ openKeys WRITE setOpenKeys NOTIFY openKeysChanged)
    Q_PROPERTY(int inlineIndent READ inlineIndent WRITE setInlineIndent NOTIFY inlineIndentChanged)
    Q_PROPERTY(bool expandIconVisible READ isExpandIconVisible WRITE setExpandIconVisible NOTIFY expandIconVisibleChanged)
    Q_PROPERTY(bool bordered READ isBordered WRITE setBordered NOTIFY borderedChanged)

public:
    explicit AntMenu(QWidget* parent = nullptr);
    ~AntMenu() override;

    Ant::MenuMode mode() const;
    void setMode(Ant::MenuMode mode);

    Ant::MenuTheme menuTheme() const;
    void setMenuTheme(Ant::MenuTheme theme);

    // Scoped to the dark menu theme. Invalid colors inherit the normal menu
    // tokens. A transparent background lets a custom sider show through.
    struct DarkItemColors
    {
        QColor background;
        QColor text;
        QColor hoverBackground;
        QColor selectedBackground;
    };
    const DarkItemColors& darkItemColors() const { return m_darkItemColors; }
    void setDarkItemColors(const DarkItemColors& colors);

    bool isInlineCollapsed() const;
    void setInlineCollapsed(bool collapsed);

    bool isSelectable() const;
    void setSelectable(bool selectable);

    bool isCompact() const;
    void setCompact(bool compact);

    QString selectedKey() const;
    void setSelectedKey(const QString& key);

    QStringList openKeys() const;
    void setOpenKeys(const QStringList& keys);

    int inlineIndent() const;
    void setInlineIndent(int indent);
    bool isExpandIconVisible() const { return m_expandIconVisible; }
    void setExpandIconVisible(bool visible);
    bool isBordered() const { return m_bordered; }
    void setBordered(bool bordered);

    void setItems(const QVector<AntMenuItem>& items);
    void addItem(const QString& key,
                 const QString& label,
                 const QString& iconText = QString(),
                 const QString& extra = QString(),
                 bool disabled = false,
                 bool danger = false);
    void addItem(const QString& key,
                 const QString& label,
                 Ant::IconType iconType,
                 const QString& extra = QString(),
                 bool disabled = false,
                 bool danger = false);
    void addSubMenu(const QString& key,
                    const QString& label,
                    const QString& iconText = QString(),
                    bool disabled = false);
    void addSubMenu(const QString& key,
                    const QString& label,
                    Ant::IconType iconType,
                    bool disabled = false);
    void addSubItem(const QString& parentKey,
                    const QString& key,
                    const QString& label,
                    const QString& iconText = QString(),
                    const QString& extra = QString(),
                    bool disabled = false,
                    bool danger = false);
    void addSubItem(const QString& parentKey,
                    const QString& key,
                    const QString& label,
                    Ant::IconType iconType,
                    const QString& extra = QString(),
                    bool disabled = false,
                    bool danger = false);
    void addDivider();
    void clearItems();
    int itemCount() const;
    AntMenuItem itemAt(int index) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void modeChanged(Ant::MenuMode mode);
    void menuThemeChanged(Ant::MenuTheme theme);
    void inlineCollapsedChanged(bool collapsed);
    void selectableChanged(bool selectable);
    void selectedKeyChanged(const QString& key);
    void openKeysChanged(const QStringList& keys);
    void inlineIndentChanged(int indent);
    void expandIconVisibleChanged(bool visible);
    void borderedChanged(bool bordered);
    void actionItemsChanged();
    void itemClicked(const QString& key);
    void itemSelected(const QString& key);

protected:
    void actionEvent(QActionEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    friend class AntDropdown;
    class SubMenuPopup;

    struct VisibleItem
    {
        int index = -1;
        QRect rect;
    };

    QList<VisibleItem> visibleItems() const;
    QRect itemRect(int itemIndex) const;
    int itemAt(const QPoint& pos) const;
    void setKeyboardIndex(int index);
    int navigationStartRow() const;
    int nextSelectableVisibleIndex(int from, int direction) const;
    int indexForKey(const QString& key) const;
    bool isOpen(const QString& key) const;
    bool isPopupMode() const;
    bool isItemSelected(const AntMenuItem& item) const;
    bool isSubMenuVisible(const QString& key) const;
    qreal subMenuProgress(const QString& key) const;
    bool selectionAffectsItem(const AntMenuItem& item, const QString& oldKey, const QString& newKey) const;
    QRect itemDirtyRect(int itemIndex) const;
    void updateItemStateRegion(int oldIndex, int newIndex);
    void updateSelectionRegion(const QString& oldKey, const QString& newKey);
    void invalidateVisibleItems();
    void syncMenuPerfCounters() const;
    void insertActionItem(QAction* action, QAction* before);
    void removeActionItem(QAction* action);
    void updateActionItem(QAction* action);
    AntMenuItem itemFromAction(QAction* action) const;
    QString keyForAction(QAction* action) const;
    void toggleOpen(const QString& key);
    void animateSubMenu(const QString& key, bool open);
    void stopSubMenuAnimation(const QString& key);
    void activateItem(int itemIndex);
    void ensureSubMenuPopup();
    void showSubMenuPopup(int itemIndex);
    void hideSubMenuPopup();
    void scheduleSubMenuClose();
    void cancelSubMenuClose();
    void handlePopupItemClicked(const QString& key);
    void handleSubMenuPopupHidden();
    QRect popupGeometryForItem(int itemIndex, const QSize& popupSize) const;
    int itemHeight() const;
    int horizontalItemWidth(const AntMenuItem& item) const;
    QRect itemContentRect(const QRect& rect, const AntMenuItem& item) const;
    QColor itemTextColor(const AntMenuItem& item, bool selected, bool hovered) const;
    QColor itemBackgroundColor(const AntMenuItem& item, bool selected, bool hovered, bool pressed) const;
    void drawItem(QPainter& painter, const AntMenuItem& item, const QRect& rect, bool selected, bool hovered, bool pressed) const;
    void updateMenuGeometry();

    QVector<AntMenuItem> m_items;
    QHash<QAction*, AntMenuItem> m_actionOverrides;
    bool m_replacingItems = false;
    Ant::MenuMode m_mode = Ant::MenuMode::Vertical;
    Ant::MenuTheme m_menuTheme = Ant::MenuTheme::Light;
    DarkItemColors m_darkItemColors;
    bool m_inlineCollapsed = false;
    bool m_selectable = true;
    bool m_compact = false;
    bool m_expandIconVisible = true;
    bool m_bordered = true;
    QString m_selectedKey;
    QStringList m_openKeys;
    QHash<QString, qreal> m_subMenuProgress;
    QHash<QString, QVariantAnimation*> m_subMenuAnimations;
    SubMenuPopup* m_subMenuPopup = nullptr;
    QTimer* m_subMenuCloseTimer = nullptr;
    QString m_popupParentKey;
    int m_inlineIndent = 24;
    int m_hoveredIndex = -1;
    int m_keyboardIndex = -1;
    int m_pressedIndex = -1;
    quint64 m_visibleItemsRevision = 1;
    mutable bool m_visibleItemsCacheValid = false;
    mutable quint64 m_visibleItemsCacheRevision = 0;
    mutable QSize m_visibleItemsCacheSize;
    mutable QList<VisibleItem> m_cachedVisibleItems;
    mutable int m_visibleItemsCacheHitCount = 0;
    mutable int m_visibleItemsBuildCount = 0;
    int m_scopedItemUpdateCount = 0;
};
