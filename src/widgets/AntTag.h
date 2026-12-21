#pragma once

#include "core/QtAntDesignExport.h"

#include <QColor>
#include <QWidget>
#include <QPointer>

#include "core/AntTypes.h"

class AntFocusRing;
class QEvent;
class QMouseEvent;
class QPaintEvent;

class QT_ANT_DESIGN_EXPORT AntTag : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(QString color READ color WRITE setColor NOTIFY colorChanged)
    Q_PROPERTY(QString iconText READ iconText WRITE setIconText NOTIFY iconTextChanged)
    Q_PROPERTY(QString iconName READ iconName WRITE setIconName NOTIFY iconNameChanged)
    Q_PROPERTY(bool strong READ isStrong WRITE setStrong NOTIFY strongChanged)
    Q_PROPERTY(bool closable READ isClosable WRITE setClosable NOTIFY closableChanged)
    Q_PROPERTY(bool checkable READ isCheckable WRITE setCheckable NOTIFY checkableChanged)
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked NOTIFY checkedChanged)
    Q_PROPERTY(Ant::TagVariant variant READ variant WRITE setVariant NOTIFY variantChanged)

public:
    explicit AntTag(QWidget* parent = nullptr);
    explicit AntTag(const QString& text, QWidget* parent = nullptr);

    QString text() const;
    void setText(const QString& text);

    QString color() const;
    void setColor(const QString& color);

    QString iconText() const;
    void setIconText(const QString& iconText);
    QString iconName() const { return m_iconName; }
    void setIconName(const QString& name);
    bool isStrong() const { return m_strong; }
    void setStrong(bool strong);

    bool isClosable() const;
    void setClosable(bool closable);

    bool isCheckable() const;
    void setCheckable(bool checkable);

    bool isChecked() const;
    void setChecked(bool checked);

    Ant::TagVariant variant() const;
    void setVariant(Ant::TagVariant variant);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void textChanged(const QString& text);
    void colorChanged(const QString& color);
    void iconTextChanged(const QString& iconText);
    void iconNameChanged(const QString& name);
    void strongChanged(bool strong);
    void closableChanged(bool closable);
    void checkableChanged(bool checkable);
    void checkedChanged(bool checked);
    void variantChanged(Ant::TagVariant variant);
    void closeRequested();
    void clicked();

protected:
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    friend class AntTagStyle;
    QRect closeRect() const;
    bool isPressedState() const;
    bool isCloseHoveredState() const;
    void updateInteraction();
    void requestClose();
    QColor backgroundColor() const;
    QColor borderColor() const;
    QColor textColor() const;

    void invalidateSizeHintCache();
    void invalidateColorCache();
    void ensureColorCache() const;

    QString m_text;
    QString m_color;
    QString m_iconText;
    QString m_iconName;
    bool m_strong = false;
    bool m_closable = false;
    bool m_checkable = false;
    bool m_checked = false;
    bool m_hovered = false;
    bool m_closeHovered = false;
    bool m_pressed = false;
    bool m_closePressed = false;
    bool m_keyboardFocus = false;
    QPointer<AntFocusRing> m_focusRing;
    Ant::TagVariant m_variant = Ant::TagVariant::Filled;
    mutable bool m_sizeHintDirty = true;
    mutable QSize m_cachedSizeHint;
    mutable bool m_colorCacheDirty = true;
    mutable QColor m_cachedText;
    mutable QColor m_cachedBackground;
    mutable QColor m_cachedBorder;
};
