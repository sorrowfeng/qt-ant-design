#pragma once

#include "core/QtAntDesignExport.h"

#include <QPointer>
#include <QRect>
#include <QSize>
#include <QWidget>

#include "core/AntTypes.h"

class AntButton;
class AntIcon;
namespace AntFeedbackOverlay { class Backdrop; }
class QAbstractButton;
class QColor;
class QEvent;
class QKeyEvent;
class QLabel;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QShowEvent;
class QVariantAnimation;
class QGraphicsOpacityEffect;

class QT_ANT_DESIGN_EXPORT AntModal : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(QString content READ content WRITE setContent NOTIFY contentChanged)
    Q_PROPERTY(bool open READ isOpen WRITE setOpen NOTIFY openChanged)
    Q_PROPERTY(bool closable READ isClosable WRITE setClosable NOTIFY closableChanged)
    Q_PROPERTY(bool keyboard READ keyboard WRITE setKeyboard NOTIFY keyboardChanged)
    Q_PROPERTY(bool maskClosable READ isMaskClosable WRITE setMaskClosable NOTIFY maskClosableChanged)
    Q_PROPERTY(Ant::MaskConfig mask READ mask WRITE setMask NOTIFY maskChanged)
    Q_PROPERTY(bool centered READ isCentered WRITE setCentered NOTIFY centeredChanged)
    Q_PROPERTY(int dialogWidth READ dialogWidth WRITE setDialogWidth NOTIFY dialogWidthChanged)
    Q_PROPERTY(QString okText READ okText WRITE setOkText NOTIFY okTextChanged)
    Q_PROPERTY(QString cancelText READ cancelText WRITE setCancelText NOTIFY cancelTextChanged)
    Q_PROPERTY(bool showCancel READ showCancel WRITE setShowCancel NOTIFY showCancelChanged)

public:
    enum class DisplayMode { Overlay, Embedded };
    Q_ENUM(DisplayMode)

    explicit AntModal(QWidget* parent = nullptr);
    explicit AntModal(DisplayMode mode, QWidget* parent = nullptr);
    ~AntModal() override;
    DisplayMode displayMode() const { return m_displayMode; }

    // Command-style static API
    static AntModal* info(const QString& title, const QString& content, QWidget* parent = nullptr);
    static AntModal* success(const QString& title, const QString& content, QWidget* parent = nullptr);
    static AntModal* warning(const QString& title, const QString& content, QWidget* parent = nullptr);
    static AntModal* error(const QString& title, const QString& content, QWidget* parent = nullptr);
    static AntModal* confirm(const QString& title, const QString& content, QWidget* parent = nullptr);

    bool keyboard() const { return m_keyboard; }
    void setKeyboard(bool enabled);
    QString title() const;
    void setTitle(const QString& title);

    QString content() const;
    void setContent(const QString& content);

    bool isOpen() const;
    void setOpen(bool open);

    bool isClosable() const;
    void setClosable(bool closable);

    bool isMaskClosable() const;
    void setMaskClosable(bool closable);

    Ant::MaskConfig mask() const;
    void setMask(const Ant::MaskConfig& mask);

    bool isCentered() const;
    void setCentered(bool centered);

    int dialogWidth() const;
    void setDialogWidth(int width);

    QString okText() const;
    void setOkText(const QString& text);

    QString cancelText() const;
    void setCancelText(const QString& text);

    bool showCancel() const;
    void setShowCancel(bool show);

    Ant::IconType commandIconType() const;
    void setCommandIconType(Ant::IconType iconType);

    QWidget* contentWidget() const;
    void setContentWidget(QWidget* widget);

    QWidget* footerWidget() const;
    void setFooterWidget(QWidget* widget);

    // Animation progress: 0 = fully closed (transparent mask, dialog scaled
    // down), 1 = fully open. Read by AntModalStyle when painting the mask.
    qreal animationProgress() const;

