#pragma once

#include "core/AntAnchorWatch.h"
#include "core/QtAntDesignExport.h"

#include <QColor>
#include <QElapsedTimer>
#include <QEvent>
#include <QList>
#include <QPixmap>
#include <QRectF>
#include <QWidget>

#include "core/AntSpinner.h"
#include "core/AntTypes.h"

class QEnterEvent;
class QEvent;
class QHideEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QShowEvent;
class QTimer;

class QT_ANT_DESIGN_EXPORT AntNotification : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(QString description READ description WRITE setDescription NOTIFY descriptionChanged)
    Q_PROPERTY(Ant::MessageType notificationType READ notificationType WRITE setNotificationType NOTIFY notificationTypeChanged)
    Q_PROPERTY(Ant::Placement placement READ placement WRITE setPlacement NOTIFY placementChanged)
    Q_PROPERTY(int duration READ duration WRITE setDuration NOTIFY durationChanged)
    Q_PROPERTY(bool pauseOnHover READ pauseOnHover WRITE setPauseOnHover NOTIFY pauseOnHoverChanged)
    Q_PROPERTY(bool showProgress READ showProgress WRITE setShowProgress NOTIFY showProgressChanged)
    Q_PROPERTY(ProgressMode progressMode READ progressMode WRITE setProgressMode NOTIFY progressModeChanged)
    Q_PROPERTY(int progress READ progress WRITE setProgress NOTIFY progressChanged)
    Q_PROPERTY(bool closable READ isClosable WRITE setClosable NOTIFY closableChanged)
    Q_PROPERTY(bool iconVisible READ iconVisible WRITE setIconVisible NOTIFY iconVisibleChanged)

public:
    enum class DisplayMode { Popup, Embedded };
    Q_ENUM(DisplayMode)

    enum class ProgressMode
    {
        Countdown,
        Manual,
    };
    Q_ENUM(ProgressMode)

    explicit AntNotification(QWidget* parent = nullptr);
    explicit AntNotification(DisplayMode mode, QWidget* parent = nullptr);
    ~AntNotification() override;
    DisplayMode displayMode() const { return m_displayMode; }

    static AntNotification* open(const QString& title,
                                 const QString& description,
                                 QWidget* anchor = nullptr,
                                 int durationMs = 4500,
                                 Ant::Placement placement = Ant::Placement::TopRight);
    static AntNotification* open(const QString& title,
                                 const QString& description,
                                 Ant::MessageType type,
                                 QWidget* anchor = nullptr,
                                 int durationMs = 4500,
                                 Ant::Placement placement = Ant::Placement::TopRight);
    static AntNotification* info(const QString& title,
                                 const QString& description,
                                 QWidget* anchor = nullptr,
                                 int durationMs = 4500,
                                 Ant::Placement placement = Ant::Placement::TopRight);
    static AntNotification* success(const QString& title,
                                    const QString& description,
                                    QWidget* anchor = nullptr,
                                    int durationMs = 4500,
                                    Ant::Placement placement = Ant::Placement::TopRight);
    static AntNotification* warning(const QString& title,
                                    const QString& description,
                                    QWidget* anchor = nullptr,
                                    int durationMs = 4500,
                                    Ant::Placement placement = Ant::Placement::TopRight);
    static AntNotification* error(const QString& title,
                                  const QString& description,
                                  QWidget* anchor = nullptr,
                                  int durationMs = 4500,
                                  Ant::Placement placement = Ant::Placement::TopRight);
    static AntNotification* progress(const QString& title,
                                     const QString& description,
                                     int progress,
                                     QWidget* anchor = nullptr,
                                     Ant::Placement placement = Ant::Placement::TopRight);
    static void closeAll();

    QString title() const;
    void setTitle(const QString& title);

    QString description() const;
    void setDescription(const QString& description);

    Ant::MessageType notificationType() const;
    void setNotificationType(Ant::MessageType type);

    Ant::Placement placement() const;
    void setPlacement(Ant::Placement placement);

    int duration() const;
    void setDuration(int durationMs);

    bool pauseOnHover() const;
    void setPauseOnHover(bool pause);

    bool showProgress() const;
    void setShowProgress(bool show);

    ProgressMode progressMode() const;
    void setProgressMode(ProgressMode mode);

    int progress() const;
    void setProgress(int progress);

    bool isClosable() const;
    void setClosable(bool closable);

    bool iconVisible() const;
    void setIconVisible(bool visible);

    qreal progressRatio() const;
    int spinnerAngle() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;

