#pragma once

#include "core/QtAntDesignExport.h"

#include <QList>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QStringList>
#include <QVariant>
#include <QVariantAnimation>
#include <QWidget>

#include "core/AntSpinner.h"
#include "core/AntTypes.h"

class AntFocusRing;
class AntSelectOptionWidget;
class AntSelectPopup;
class AntSelectStyle;
class QEnterEvent;
class QEvent;
class QLineEdit;
class QFocusEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;

struct AntSelectOption
{
    QString label;
    QVariant value;
    bool disabled = false;
};

class QT_ANT_DESIGN_EXPORT AntSelect : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(Ant::Size size READ size WRITE setSize NOTIFY sizeChanged)
    Q_PROPERTY(Ant::Size selectSize READ selectSize WRITE setSelectSize NOTIFY selectSizeChanged)
    Q_PROPERTY(Ant::Status status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(Ant::Variant variant READ variant WRITE setVariant NOTIFY variantChanged)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText NOTIFY placeholderTextChanged)
    Q_PROPERTY(QString prefixIconName READ prefixIconName WRITE setPrefixIconName NOTIFY prefixIconNameChanged)
    Q_PROPERTY(bool allowClear READ allowClear WRITE setAllowClear NOTIFY allowClearChanged)
    Q_PROPERTY(bool editable READ isEditable WRITE setEditable NOTIFY editableChanged)
    Q_PROPERTY(bool loading READ isLoading WRITE setLoading NOTIFY loadingChanged)
    Q_PROPERTY(bool open READ isOpen WRITE setOpen NOTIFY openChanged)
    Q_PROPERTY(bool popupMatchSelectWidth READ popupMatchSelectWidth WRITE setPopupMatchSelectWidth NOTIFY popupMatchSelectWidthChanged)
    Q_PROPERTY(int popupWidth READ popupWidth WRITE setPopupWidth NOTIFY popupWidthChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QVariant value READ value WRITE setValue NOTIFY valueChanged)
    // Deprecated - use AntSelect::value instead.
    Q_PROPERTY(QVariant currentValue READ currentValue WRITE setCurrentValue NOTIFY currentValueChanged)
    Q_PROPERTY(int maxVisibleItems READ maxVisibleItems WRITE setMaxVisibleItems NOTIFY maxVisibleItemsChanged)
    Q_PROPERTY(Ant::SelectMode selectMode READ selectMode WRITE setSelectMode NOTIFY selectModeChanged)
    Q_PROPERTY(int maxCount READ maxCount WRITE setMaxCount NOTIFY maxCountChanged)
    Q_PROPERTY(int maxTagCount READ maxTagCount WRITE setMaxTagCount NOTIFY maxTagCountChanged)
    Q_PROPERTY(bool responsiveTagCount READ responsiveTagCount WRITE setResponsiveTagCount NOTIFY responsiveTagCountChanged)
    Q_PROPERTY(qreal arrowRotation READ arrowRotation WRITE setArrowRotation)