Q_SIGNALS:
    void titleChanged(const QString& title);
    void contentChanged(const QString& content);
    void openChanged(bool open);
    void closableChanged(bool closable);
    void keyboardChanged(bool enabled);
    void maskClosableChanged(bool closable);
    void maskChanged(const Ant::MaskConfig& mask);
    void centeredChanged(bool centered);
    void dialogWidthChanged(int width);
    void okTextChanged(const QString& text);
    void cancelTextChanged(const QString& text);
    void showCancelChanged(bool show);
    void confirmed();
    void canceled();

protected:
    bool focusNextPrevChild(bool next) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    struct DialogGeometryCache
    {
        bool valid = false;
        QSize overlaySize;
        int dialogWidth = 0;
        bool centered = true;
        QRect geometry;
        QSize size;
        int targetWidth = 0;
    };

    friend class AntModalStyle;
    void refreshBackdrop();
    void ensureHostWidget();
    void releaseHostWidget();
    void syncBody();
    void syncFooter();
    void syncTheme();
    void updateOverlayGeometry();
    void updateDialogGeometry();
    const DialogGeometryCache& dialogGeometryCache();
    void invalidateDialogGeometry() const;
    void requestModalUpdate(const QRect& region, const QString& mode, bool maskScoped = false);
    void syncModalPerfCounters() const;
    void applyAnimationProgress();
    void startOpenAnimation();
    void startCloseAnimation();
    void closeByCancel();
    QColor commandIconColor() const;

    const DisplayMode m_displayMode;
    QString m_title;
    QString m_content;
    bool m_open = false;
    bool m_closable = true;
    bool m_keyboard = true;
    QPointer<QWidget> m_previousFocus;
    AntFeedbackOverlay::Backdrop* m_backdrop = nullptr;
    bool m_maskPressed = false;
    bool m_maskClosable = true;
    Ant::MaskConfig m_mask;
    bool m_centered = true;
    int m_dialogWidth = 520;
    QString m_okText;
    QString m_cancelText;
    bool m_okTextCustomized = false;
    bool m_cancelTextCustomized = false;
    bool m_showCancel = true;
    Ant::IconType m_commandIconType = Ant::IconType::None;
    QPointer<QWidget> m_hostWidget;
    QWidget* m_dialog = nullptr;
    QWidget* m_headerWidget = nullptr;
    QWidget* m_bodyWidget = nullptr;
    QWidget* m_footerWidgetHost = nullptr;
    QWidget* m_customContentWidget = nullptr;
    QWidget* m_customFooterWidget = nullptr;
    QWidget* m_defaultFooterWidget = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_contentLabel = nullptr;
    AntIcon* m_commandIcon = nullptr;
    QAbstractButton* m_closeButton = nullptr;
    AntButton* m_cancelButton = nullptr;
    AntButton* m_okButton = nullptr;

    QVariantAnimation* m_animation = nullptr;
    QGraphicsOpacityEffect* m_dialogOpacity = nullptr;
    qreal m_animProgress = 0.0;
    mutable DialogGeometryCache m_dialogGeometryCache;
    mutable int m_dialogGeometryBuildCount = 0;
    mutable int m_dialogGeometryCacheHitCount = 0;
    int m_overlayGeometryApplyCount = 0;
    int m_overlayGeometrySkipCount = 0;
    int m_dialogGeometryApplyCount = 0;
    int m_dialogGeometrySkipCount = 0;
    int m_themeApplyCount = 0;
    int m_themeSkipCount = 0;
    int m_bodySyncApplyCount = 0;
    int m_bodySyncSkipCount = 0;
    int m_footerSyncApplyCount = 0;
    int m_footerSyncSkipCount = 0;
    int m_maskRegionUpdateCount = 0;
    QString m_themeKey;
    QString m_bodyKey;
    QString m_footerKey;
    QString m_lastUpdateMode;
};
