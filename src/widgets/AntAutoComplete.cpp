#include "AntAutoComplete.h"

#include <QFrame>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSizePolicy>
#include <QVBoxLayout>

#include "../styles/AntAutoCompleteStyle.h"
#include "core/AntPopupMotion.h"
#include "core/AntFocusRing_p.h"
#include "styles/AntFieldStyle_p.h"
#include "core/AntTheme.h"
#include "styles/AntPopupShadow_p.h"

namespace
{
constexpr int kPopupShadowMargin = AntPopupShadow::Margin;
constexpr int kPopupInnerPadding = 4;
constexpr int kOptionHeight = 32;

class SuggestionPopupFrame : public QFrame
{
public:
    explicit SuggestionPopupFrame(QWidget* parent = nullptr, Qt::WindowFlags flags = {})
        : QFrame(parent, flags)
    {
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        const QRect panelRect = rect().adjusted(kPopupShadowMargin, kPopupShadowMargin,
                                                -kPopupShadowMargin, -kPopupShadowMargin);
        AntPopupShadow::drawSurface(painter, panelRect);
    }
};

class SuggestionItem : public QWidget
{
public:
    SuggestionItem(const QString& text, int index, QWidget* parent)
        : QWidget(parent), m_text(text), m_index(index)
    {
        setAttribute(Qt::WA_Hover);
        setMouseTracking(true);
        setFixedHeight(kOptionHeight);
        setCursor(Qt::PointingHandCursor);
    }

    int itemIndex() const { return m_index; }

    void setSuggestion(const QString& text, int index)
    {
        if (m_text == text && m_index == index)
        {
            return;
        }
        m_text = text;
        m_index = index;
        update();
    }

    void setHighlighted(bool h)
    {
        if (m_highlighted != h) { m_highlighted = h; update(); }
    }

    bool isHighlighted() const { return m_highlighted; }

std::function<void(int)> onClicked;

protected:
    void paintEvent(QPaintEvent*) override
    {
        const auto& token = antTheme->tokens();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        if (m_highlighted || underMouse())
        {
            p.setPen(Qt::NoPen);
            p.setBrush(m_highlighted ? token.colorFillQuaternary : token.colorFillTertiary);
            p.drawRoundedRect(rect().adjusted(4, 2, -4, -2), 4, 4);
        }

        QFont f = font();
        f.setPixelSize(token.fontSize);
        p.setFont(f);
        p.setPen(token.colorText);
        p.drawText(rect().adjusted(12, 0, -12, 0), Qt::AlignLeft | Qt::AlignVCenter, m_text);
    }

    void enterEvent(AntEnterEvent*) override { update(); }
    void leaveEvent(QEvent*) override { update(); }
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton)
            if (onClicked) onClicked(m_index);
        QWidget::mousePressEvent(event);
    }

private:
    QString m_text;
    int m_index;
    bool m_highlighted = false;
};

} // namespace

AntAutoComplete::AntAutoComplete(QWidget* parent)
    : QWidget(parent)
{
    auto* s = new AntAutoCompleteStyle(style());
    s->setParent(this);
    setStyle(s);

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMouseTracking(true);

    // Internal line edit
    m_lineEdit = new QLineEdit(this);
    m_lineEdit->setFrame(false);
    setFocusProxy(m_lineEdit);
    setAttribute(Qt::WA_Hover);
    applyLineEditTheme();
    m_lineEdit->installEventFilter(this);
    m_lineEdit->setMouseTracking(true);

    connect(m_lineEdit, &QLineEdit::textEdited, this, [this]() {
        filterSuggestions();
        Q_EMIT textChanged(m_lineEdit->text());
    });
    connect(m_lineEdit, &QLineEdit::returnPressed, this, [this]() {
        selectHighlighted();
    });

    // Popup — ToolTip avoids stealing keyboard focus from the lineEdit
    m_popup = new SuggestionPopupFrame(this, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    m_popup->setAttribute(Qt::WA_TranslucentBackground);
    m_popup->setAttribute(Qt::WA_ShowWithoutActivating);
    m_popup->setMouseTracking(true);
    m_popup->installEventFilter(this);

    // Close popup when clicking outside
    qApp->installEventFilter(this);
    m_popupLayout = new QVBoxLayout(m_popup);
    m_popupLayout->setContentsMargins(kPopupShadowMargin + kPopupInnerPadding,
                                      kPopupShadowMargin + kPopupInnerPadding,
                                      kPopupShadowMargin + kPopupInnerPadding,
                                      kPopupShadowMargin + kPopupInnerPadding);
    m_popupLayout->setSpacing(0);

    // Layout
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 0, 10, 0);
    mainLayout->addWidget(m_lineEdit);

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        applyLineEditTheme();
        update();
        if (m_open)
            m_popup->update();
    });
    syncAutoCompletePerfCounters();
}