public:
    explicit AntSelect(QWidget* parent = nullptr);
    ~AntSelect() override;

    Ant::Size size() const;
    void setSize(Ant::Size size);
    // Legacy alias - prefer size()/setSize().
    Ant::Size selectSize() const { return size(); }
    void setSelectSize(Ant::Size size) { setSize(size); }

    Ant::Status status() const;
    void setStatus(Ant::Status status);

    Ant::Variant variant() const;
    void setVariant(Ant::Variant variant);

    QString placeholderText() const;
    void setPlaceholderText(const QString& text);
    QString prefixIconName() const { return m_prefixIconName; }
    void setPrefixIconName(const QString& name);

    bool allowClear() const;
    void setAllowClear(bool allowClear);

    bool isEditable() const;
    void setEditable(bool editable);

    bool isLoading() const;
    void setLoading(bool loading);

    bool isOpen() const;
    void setOpen(bool open);
    // The panel follows the trigger by default. Disable matching to measure the
    // options, or set a positive width (in logical pixels) for an explicit override.
    bool popupMatchSelectWidth() const;
    void setPopupMatchSelectWidth(bool match);
    int popupWidth() const;
    void setPopupWidth(int width);
    // The popup owns the footer. Replacing it schedules the old footer for deletion.
    QWidget* popupFooterWidget() const;
    void setPopupFooterWidget(QWidget* footer);

    int currentIndex() const;
    void setCurrentIndex(int index);
    void setCurrentText(const QString& text);

    QString currentText() const;
    // Canonical value API - the selected option's data (QVariant).
    QVariant value() const { return currentValue(); }
    void setValue(const QVariant& value)
    {
        if (currentValue() == value)
        {
            return;
        }
        setCurrentValue(value);
    }
    // Deprecated - prefer value()/setValue().
    QVariant currentValue() const;
    void setCurrentValue(const QVariant& value);
    QVariant currentData(int role = Qt::UserRole) const;

    int count() const;
    AntSelectOption optionAt(int index) const;
    void addOption(const QString& label, const QVariant& value = QVariant(), bool disabled = false);
    void addOptions(const QStringList& labels);
    void clearOptions();
    void setOptionText(int index, const QString& text);
    void removeOption(int index);
    QVariant optionData(int index, int role = Qt::UserRole) const;
    void addItem(const QString& text, const QVariant& userData = QVariant());
    void addItems(const QStringList& texts);
    void insertItem(int index, const QString& text, const QVariant& userData = QVariant());
    void insertItems(int index, const QStringList& texts);
    void removeItem(int index);
    QString itemText(int index) const;
    void setItemText(int index, const QString& text);
    QVariant itemData(int index, int role = Qt::UserRole) const;
    void setItemData(int index, const QVariant& value, int role = Qt::UserRole);
    int findText(const QString& text,
                 Qt::MatchFlags flags = Qt::MatchExactly | Qt::MatchCaseSensitive) const;
    int findData(const QVariant& data,
                 int role = Qt::UserRole,
                 Qt::MatchFlags flags = Qt::MatchExactly | Qt::MatchCaseSensitive) const;
    void clear();

    int maxVisibleItems() const;
    void setMaxVisibleItems(int count);

    Ant::SelectMode selectMode() const;
    void setSelectMode(Ant::SelectMode mode);

    // Multiple/Tags only. Zero means unlimited. Lowering the limit keeps the first selections.
    int maxCount() const;
    void setMaxCount(int count);

    int maxTagCount() const;
    void setMaxTagCount(int count);
    bool responsiveTagCount() const { return m_responsiveTagCount; }
    void setResponsiveTagCount(bool responsive);

    QList<int> selectedIndices() const;
    QList<QVariant> selectedValues() const;
    QStringList selectedTexts() const;
    void setSelectedIndices(const QList<int>& indices);
    void addSelectedIndex(int index);
    void removeSelectedIndex(int index);
    void clearSelection();

    void addTag(const QString& text);

    qreal arrowRotation() const;
    void setArrowRotation(qreal rotation);
    bool isHoveredState() const;
    bool isPressedState() const;
    int loadingAngle() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;

