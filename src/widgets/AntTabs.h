#pragma once

#include "core/QtAntDesignExport.h"

#include <QRectF>
#include <QPainterPath>
#include <QVector>
#include <QWidget>

#include "core/AntTypes.h"

class AntDropdown;
class QEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPropertyAnimation;
class QResizeEvent;
class QStackedWidget;
class QLayout;

struct AntTabItem
{
    QString key;
    QString label;
    QString iconText;
    QWidget* page = nullptr;
    bool disabled = false;
    bool closable = true;
};

class QT_ANT_DESIGN_EXPORT AntTabs : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString activeKey READ activeKey WRITE setActiveKey NOTIFY activeKeyChanged)
    Q_PROPERTY(Ant::TabsType tabsType READ tabsType WRITE setTabsType NOTIFY tabsTypeChanged)
    Q_PROPERTY(Ant::Size size READ size WRITE setSize NOTIFY sizeChanged)
    Q_PROPERTY(Ant::Size tabsSize READ tabsSize WRITE setTabsSize NOTIFY tabsSizeChanged)
    Q_PROPERTY(Ant::TabsPlacement tabPlacement READ tabPlacement WRITE setTabPlacement NOTIFY tabPlacementChanged)
    Q_PROPERTY(bool centered READ isCentered WRITE setCentered NOTIFY centeredChanged)
    Q_PROPERTY(bool animated READ isAnimated WRITE setAnimated NOTIFY animatedChanged)
    Q_PROPERTY(bool hideAdd READ isHideAdd WRITE setHideAdd NOTIFY hideAddChanged)
    Q_PROPERTY(int tabBarGutter READ tabBarGutter WRITE setTabBarGutter NOTIFY tabBarGutterChanged)
    Q_PROPERTY(QRectF indicatorRect READ indicatorRect WRITE setIndicatorRect)

public:
    explicit AntTabs(QWidget* parent = nullptr);

    QString activeKey() const;
    void setActiveKey(const QString& key);

    Ant::TabsType tabsType() const;
    void setTabsType(Ant::TabsType type);

    Ant::Size size() const;
    void setSize(Ant::Size size);
    // Legacy alias - prefer size()/setSize().
    Ant::Size tabsSize() const { return size(); }
    void setTabsSize(Ant::Size size) { setSize(size); }

    Ant::TabsPlacement tabPlacement() const;
    void setTabPlacement(Ant::TabsPlacement placement);

    bool isCentered() const;
    void setCentered(bool centered);

    bool isAnimated() const;
    void setAnimated(bool animated);

    bool isHideAdd() const;
    void setHideAdd(bool hide);

    int tabBarGutter() const;
    void setTabBarGutter(int gutter);
    QRectF indicatorRect() const;
    void setIndicatorRect(const QRectF& rect);

    int addTab(QWidget* page,
               const QString& key,
               const QString& label,
               const QString& iconText = QString(),
               bool disabled = false,
               bool closable = true);
    static void useTabContentLayout(QWidget* page);
    static void useTabContentLayout(QLayout* layout);
    void removeTab(const QString& key);
    void clearTabs();
    void setTabText(const QString& key, const QString& label);
    void setTabEnabled(const QString& key, bool enabled);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void activeKeyChanged(const QString& key);
    void tabsTypeChanged(Ant::TabsType type);
    void sizeChanged(Ant::Size size);
    void tabsSizeChanged(Ant::Size size);
    void tabPlacementChanged(Ant::TabsPlacement placement);
    void centeredChanged(bool centered);
    void animatedChanged(bool animated);
    void hideAddChanged(bool hide);
    void tabBarGutterChanged(int gutter);
    void currentChanged(int index);
    void tabClicked(const QString& key);
    void tabCloseRequested(const QString& key);
    void tabAddRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void activateTab(int index);
    void closeTab(int index);
    void ensureVisible(int index);
    void syncOverflow();
    int indexOfKey(const QString& key) const;
    int activeIndex() const;
    int fallbackEnabledIndex(int fromIndex) const;
    struct TabLayoutItem
    {
        QRect tabRect;
        QRect iconRect;
        QRect textRect;
        QRect closeRect;
        QPainterPath cardPath;
    };
    QRect tabBarRect() const;
    QRect pageRect() const;
    QVector<TabLayoutItem> tabLayouts() const;
    QRect addButtonRect() const;
    QRect closeRect(const QRect& tabRect) const;
    int tabAt(const QPoint& pos) const;
    int closeAt(const QPoint& pos) const;
    bool isHorizontal() const;
    int tabBarExtent() const;
    int tabPaddingX() const;
    int tabFontSize() const;
    int tabLength(const AntTabItem& item) const;
    QColor tabTextColor(const AntTabItem& item, bool active, bool hovered) const;
    QColor tabBackgroundColor(bool active, bool hovered) const;
    QRectF targetIndicatorRect(int index) const;
    void invalidateTabLayoutCache();
    QRect tabDirtyRect(int index) const;
    QRect indicatorDirtyRect(const QRectF& indicator) const;
    void updateHoverRegion(int oldTab, int newTab, int oldClose, int newClose, bool addChanged);
    void updateTabStateRegion(int oldIndex, int newIndex);
    void syncIndicatorRect();
    void animateIndicator(const QRectF& from, const QRectF& to);
    void setActiveIndex(int index);
    void updateStackGeometry();
    void syncTabsPerfCounters() const;
    void drawTab(QPainter& painter, const AntTabItem& item, const TabLayoutItem& layout, bool active, bool hovered) const;
    void drawAddButton(QPainter& painter, const QRect& rect) const;

    QVector<AntTabItem> m_tabs;
    QStackedWidget* m_stack = nullptr;
    QPropertyAnimation* m_indicatorAnimation = nullptr;
    QString m_activeKey;
    QString m_focusedKey;
    QString m_pressedKey;
    bool m_closePressed = false;
    bool m_addPressed = false;
    QWidget* m_more = nullptr;
    AntDropdown* m_overflow = nullptr;
    mutable QRect m_tabViewport;
    mutable QRect m_moreRect;
    mutable int m_scrollOffset = 0;
    mutable int m_maxScroll = 0;
    Ant::TabsType m_tabsType = Ant::TabsType::Line;
    Ant::Size m_size = Ant::Size::Middle;
    Ant::TabsPlacement m_tabPlacement = Ant::TabsPlacement::Top;
    bool m_centered = false;
    bool m_animated = true;
    bool m_hideAdd = false;
    int m_tabBarGutter = 32;
    int m_hoveredIndex = -1;
    int m_hoveredCloseIndex = -1;
    bool m_addHovered = false;
    QRectF m_indicatorRect;
    bool m_indicatorReady = false;
    quint64 m_tabLayoutRevision = 1;
    mutable bool m_tabLayoutCacheValid = false;
    mutable quint64 m_tabLayoutCacheRevision = 0;
    mutable QSize m_tabLayoutCacheSize;
    mutable QVector<TabLayoutItem> m_cachedTabLayouts;
    mutable QRect m_cachedAddButtonRect;
    mutable int m_tabLayoutCacheHitCount = 0;
    mutable int m_tabLayoutBuildCount = 0;
    int m_scopedUpdateCount = 0;
};