AntAutoComplete::~AntAutoComplete()
{
    if (qApp)
    {
        qApp->removeEventFilter(this);
    }
    delete m_popup;
    m_popup = nullptr;
}

QSize AntAutoComplete::sizeHint() const
{
    return QSize(QWidget::sizeHint().width(), antTheme->tokens().controlHeight);
}

void AntAutoComplete::applyLineEditTheme()
{
    const auto& token = antTheme->tokens();
    setFixedHeight(token.controlHeight);
    auto font = m_lineEdit->font();
    font.setPixelSize(token.fontSize);
    m_lineEdit->setFont(font);
    auto palette = m_lineEdit->palette();
    palette.setColor(QPalette::Base, Qt::transparent);
    palette.setColor(QPalette::Text, token.colorText);
    palette.setColor(QPalette::Disabled, QPalette::Text, AntFieldStyle::mutedText());
    palette.setColor(QPalette::PlaceholderText, AntFieldStyle::mutedText());
    palette.setColor(QPalette::Highlight, AntFieldStyle::selectionBackground());
    palette.setColor(QPalette::HighlightedText, token.colorText);
    m_lineEdit->setPalette(palette);
    AntFocusRing::sync(m_focusRing, this, m_lineEdit->hasFocus(), token.borderRadius, token.colorPrimaryBg);
}

QString AntAutoComplete::placeholderText() const { return m_lineEdit->placeholderText(); }
void AntAutoComplete::setPlaceholderText(const QString& text)
{
    m_lineEdit->setPlaceholderText(text);
    Q_EMIT placeholderTextChanged(text);
}

Qt::CaseSensitivity AntAutoComplete::caseSensitivity() const { return m_caseSensitivity; }
void AntAutoComplete::setCaseSensitivity(Qt::CaseSensitivity cs)
{
    if (m_caseSensitivity == cs) return;
    m_caseSensitivity = cs;
    invalidateFilterCache();
    if (!m_lineEdit->text().isEmpty())
    {
        filterSuggestions();
    }
    Q_EMIT caseSensitivityChanged(m_caseSensitivity);
}

int AntAutoComplete::maxVisibleItems() const { return m_maxVisibleItems; }
void AntAutoComplete::setMaxVisibleItems(int n)
{
    n = std::max(3, n);
    if (m_maxVisibleItems == n) return;
    m_maxVisibleItems = n;
    if (m_open)
    {
        showPopup();
    }
    Q_EMIT maxVisibleItemsChanged(m_maxVisibleItems);
}

QString AntAutoComplete::text() const { return m_lineEdit->text(); }
void AntAutoComplete::setText(const QString& text) { m_lineEdit->setText(text); }

QString AntAutoComplete::addSuggestion(const QString& text, const QVariant& data)
{
    m_suggestions.append({text, data});
    invalidateFilterCache();
    return text;
}

void AntAutoComplete::removeSuggestion(int index)
{
    if (index >= 0 && index < m_suggestions.size())
    {
        m_suggestions.removeAt(index);
        invalidateFilterCache();
        if (m_open)
        {
            filterSuggestions();
        }
    }
}

void AntAutoComplete::clearSuggestions()
{
    m_suggestions.clear();
    m_filtered.clear();
    invalidateFilterCache();
    hidePopup();
}