Q_SIGNALS:
    void sizeChanged(Ant::Size size);
    void selectSizeChanged(Ant::Size size);
    void statusChanged(Ant::Status status);
    void variantChanged(Ant::Variant variant);
    void placeholderTextChanged(const QString& text);
    void prefixIconNameChanged(const QString& name);
    void allowClearChanged(bool allowClear);
    void editableChanged(bool editable);
    void loadingChanged(bool loading);
    void openChanged(bool open);
    void popupMatchSelectWidthChanged(bool match);
    void popupWidthChanged(int width);
    void currentIndexChanged(int index);
    void currentTextChanged(const QString& text);
    void valueChanged(const QVariant& value);
    // Deprecated - use valueChanged instead.
    void currentValueChanged(const QVariant& value);
    void optionSelected(int index, const QVariant& value);
    void activated(int index);
    void textActivated(const QString& text);
    void highlighted(int index);
    void textHighlighted(const QString& text);
    void cleared();
    void maxVisibleItemsChanged(int count);
    void selectModeChanged(Ant::SelectMode mode);
    void maxCountChanged(int count);
    void maxTagCountChanged(int count);
    void responsiveTagCountChanged(bool responsive);
    void selectionChanged(const QList<QVariant>& values);
    void tagRemoved(const QVariant& value);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void enterEvent(AntEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    friend class AntSelectPopup;
    friend class AntSelectOptionWidget;
    friend class AntSelectStyle;

    struct Metrics
    {
        int height = 32;
        int fontSize = 14;
        int radius = 6;
        int paddingX = 12;
        int arrowWidth = 28;
        int optionHeight = 32;
    };

    struct MetricsCache
    {
        Metrics metrics;
        QSize sizeHint;
        QSize minimumSizeHint;
        bool valid = false;
    };

    struct TagLayout
    {
        QRectF rect;
        QRectF closeRect;
        QString label;
        int index;
    };

    int layoutTags(int availableWidth, QList<TagLayout>* tags = nullptr, QRect* editor = nullptr) const;
    void layoutEditor();
    bool isSearching() const;
    void updateFocusFrame();
    Metrics metrics() const;
    QRectF controlRect() const;
    int prefixWidth() const;
    QRectF clearButtonRect(const Metrics& metrics) const;
    QColor borderColor() const;
    QColor backgroundColor() const;
    void updateEditFieldPalette();
    void rebuildPopup();
    void bindPopupRows();
    int visibleRowForOption(int index) const;
    void ensureHighlightVisible();
    bool atSelectionLimit() const;
    bool isOptionEnabled(int index) const;
    void updatePopupGeometry();
    void selectOptionFromPopup(int index);
    void toggleOptionFromPopup(int index);
    void setHighlightedIndex(int index);
    int visiblePopupOptionCount() const;
    void updatePopupOptionRows(const QList<int>& indices);
    void invalidateMetricsCache() const;
    void syncSelectPerfCounters() const;
    int nextEnabledIndex(int start, int direction) const;
    void updateCursor();
    bool canClear() const;

    QList<AntSelectOption> m_options;
    int m_currentIndex = -1;
    int m_highlightedIndex = -1;
    int m_maxVisibleItems = 6;
    Ant::SelectMode m_selectMode = Ant::SelectMode::Single;
    QList<int> m_selectedIndices;
    int m_maxCount = 0;
    int m_maxTagCount = 0; // 0 = show all
    bool m_responsiveTagCount = false;
    Ant::Size m_size = Ant::Size::Middle;
    Ant::Status m_status = Ant::Status::Normal;
    Ant::Variant m_variant = Ant::Variant::Outlined;
    QString m_placeholderText;
    QString m_prefixIconName;
    bool m_allowClear = false;
    bool m_editable = false;
    bool m_loading = false;
    bool m_hovered = false;
    bool m_pressed = false;
    bool m_open = false;
    bool m_popupMatchSelectWidth = true;
    int m_popupWidth = 0;
    int m_measuredPopupWidth = 0;
    QPointer<QWidget> m_popupFooter;
    QMetaObject::Connection m_popupFooterDestroyed;
    int popupFooterHeight() const;
    qreal m_arrowRotation = 0.0;
    AntSelectPopup* m_popup = nullptr;
    QList<AntSelectOptionWidget*> m_popupOptionWidgets;
    QList<int> m_visiblePopupIndices;
    QRect m_lastPopupGeometry;
    QPointer<AntFocusRing> m_focusRing;
    QVariantAnimation m_frameTransition;
    AntSpinner m_loadingSpinner;
    QString m_preedit;
    QLineEdit* m_editField = nullptr;
    mutable MetricsCache m_metricsCache;
    mutable int m_metricsResolveCount = 0;
    mutable int m_sizeHintResolveCount = 0;
    int m_popupRebuildCount = 0;
    int m_popupRowCreateCount = 0;
    int m_popupGeometryApplyCount = 0;
    int m_popupGeometrySkipCount = 0;
    int m_popupRowUpdateCount = 0;
};
