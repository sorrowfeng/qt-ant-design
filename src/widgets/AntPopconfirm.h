#pragma once

#include "core/QtAntDesignExport.h"

#include <QPointer>
#include <QWidget>

#include "core/AntTypes.h"

class AntButton;
class AntPopover;

class QT_ANT_DESIGN_EXPORT AntPopconfirm : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(QString description READ description WRITE setDescription NOTIFY descriptionChanged)
    Q_PROPERTY(QString okText READ okText WRITE setOkText NOTIFY okTextChanged)
    Q_PROPERTY(QString cancelText READ cancelText WRITE setCancelText NOTIFY cancelTextChanged)
    Q_PROPERTY(bool showCancel READ showCancel WRITE setShowCancel NOTIFY showCancelChanged)
    Q_PROPERTY(bool disabled READ isDisabled WRITE setDisabled NOTIFY disabledChanged)
    Q_PROPERTY(Ant::Placement placement READ placement WRITE setPlacement NOTIFY placementChanged)
    Q_PROPERTY(bool embedded READ isEmbedded WRITE setEmbedded NOTIFY embeddedChanged)

public:
    explicit AntPopconfirm(QWidget* parent = nullptr);

    QString title() const;
    void setTitle(const QString& title);

    QString description() const;
    void setDescription(const QString& description);

    QString okText() const;
    void setOkText(const QString& text);

    QString cancelText() const;
    void setCancelText(const QString& text);

    bool showCancel() const;
    void setShowCancel(bool show);

    bool isDisabled() const;
    void setDisabled(bool disabled);

    Ant::Placement placement() const;
    void setPlacement(Ant::Placement placement);

    QWidget* target() const;
    void setTarget(QWidget* target);

    bool isOpen() const;
    void setOpen(bool open);
    // Render the confirmation as a persistent child without taking popup focus.
    bool isEmbedded() const { return m_embedded; }
    void setEmbedded(bool embedded);
    QSize sizeHint() const override;

Q_SIGNALS:
    void titleChanged(const QString& title);
    void descriptionChanged(const QString& description);
    void okTextChanged(const QString& text);
    void cancelTextChanged(const QString& text);
    void showCancelChanged(bool show);
    void disabledChanged(bool disabled);
    void placementChanged(Ant::Placement placement);
    void confirmRequested();
    void cancelRequested();
    void openChanged(bool open);
    void embeddedChanged(bool embedded);

protected:
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void rebuildActionWidget();
    void syncPopoverContent();
    void syncDisabledState(bool disabled);
    void syncPopconfirmPerfCounters() const;

    AntPopover* m_popover = nullptr;
    QPointer<QWidget> m_target;
    QWidget* m_actionContainer = nullptr;
    AntButton* m_cancelButton = nullptr;
    AntButton* m_okButton = nullptr;
    QString m_title;
    QString m_description;
    QString m_okText;
    QString m_cancelText;
    bool m_okTextCustomized = false;
    bool m_cancelTextCustomized = false;
    bool m_showCancel = true;
    bool m_disabled = false;
    bool m_embedded = false;
    QPointer<QGraphicsEffect> m_panelShadow;
    QString m_actionSyncKey;
    QString m_syncedTitle;
    QString m_syncedDescription;
    mutable int m_actionBuildCount = 0;
    mutable int m_actionSyncApplyCount = 0;
    mutable int m_actionSyncSkipCount = 0;
    mutable int m_actionAttachCount = 0;
    mutable int m_contentSyncApplyCount = 0;
    mutable int m_contentSyncSkipCount = 0;
    QString m_lastSyncMode;
};