int AntAutoComplete::suggestionCount() const { return m_suggestions.size(); }

void AntAutoComplete::filterSuggestions()
{
    const QString input = m_lineEdit->text();
    if (input.isEmpty())
    {
        m_filtered.clear();
        m_filterCacheInput.clear();
        m_filterCacheValid = false;
        hidePopup();
        return;
    }

    if (m_filterCacheValid &&
        m_filterCacheInput == input &&
        m_filterCacheCaseSensitivity == m_caseSensitivity &&
        m_filterCacheRevision == m_suggestionsRevision)
    {
        ++m_filterCacheHitCount;
        syncAutoCompletePerfCounters();
    }
    else
    {
        m_filtered.clear();
        for (const auto& s : m_suggestions)
        {
            if (s.text.contains(input, m_caseSensitivity))
                m_filtered.append(s);
        }
        m_filterCacheInput = input;
        m_filterCacheCaseSensitivity = m_caseSensitivity;
        m_filterCacheRevision = m_suggestionsRevision;
        m_filterCacheValid = true;
        ++m_filterBuildCount;
        syncAutoCompletePerfCounters();
    }
    m_highlightedIndex = m_filtered.isEmpty() ? -1 : 0;

    if (m_filtered.isEmpty())
        hidePopup();
    else
        showPopup();
}

void AntAutoComplete::showPopup()
{
    const bool wasOpen = m_open;
    m_open = true;

    const int count = std::min(static_cast<int>(m_filtered.size()), m_maxVisibleItems);
    while (m_popupItems.size() < count)
    {
        const int itemIndex = m_popupItems.size();
        auto* item = new SuggestionItem(QString(), itemIndex, m_popup);
        item->setHighlighted(itemIndex == m_highlightedIndex);
        item->onClicked = [this](int idx) {
            m_highlightedIndex = idx;
            selectHighlighted();
        };
        m_popupLayout->addWidget(item);
        m_popupItems.append(item);
        ++m_popupItemCreateCount;
    }

    for (int i = 0; i < m_popupItems.size(); ++i)
    {
        auto* item = dynamic_cast<SuggestionItem*>(m_popupItems.at(i));
        if (!item)
        {
            continue;
        }
        if (i < count)
        {
            item->setSuggestion(m_filtered.at(i).text, i);
            item->setHighlighted(i == m_highlightedIndex);
            item->show();
            ++m_popupItemReuseCount;
        }
        else
        {
            item->hide();
        }
    }
    syncAutoCompletePerfCounters();

    updatePopupGeometry();
    if (!wasOpen)
    {
        AntPopupMotion::show(m_popup);
    }
    else
    {
        m_popup->update();
    }
    m_popup->raise();
}

void AntAutoComplete::hidePopup()
{
    if (!m_open) return;
    m_open = false;
    AntPopupMotion::hide(m_popup);
    m_highlightedIndex = -1;
}

void AntAutoComplete::updatePopupGeometry()
{
    const int count = std::min(static_cast<int>(m_filtered.size()), m_maxVisibleItems);
    const int h = count * kOptionHeight + kPopupInnerPadding * 2 + kPopupShadowMargin * 2;
    const QPoint pos = mapToGlobal(QPoint(-kPopupShadowMargin, height() + 4 - kPopupShadowMargin));
    const QRect target(pos.x(), pos.y(), width() + kPopupShadowMargin * 2, h);
    if (m_lastPopupGeometry == target && m_popup->geometry() == target)
    {
        ++m_popupGeometrySkipCount;
        syncAutoCompletePerfCounters();
        return;
    }
    m_lastPopupGeometry = target;
    ++m_popupGeometryApplyCount;
    syncAutoCompletePerfCounters();
    m_popup->setGeometry(target);
}

