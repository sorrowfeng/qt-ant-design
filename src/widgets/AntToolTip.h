#pragma once

#include "core/QtAntDesignExport.h"

#include <QColor>
#include <QFont>
#include <QMetaObject>
#include <QPolygonF>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QString>
#include <QWidget>

#include "core/AntTypes.h"

class AntToolTipStyle;
class QEnterEvent;
class QEvent;
class QFocusEvent;
class QMouseEvent;
class QPaintEvent;
class QTimer;

class QT_ANT_DESIGN_EXPORT AntToolTip : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(Ant::Placement placement READ placement WRITE setPlacement NOTIFY placementChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)
    Q_PROPERTY(bool arrowVisible READ arrowVisible WRITE setArrowVisible NOTIFY arrowVisibleChanged)
    Q_PROPERTY(int closeDelay READ closeDelay WRITE setCloseDelay NOTIFY closeDelayChanged)
    Q_PROPERTY(int openDelay READ openDelay WRITE setOpenDelay NOTIFY openDelayChanged)

public:
    explicit AntToolTip(QWidget* parent = nullptr);
    ~AntToolTip() override;

    QString title() const;
    void setTitle(const QString& title);

    Ant::Placement placement() const;
    void setPlacement(Ant::Placement placement);
    Ant::Placement renderPlacement() const;

    QColor color() const;
    void setColor(const QColor& color);

    bool arrowVisible() const;
    void setArrowVisible(bool visible);

    int closeDelay() const { return m_closeDelay; }
    void setCloseDelay(int delayMs);
    int openDelay() const;
    void setOpenDelay(int delayMs);

    QWidget* target() const;
    void setTarget(QWidget* target);

    void showTooltip();
    void hideTooltip();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void titleChanged(const QString& title);
    void placementChanged(Ant::Placement placement);
    void colorChanged(const QColor& color);
    void arrowVisibleChanged(bool visible);
    void closeDelayChanged(int delayMs);
    void openDelayChanged(int delayMs);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    friend class AntToolTipStyle;

    struct Metrics
    {
        int paddingX = 8;
        int paddingY = 6;
        int shadow = 14;
        int arrowSize = 8;
        int gap = 4;
        int maxWidth = 250;
    };

    struct ToolTipLayoutCache
    {
        bool valid = false;
        QSize widgetSize;
        QFont font;
        Ant::ThemeMode themeMode = Ant::ThemeMode::Default;
        int tokenFontSize = 0;
        int tokenBorderRadius = 0;
        QString title;
        QColor customColor;
        bool arrowVisible = true;
        Ant::Placement renderPlacement = Ant::Placement::Top;
        Metrics metrics;
        QSize sizeHint;
        QSize minimumSizeHint;
        QRect bubbleRect;
        QRect textRect;
        QPolygonF arrowPolygon;
        QColor bubbleColor;
        QColor textColor;
    };

    Metrics metrics() const;
    const ToolTipLayoutCache& tooltipLayout() const;
    void invalidateToolTipLayout() const;
    void invalidateToolTipPosition();
    QRect bubbleRect() const;
    QPolygonF arrowPolygon() const;
    QColor bubbleColor() const;
    QColor textColor() const;
    Ant::Placement resolvedPlacement(const QRect& targetRect, const QRect& screenRect, const QSize& tooltipSize) const;
    QPoint tooltipTopLeft(const QRect& targetRect, const QSize& tooltipSize, Ant::Placement placement) const;
    void updatePosition();
    void requestToolTipUpdate(const QRect& region, const QString& mode);
    void maybeStartOpenTimer();
    void syncToolTipPerfCounters() const;
    void installTarget(QWidget* target);
    void uninstallTarget();

    QString m_title;
    Ant::Placement m_placement = Ant::Placement::Top;
    Ant::Placement m_renderPlacement = Ant::Placement::Top;
    QColor m_color;
    bool m_arrowVisible = true;
    int m_openDelay = 100;
    int m_closeDelay = 100;
    bool m_pointerOver = false;
    bool m_keyboardFocus = false;
    QTimer* m_closeTimer = nullptr;
    QPointer<QWidget> m_host;
    QPointer<QWidget> m_target;
    QTimer* m_openTimer = nullptr;
    QMetaObject::Connection m_targetDestroyedConnection;
    mutable ToolTipLayoutCache m_layoutCache;
    QRect m_lastTargetRect;
    QRect m_lastScreenRect;
    QSize m_lastTooltipSize;
    QPoint m_lastTooltipTopLeft;
    Ant::Placement m_lastPositionPlacement = Ant::Placement::Top;
    bool m_positionCacheValid = false;
    mutable int m_layoutBuildCount = 0;
    mutable int m_layoutCacheHitCount = 0;
    int m_positionApplyCount = 0;
    int m_positionSkipCount = 0;
    int m_openTimerStartCount = 0;
    int m_openTimerSkipCount = 0;
    int m_regionUpdateCount = 0;
    QString m_lastUpdateMode;
};