Q_SIGNALS:
    void titleChanged(const QString& title);
    void descriptionChanged(const QString& description);
    void notificationTypeChanged(Ant::MessageType type);
    void placementChanged(Ant::Placement placement);
    void durationChanged(int durationMs);
    void pauseOnHoverChanged(bool pause);
    void showProgressChanged(bool show);
    void progressModeChanged(AntNotification::ProgressMode mode);
    void progressChanged(int progress);
    void closableChanged(bool closable);
    void iconVisibleChanged(bool visible);
    void clicked();
    void closed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void enterEvent(AntEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    friend class AntNotificationStyle;

    struct NotificationLayout
    {
        bool valid = false;
        int availableWidth = 0;
        QSize widgetSize;
        QString title;
        QString description;
        Ant::MessageType notificationType = Ant::MessageType::Info;
        Ant::ThemeMode themeMode = Ant::ThemeMode::Default;
        QString fontKey;
        bool closable = true;
        bool iconVisible = true;
        bool showProgress = false;
        ProgressMode progressMode = ProgressMode::Countdown;
        int duration = 0;
        QSize sizeHint;
        QSize minimumSizeHint;
        QRectF cardRect;
        QRectF iconRect;
        QRectF closeRect;
        QRectF titleRect;
        QRectF descriptionRect;
        QRectF progressTrackRect;
        QColor accentColor;
        int radius = 8;
    };

    static QList<AntNotification*>& activeNotifications();
    static void relayoutNotifications(QWidget* anchor = nullptr);
    static AntNotification* create(const QString& title,
                                   const QString& description,
                                   Ant::MessageType type,
                                   bool iconVisible,
                                   QWidget* anchor,
                                   int durationMs,
                                   Ant::Placement placement);

    QRectF noticeRect() const;
    QRectF closeButtonRect() const;
    QColor accentColor() const;
    const NotificationLayout& notificationLayout(int widthHint = -1) const;
    void invalidateNotificationLayout() const;
    QPixmap cachedShadowPixmap() const;
    void clearShadowCache() const;
    void applyNotificationSizeHint();
    void requestNotificationUpdate(const QRect& region,
                                   const QString& mode,
                                   bool progressScoped = false,
                                   bool spinnerScoped = false,
                                   bool closeScoped = false);
    void syncNotificationPerfCounters() const;
    void drawLoadingIcon(QPainter& painter, const QRectF& rect) const;
    void startCloseTimer();
    void dismiss();
    void pauseCloseTimer();
    void resumeCloseTimer();
    void updateSpinnerState();
    void installAnchorWatcher(QWidget* anchor);
    void uninstallAnchorWatcher();
    bool anchorReady() const;
    void handleAnchorChanged(QEvent::Type type);

    const DisplayMode m_displayMode;
    QString m_title;
    QString m_description;
    Ant::MessageType m_notificationType = Ant::MessageType::Info;
    Ant::Placement m_placement = Ant::Placement::TopRight;
    int m_duration = 4500;
    int m_remainingMs = 4500;
    bool m_pauseOnHover = true;
    bool m_showProgress = false;
    ProgressMode m_progressMode = ProgressMode::Countdown;
    int m_progress = 0;
    bool m_closable = true;
    bool m_iconVisible = true;
    bool m_hovered = false;
    bool m_closeHovered = false;
    bool m_closePressed = false;
    bool m_cardPressed = false;
    AntAnchorWatch m_anchorWatch;
    QTimer* m_closeTimer = nullptr;
    QTimer* m_progressTimer = nullptr;
    AntSpinner m_spinner;
    QElapsedTimer m_countdown;
    mutable NotificationLayout m_layoutCache;
    mutable QPixmap m_shadowPixmapCache;
    mutable QString m_shadowPixmapCacheKey;
    mutable int m_layoutBuildCount = 0;
    mutable int m_layoutCacheHitCount = 0;
    mutable int m_shadowBuildCount = 0;
    mutable int m_shadowCacheHitCount = 0;
    mutable int m_sizeApplyCount = 0;
    mutable int m_sizeSkipCount = 0;
    int m_regionUpdateCount = 0;
    int m_progressRegionUpdateCount = 0;
    int m_spinnerRegionUpdateCount = 0;
    int m_closeRegionUpdateCount = 0;
    int m_relayoutMoveCount = 0;
    int m_relayoutSkipCount = 0;
    QString m_lastUpdateMode;
};