void AntAutoComplete::updateHighlightedRows(int previousIndex, int currentIndex)
{
    if (previousIndex == currentIndex)
    {
        return;
    }
    const int visibleCount = std::min(static_cast<int>(m_filtered.size()), m_maxVisibleItems);
    bool changed = false;
    auto updateOne = [&](int index) {
        if (index < 0 || index >= visibleCount || index >= m_popupItems.size())
        {
            return;
        }
        auto* item = dynamic_cast<SuggestionItem*>(m_popupItems.at(index));
        if (!item)
        {
            return;
        }
        item->setHighlighted(index == m_highlightedIndex);
        changed = true;
    };
    updateOne(previousIndex);
    updateOne(currentIndex);
    if (changed)
    {
        ++m_highlightedRowUpdateCount;
        syncAutoCompletePerfCounters();
    }
}

void AntAutoComplete::invalidateFilterCache()
{
    ++m_suggestionsRevision;
    if (m_suggestionsRevision == 0)
    {
        m_suggestionsRevision = 1;
    }
    m_filterCacheValid = false;
}

void AntAutoComplete::syncAutoCompletePerfCounters() const
{
    auto* self = const_cast<AntAutoComplete*>(this);
    self->setProperty("antAutoCompleteFilterBuildCount", m_filterBuildCount);
    self->setProperty("antAutoCompleteFilterCacheHitCount", m_filterCacheHitCount);
    self->setProperty("antAutoCompletePopupItemCreateCount", m_popupItemCreateCount);
    self->setProperty("antAutoCompletePopupItemReuseCount", m_popupItemReuseCount);
    self->setProperty("antAutoCompleteHighlightedRowUpdateCount", m_highlightedRowUpdateCount);
    self->setProperty("antAutoCompletePopupGeometryApplyCount", m_popupGeometryApplyCount);
    self->setProperty("antAutoCompletePopupGeometrySkipCount", m_popupGeometrySkipCount);
}

void AntAutoComplete::selectHighlighted()
{
    if (m_highlightedIndex >= 0 && m_highlightedIndex < m_filtered.size())
    {
        const auto& sel = m_filtered[m_highlightedIndex];
        m_lineEdit->setText(sel.text);
        hidePopup();
        Q_EMIT suggestionClicked(sel.text, sel.data);
    }
}

bool AntAutoComplete::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_lineEdit)
    {
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)
        {
            const auto& token = antTheme->tokens();
            AntFocusRing::sync(m_focusRing, this, event->type() == QEvent::FocusIn,
                               token.borderRadius, token.colorPrimaryBg);
            update();
        }
        if (event->type() == QEvent::KeyPress)
        {
            auto* ke = static_cast<QKeyEvent*>(event);
            if (ke->key() == Qt::Key_Down)
            {
                if (m_filtered.isEmpty()) return false;
                const int previous = m_highlightedIndex;
                m_highlightedIndex = (m_highlightedIndex + 1) % m_filtered.size();
                if (m_open)
                {
                    updateHighlightedRows(previous, m_highlightedIndex);
                }
                else
                {
                    showPopup();
                }
                return true;
            }
            if (ke->key() == Qt::Key_Up)
            {
                if (m_filtered.isEmpty()) return false;
                const int previous = m_highlightedIndex;
                m_highlightedIndex = (m_highlightedIndex - 1 + m_filtered.size()) % m_filtered.size();
                if (m_open)
                {
                    updateHighlightedRows(previous, m_highlightedIndex);
                }
                else
                {
                    showPopup();
                }
                return true;
            }
            if (ke->key() == Qt::Key_Escape)
            {
                hidePopup();
                return true;
            }
        }
    }
    if (watched == m_popup && event->type() == QEvent::Hide)
    {
        m_open = false;
    }
    // Close popup when clicking outside the widget + popup
    if (m_open && event->type() == QEvent::MouseButtonPress)
    {
        auto* me = static_cast<QMouseEvent*>(event);
        const QPoint globalPos = me->globalPos();
        if (!rect().contains(mapFromGlobal(globalPos)) && !m_popup->rect().contains(m_popup->mapFromGlobal(globalPos)))
        {
            hidePopup();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntAutoComplete::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_open)
        updatePopupGeometry();
}
