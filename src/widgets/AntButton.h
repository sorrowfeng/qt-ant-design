#pragma once

#include "core/QtAntDesignExport.h"

#include <QPointer>
#include <QPushButton>
#include <QVariantAnimation>

#include "core/AntSpinner.h"
#include "core/AntTypes.h"

class AntFocusRing;
class QHideEvent;
class QShowEvent;

class QT_ANT_DESIGN_EXPORT AntButton : public QPushButton
{
    Q_OBJECT
    Q_PROPERTY(Ant::ButtonType buttonType READ buttonType WRITE setButtonType NOTIFY buttonTypeChanged)
    Q_PROPERTY(Ant::Size size READ size WRITE setSize NOTIFY sizeChanged)
    Q_PROPERTY(Ant::Size buttonSize READ buttonSize WRITE setButtonSize NOTIFY buttonSizeChanged)
    Q_PROPERTY(Ant::ButtonShape buttonShape READ buttonShape WRITE setButtonShape NOTIFY buttonShapeChanged)
    Q_PROPERTY(bool autoInsertSpace READ autoInsertSpace WRITE setAutoInsertSpace NOTIFY autoInsertSpaceChanged)
    Q_PROPERTY(bool loading READ isLoading WRITE setLoading NOTIFY loadingChanged)
    Q_PROPERTY(bool danger READ isDanger WRITE setDanger NOTIFY dangerChanged)
    Q_PROPERTY(bool ghost READ isGhost WRITE setGhost NOTIFY ghostChanged)
    Q_PROPERTY(bool block READ isBlock WRITE setBlock NOTIFY blockChanged)
    Q_PROPERTY(Ant::IconType buttonIconType READ buttonIconType WRITE setButtonIconType NOTIFY buttonIconTypeChanged)
    Q_PROPERTY(QString buttonIconName READ buttonIconName WRITE setButtonIconName NOTIFY buttonIconNameChanged)
    Q_PROPERTY(QColor buttonIconColor READ buttonIconColor WRITE setButtonIconColor NOTIFY buttonIconColorChanged)
    Q_PROPERTY(Ant::IconPlacement iconPlacement READ iconPlacement WRITE setIconPlacement NOTIFY iconPlacementChanged)

public:
    explicit AntButton(QWidget* parent = nullptr);
    explicit AntButton(const QString& text, QWidget* parent = nullptr);

    Ant::ButtonType buttonType() const;
    void setButtonType(Ant::ButtonType type);
    Ant::Size size() const;
    void setSize(Ant::Size size);
    // Legacy alias - prefer size()/setSize().
    Ant::Size buttonSize() const { return size(); }
    void setButtonSize(Ant::Size size) { setSize(size); }
    Ant::ButtonShape buttonShape() const;
    void setButtonShape(Ant::ButtonShape shape);

    bool autoInsertSpace() const;
    void setAutoInsertSpace(bool enabled);
    bool isLoading() const;
    void setLoading(bool loading);
    bool isDanger() const;
    void setDanger(bool danger);
    bool isGhost() const;
    void setGhost(bool ghost);
    bool isBlock() const;
    void setBlock(bool block);

    Ant::IconType buttonIconType() const;
    void setButtonIconType(Ant::IconType iconType);
    QString buttonIconName() const { return m_buttonIconName; }
    void setButtonIconName(const QString& name);
    bool hasButtonIcon() const { return m_buttonIconType != Ant::IconType::None || !m_buttonIconName.isEmpty(); }
    QColor buttonIconColor() const;
    void setButtonIconColor(const QColor& color);
    // 图标在文本之后绘制（对应上游 iconPlacement="end"）。
    Ant::IconPlacement iconPlacement() const;
    void setIconPlacement(Ant::IconPlacement placement);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int spinnerAngle() const;
    bool isFocusVisibleState() const;

Q_SIGNALS:
    void buttonTypeChanged(Ant::ButtonType type);
    void sizeChanged(Ant::Size size);
    void buttonSizeChanged(Ant::Size size);
    void buttonShapeChanged(Ant::ButtonShape shape);
    void autoInsertSpaceChanged(bool enabled);
    void loadingChanged(bool loading);
    void dangerChanged(bool danger);
    void ghostChanged(bool ghost);
    void blockChanged(bool block);
    void buttonIconTypeChanged(Ant::IconType iconType);
    void buttonIconNameChanged(const QString& name);
    void buttonIconColorChanged(const QColor& color);
    void iconPlacementChanged(Ant::IconPlacement placement);

protected:
    bool event(QEvent* event) override;
    void enterEvent(AntEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    bool hitButton(const QPoint& pos) const override;

private:
    friend class AntButtonStyle;

    struct Metrics
    {
        int height = 32;
        int fontSize = 14;
        int paddingX = 15;
        int radius = 6;
        int iconSize = 14;
    };

    Metrics metrics() const;
    int cornerRadius(const Metrics& metrics) const;
    QString displayText() const;
    QRectF iconRect(const Metrics& metrics, const QRectF& body, QRectF* textArea = nullptr) const;
    void setHovered(bool hovered);
    void animateState();
    QColor waveColor() const;
    void updateCursorState();
    void updateFocusFrame();
    void updateGeometryFromState(bool notifyGeometry = true);
    QRect spinnerIndicatorRect() const;
    void updateSpinnerRegion();
    void updateSpinnerTimer();
    void syncButtonPerfCounters() const;

    Ant::ButtonType m_buttonType = Ant::ButtonType::Default;
    Ant::Size m_size = Ant::Size::Middle;
    Ant::ButtonShape m_buttonShape = Ant::ButtonShape::Default;
    bool m_loading = false;
    bool m_danger = false;
    bool m_ghost = false;
    bool m_block = false;
    bool m_hovered = false;
    bool m_autoInsertSpace = true;
    QVariantAnimation m_transition;
    bool m_focusVisible = false;
    QPointer<AntFocusRing> m_focusRing;
    AntSpinner m_spinner;
    Ant::IconType m_buttonIconType = Ant::IconType::None;
    QString m_buttonIconName;
    QColor m_buttonIconColor;
    Ant::IconPlacement m_iconPlacement = Ant::IconPlacement::Start;
    int m_spinnerRegionUpdateCount = 0;
};
