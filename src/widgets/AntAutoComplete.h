#pragma once

#include "core/QtAntDesignExport.h"

#include <QWidget>
#include <QPointer>
#include <QVariant>

class QLineEdit;
class AntFocusRing;
class QFrame;
class QVBoxLayout;
class QResizeEvent;

class QT_ANT_DESIGN_EXPORT AntAutoComplete : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText NOTIFY placeholderTextChanged)
    Q_PROPERTY(Qt::CaseSensitivity caseSensitivity READ caseSensitivity WRITE setCaseSensitivity NOTIFY caseSensitivityChanged)
    Q_PROPERTY(int maxVisibleItems READ maxVisibleItems WRITE setMaxVisibleItems NOTIFY maxVisibleItemsChanged)

public:
    explicit AntAutoComplete(QWidget* parent = nullptr);
    ~AntAutoComplete() override;

    QString placeholderText() const;
    void setPlaceholderText(const QString& text);

    Qt::CaseSensitivity caseSensitivity() const;
    void setCaseSensitivity(Qt::CaseSensitivity cs);

    int maxVisibleItems() const;
    void setMaxVisibleItems(int n);

    QString text() const;
    void setText(const QString& text);

    QString addSuggestion(const QString& text, const QVariant& data = {});
    void removeSuggestion(int index);
    void clearSuggestions();
    int suggestionCount() const;
    QSize sizeHint() const override;

Q_SIGNALS:
    void textChanged(const QString& text);
    void suggestionClicked(const QString& text, const QVariant& data);
    void placeholderTextChanged(const QString& text);
    void caseSensitivityChanged(Qt::CaseSensitivity cs);
    void maxVisibleItemsChanged(int n);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void applyLineEditTheme();
    void filterSuggestions();
    void showPopup();
    void hidePopup();
    void updatePopupGeometry();
    void updateHighlightedRows(int previousIndex, int currentIndex);
    void invalidateFilterCache();
    void syncAutoCompletePerfCounters() const;
    void selectHighlighted();

    struct Suggestion {
        QString text;
        QVariant data;
    };

    QLineEdit* m_lineEdit = nullptr;
    QPointer<AntFocusRing> m_focusRing;
    QFrame* m_popup = nullptr;
    QVBoxLayout* m_popupLayout = nullptr;
    QList<QWidget*> m_popupItems;
    QList<Suggestion> m_suggestions;
    QList<Suggestion> m_filtered;
    int m_highlightedIndex = -1;
    int m_maxVisibleItems = 8;
    Qt::CaseSensitivity m_caseSensitivity = Qt::CaseInsensitive;
    bool m_open = false;
    quint64 m_suggestionsRevision = 1;
    quint64 m_filterCacheRevision = 0;
    QString m_filterCacheInput;
    Qt::CaseSensitivity m_filterCacheCaseSensitivity = Qt::CaseInsensitive;
    bool m_filterCacheValid = false;
    QRect m_lastPopupGeometry;
    mutable int m_filterBuildCount = 0;
    mutable int m_filterCacheHitCount = 0;
    int m_popupItemCreateCount = 0;
    int m_popupItemReuseCount = 0;
    int m_highlightedRowUpdateCount = 0;
    int m_popupGeometryApplyCount = 0;
    int m_popupGeometrySkipCount = 0;
};
