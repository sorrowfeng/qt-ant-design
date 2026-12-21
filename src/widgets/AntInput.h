#pragma once

#include "core/QtAntDesignExport.h"

#include <QIcon>
#include <QRect>
#include <QPointer>
#include <QLineEdit>
#include <QSize>
#include <QToolButton>
#include <QVariantAnimation>
#include <QWidget>

#include "core/AntTypes.h"

class AntFocusRing;
class QHBoxLayout;
class QLabel;

class QT_ANT_DESIGN_EXPORT AntInput : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(Ant::Size size READ size WRITE setSize NOTIFY sizeChanged)
    Q_PROPERTY(Ant::Size inputSize READ inputSize WRITE setInputSize NOTIFY inputSizeChanged)
    Q_PROPERTY(Ant::Status status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(Ant::Variant variant READ variant WRITE setVariant NOTIFY variantChanged)
    Q_PROPERTY(bool allowClear READ allowClear WRITE setAllowClear NOTIFY allowClearChanged)
    Q_PROPERTY(bool passwordMode READ isPasswordMode WRITE setPasswordMode NOTIFY passwordModeChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)
    Q_PROPERTY(bool readOnly READ isReadOnly WRITE setReadOnly)
    Q_PROPERTY(int maxLength READ maxLength WRITE setMaxLength)
    Q_PROPERTY(QLineEdit::EchoMode echoMode READ echoMode WRITE setEchoMode)
    Q_PROPERTY(Qt::Alignment alignment READ alignment WRITE setAlignment)

public:
    explicit AntInput(QWidget* parent = nullptr);
    ~AntInput() override;

    QLineEdit* lineEdit() const;
    QString text() const;
    void setText(const QString& text);
    void clear();
    QString placeholderText() const;
    void setPlaceholderText(const QString& text);
    bool isReadOnly() const;
    void setReadOnly(bool readOnly);
    int maxLength() const;
    void setMaxLength(int length);
    QLineEdit::EchoMode echoMode() const;
    void setEchoMode(QLineEdit::EchoMode mode);
    Qt::Alignment alignment() const;
    void setAlignment(Qt::Alignment alignment);
    int cursorPosition() const;
    void setCursorPosition(int position);
    void setSelection(int start, int length);
    void selectAll();
    void deselect();
    QString selectedText() const;
    bool hasSelectedText() const;
    void copy() const;
    void cut();
    void paste();
    void undo();
    void redo();

    Ant::Size size() const;
    void setSize(Ant::Size size);
    // Legacy alias - prefer size()/setSize().
    Ant::Size inputSize() const { return size(); }
    void setInputSize(Ant::Size size) { setSize(size); }
    Ant::Status status() const;
    void setStatus(Ant::Status status);
    Ant::Variant variant() const;
    void setVariant(Ant::Variant variant);
    // Deprecated - use setStatus(Ant::Status) instead.
    void setError(bool error);

    bool allowClear() const;
    void setAllowClear(bool allowClear);
    bool isPasswordMode() const;
    void setPasswordMode(bool passwordMode);

    void setAddonBefore(const QString& text);
    void setAddonAfter(const QString& text);
    void setPrefixIcon(const QIcon& icon);
    void setSuffixIcon(const QIcon& icon);
    void setPrefixWidget(QWidget* widget);
    void setSuffixWidget(QWidget* widget);

    bool isSearchMode() const;
    void setSearchMode(bool searchMode);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool isInputFocused() const;
    bool isInputHovered() const;
    QRect addonBeforeRect() const;
    QRect addonAfterRect() const;
    QRect searchButtonRect() const;
    QRect clearButtonRect() const;
    QRect passwordButtonRect() const;

Q_SIGNALS:
    void textChanged(const QString& text);
    void cleared();
    void searchTriggered(const QString& text);
    void sizeChanged(Ant::Size size);
    void inputSizeChanged(Ant::Size size);
    void statusChanged(Ant::Status status);
    void variantChanged(Ant::Variant variant);
    void allowClearChanged(bool allowClear);
    void passwordModeChanged(bool passwordMode);
    void focusIn();
    void focusOut();
    void textEdited(const QString& text);
    void returnPressed();
    void editingFinished();
    void selectionChanged();
    void inputRejected();

protected:
    void enterEvent(AntEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    friend class AntInputStyle;
    friend class AntInputOTP;
    struct Metrics
    {
        int height = 32;
        int fontSize = 14;
        int paddingX = 11;
        int radius = 6;
        int iconSize = 16;
    };

    Metrics metrics() const;
    void invalidateMetricsCache() const;
    void invalidateSizeHintCache() const;
    void rebuildLayout();
    void updateButtonVisibility();
    void updateVisualState();
    void updateFrameChrome();
    void updateFocusFrame();
    void updateActionRegion(const QRect& oldRect = QRect(), const QRect& newRect = QRect());
    void updateIconLabel(QLabel* label, const QIcon& icon);
    void syncInputPerfCounters() const;
    QColor borderColor() const;

    QHBoxLayout* m_layout = nullptr;
    QLabel* m_addonBefore = nullptr;
    QLabel* m_addonAfter = nullptr;
    QLabel* m_prefixIconLabel = nullptr;
    QLabel* m_suffixIconLabel = nullptr;
    QWidget* m_prefixWidget = nullptr;
    QWidget* m_suffixWidget = nullptr;
    QLineEdit* m_lineEdit = nullptr;
    QPointer<AntFocusRing> m_focusRing;
    QVariantAnimation m_frameTransition;
    QToolButton* m_clearButton = nullptr;
    QToolButton* m_passwordButton = nullptr;

    Ant::Size m_size = Ant::Size::Middle;
    Ant::Status m_status = Ant::Status::Normal;
    Ant::Variant m_variant = Ant::Variant::Outlined;
    bool m_allowClear = false;
    bool m_otpCell = false;
    bool m_passwordMode = false;
    bool m_passwordVisible = false;
    bool m_searchMode = false;
    QToolButton* m_searchButton = nullptr;
    bool m_hovered = false;
    bool m_focused = false;
    QIcon m_prefixIcon;
    QIcon m_suffixIcon;
    qint64 m_prefixIconCacheKey = 0;
    qint64 m_suffixIconCacheKey = 0;
    mutable bool m_metricsDirty = true;
    mutable Metrics m_cachedMetrics;
    mutable bool m_sizeHintDirty = true;
    mutable QSize m_cachedSizeHint;
    mutable QSize m_cachedMinimumSizeHint;
    mutable int m_metricsResolveCount = 0;
    mutable int m_sizeHintResolveCount = 0;
    int m_layoutRebuildCount = 0;
    int m_buttonVisibilityChangeCount = 0;
    int m_scopedUpdateCount = 0;
    int m_visualStateApplyCount = 0;
};

// Input.OTP reuses the normal input frame, variants, status and focus ring.
class QT_ANT_DESIGN_EXPORT AntInputOTP : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int length READ length WRITE setLength NOTIFY lengthChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged USER true)
    Q_PROPERTY(Ant::Size size READ size WRITE setSize NOTIFY sizeChanged)
    Q_PROPERTY(Ant::Variant variant READ variant WRITE setVariant NOTIFY variantChanged)
    Q_PROPERTY(Ant::Status status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(bool masked READ isMasked WRITE setMasked NOTIFY maskedChanged)

public:
    explicit AntInputOTP(QWidget* parent = nullptr);
    ~AntInputOTP() override;

    int length() const;
    void setLength(int length);
    QString text() const;
    void setText(const QString& text);
    void clear();
    Ant::Size size() const;
    void setSize(Ant::Size size);
    Ant::Variant variant() const;
    void setVariant(Ant::Variant variant);
    Ant::Status status() const;
    void setStatus(Ant::Status status);
    bool isMasked() const;
    void setMasked(bool masked);

Q_SIGNALS:
    void lengthChanged(int length);
    void textChanged(const QString& text);
    // User edits only. completed is emitted when all cells contain a character.
    void textEdited(const QString& text);
    void completed(const QString& text);
    void sizeChanged(Ant::Size size);
    void variantChanged(Ant::Variant variant);
    void statusChanged(Ant::Status status);
    void maskedChanged(bool masked);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void configureCells();
    void focusCell(int index);
    void editCell(int index, const QString& value);

    QList<AntInput*> m_cells;
    QString m_text;
    Ant::Size m_size = Ant::Size::Middle;
    Ant::Variant m_variant = Ant::Variant::Outlined;
    Ant::Status m_status = Ant::Status::Normal;
    bool m_masked = false;
};
