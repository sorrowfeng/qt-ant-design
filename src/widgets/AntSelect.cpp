#include "AntSelect.h"

#include <QtMath>
#include <QApplication>
#include <QFocusEvent>
#include <QFrame>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScreen>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

#include "../styles/AntSelectStyle.h"
#include "AntSelectPopup.h"
#include "core/AntFocusRing_p.h"
#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "core/AntThemeRefresh_p.h"
#include "styles/AntPalette.h"
#include "styles/AntFieldStyle_p.h"

namespace
{
bool antSelectTextMatches(const QString& candidate, const QString& text, Qt::MatchFlags flags)
{
    const Qt::CaseSensitivity caseSensitivity = flags.testFlag(Qt::MatchCaseSensitive)
        ? Qt::CaseSensitive
        : Qt::CaseInsensitive;

    if (flags.testFlag(Qt::MatchContains))
    {
        return candidate.contains(text, caseSensitivity);
    }
    if (flags.testFlag(Qt::MatchStartsWith))
    {
        return candidate.startsWith(text, caseSensitivity);
    }
    if (flags.testFlag(Qt::MatchEndsWith))
    {
        return candidate.endsWith(text, caseSensitivity);
    }
    return candidate.compare(text, caseSensitivity) == 0;
}

bool antSelectDataMatches(const QVariant& candidate, const QVariant& data, Qt::MatchFlags flags)
{
    if (flags.testFlag(Qt::MatchContains) || flags.testFlag(Qt::MatchStartsWith) ||
        flags.testFlag(Qt::MatchEndsWith) || flags.testFlag(Qt::MatchFixedString))
    {
        return antSelectTextMatches(candidate.toString(), data.toString(), flags);
    }
    return candidate == data;
}
}

void AntSelectOptionWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    if (!m_select || m_index < 0 || m_index >= m_select->m_options.size())
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const AntSelectOption option = m_select->m_options.at(m_index);
    const bool multiMode = m_select->selectMode() != Ant::SelectMode::Single;
    const bool selected = multiMode
        ? m_select->selectedIndices().contains(m_index)
        : m_select->m_currentIndex == m_index;
    const bool highlighted = m_select->m_highlightedIndex == m_index;
    const bool disabled = !isEnabled();

    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const QRectF bg(rect());
    if (selected && !disabled)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorPrimaryBg);
        painter.drawRoundedRect(bg, token.borderRadiusSM, token.borderRadiusSM);
    }
    else if (highlighted && !disabled)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(AntPalette::alpha(antTheme->isDarkMode() ? Qt::white : Qt::black, antTheme->isDarkMode() ? 0.08 : 0.04));
        painter.drawRoundedRect(bg, token.borderRadiusSM, token.borderRadiusSM);
    }

    QFont f = painter.font();
    f.setPixelSize(token.fontSize);
    f.setWeight(selected ? QFont::DemiBold : QFont::Normal);
    painter.setFont(f);
    painter.setPen(disabled ? AntFieldStyle::mutedText() : token.colorText);

    const int leftPad = token.paddingSM;
    const int rightPad = leftPad + (multiMode && selected ? token.fontSize + token.paddingXS : 0);
    QRect textRect = rect().adjusted(leftPad, 0, -rightPad, 0);
    painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft,
                     painter.fontMetrics().elidedText(option.label, Qt::ElideRight, textRect.width()));

    if (multiMode && selected)
    {
        const QColor checkColor = antTheme->isDarkMode()
            ? token.colorPrimaryHover
            : token.colorPrimary;
        QPen checkPen(disabled ? token.colorTextDisabled : checkColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(checkPen);
        const qreal cx = width() - 20;
        const qreal cy = height() / 2.0;
        QPainterPath check;
        check.moveTo(cx - 6, cy);
        check.lineTo(cx - 2, cy + 4);
        check.lineTo(cx + 7, cy - 6);
        painter.drawPath(check);
    }
}

void AntSelectOptionWidget::enterEvent(AntEnterEvent* event)
{
    if (m_select && isEnabled())
    {
        m_select->setHighlightedIndex(m_index);
    }
    update();
    QWidget::enterEvent(event);
}

void AntSelectOptionWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_select && isEnabled())
        m_select->setHighlightedIndex(m_index);
    QWidget::mouseMoveEvent(event);
}

void AntSelectOptionWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_select && m_select->isOptionEnabled(m_index))
    {
        if (m_select->selectMode() != Ant::SelectMode::Single)
        {
            m_select->toggleOptionFromPopup(m_index);
        }
        else
        {
            m_select->selectOptionFromPopup(m_index);
        }
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

AntSelect::AntSelect(QWidget* parent)
    : QWidget(parent)
{
    AntFieldStyle::initialize(m_frameTransition, this, 300);
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_popup = new AntSelectPopup(this);
    connect(m_popup->scrollBar(), &QScrollBar::valueChanged, this, &AntSelect::bindPopupRows);

    connect(this, &AntSelect::currentValueChanged, this, &AntSelect::valueChanged);
    connect(this, &AntSelect::selectionChanged, this, [this]() {
        layoutEditor();
        updateGeometry();
    });

    connect(&m_loadingSpinner, &AntSpinner::ticked, this, [this]() {
        update();
    });

    connect(antTheme, &AntTheme::themeAboutToChange, this, [this]() {
        AntThemeRefresh::cacheGeometryHints(this);
    });
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateMetricsCache();
        const bool sizeHintChanged = AntThemeRefresh::updateGeometryIfSizeHintChanged(this);
        if (m_open || (m_popup && m_popup->isVisible()))
        {
            if (sizeHintChanged)
            {
                rebuildPopup();
            }
            else
            {
                for (AntSelectOptionWidget* option : std::as_const(m_popupOptionWidgets))
                {
                    if (option && option->isVisible())
                    {
                        option->update();
                    }
                }
                updatePopupGeometry();
                m_popup->update();
            }
        }
        else
        {
            m_lastPopupGeometry = QRect();
        }
        updateEditFieldPalette();
        updateFocusFrame();
        update();
    });

    auto* selectStyle = new AntSelectStyle(style());
    selectStyle->setParent(this);
    setStyle(selectStyle);

    updateCursor();
    syncSelectPerfCounters();
}

AntSelect::~AntSelect()
{
    m_open = false;
    disconnect(m_popupFooterDestroyed);
    if (m_editField)
        m_editField->removeEventFilter(this);
    if (m_popup)
    {
        delete m_popup;
        m_popup = nullptr;
    }
}

Ant::Size AntSelect::size() const { return m_size; }

void AntSelect::setSize(Ant::Size size)
{
    if (m_size == size)
    {
        return;
    }
    m_size = size;
    invalidateMetricsCache();
    layoutEditor();
    updateFocusFrame();
    rebuildPopup();
    updateGeometry();
    update();
    Q_EMIT sizeChanged(m_size);
    Q_EMIT selectSizeChanged(m_size);
}

Ant::Status AntSelect::status() const { return m_status; }

void AntSelect::setStatus(Ant::Status status)
{
    if (m_status == status)
    {
        return;
    }
    m_status = status;
    updateFocusFrame();
    update();
    Q_EMIT statusChanged(m_status);
}

Ant::Variant AntSelect::variant() const { return m_variant; }

void AntSelect::setVariant(Ant::Variant variant)
{
    if (m_variant == variant)
    {
        return;
    }
    m_variant = variant;
    updateFocusFrame();
    update();
    Q_EMIT variantChanged(m_variant);
}

QString AntSelect::placeholderText() const { return m_placeholderText; }

int AntSelect::prefixWidth() const
{
    if (m_prefixIconName.isEmpty())
        return 0;
    const auto m = metrics();
    return m.fontSize + m.paddingX / 2;
}

void AntSelect::setPrefixIconName(const QString& name)
{
    const auto trimmed = name.trimmed();
    if (trimmed == m_prefixIconName)
        return;
    m_prefixIconName = trimmed;
    layoutEditor();
    updateGeometry();
    update();
    Q_EMIT prefixIconNameChanged(m_prefixIconName);
}

void AntSelect::setPlaceholderText(const QString& text)
{
    if (m_placeholderText == text)
    {
        return;
    }
    m_placeholderText = text;
    update();
    Q_EMIT placeholderTextChanged(m_placeholderText);
}

bool AntSelect::allowClear() const { return m_allowClear; }

void AntSelect::setAllowClear(bool allowClear)
{
    if (m_allowClear == allowClear)
    {
        return;
    }
    m_allowClear = allowClear;
    update();
    Q_EMIT allowClearChanged(m_allowClear);
}

bool AntSelect::isEditable() const { return m_editable; }

void AntSelect::setEditable(bool editable)
{
    if (m_editable == editable)
        return;

    const bool keepFocus = hasFocus() || m_open;
    m_editable = editable;
    if (editable)
    {
        if (!m_editField)
        {
            m_editField = new QLineEdit(this);
            m_editField->setObjectName(QStringLiteral("antSelectSearch"));
            m_editField->installEventFilter(this);
            const auto translate = [this]() {
                m_editField->setPlaceholderText(antLocale->text(QStringLiteral("Select.search")));
                m_editField->setAccessibleName(antLocale->text(QStringLiteral("Select.searchOptions")));
            };
            connect(antLocale, &AntLocale::languageChanged, m_editField, translate);
            translate();
            connect(m_editField, &QLineEdit::textChanged, this, [this]() {
                if (!m_editable || !isEnabled())
                    return;
                layoutEditor();
                if (m_selectMode != Ant::SelectMode::Single)
                    updateGeometry();
                update();
                if (m_open)
                {
                    m_highlightedIndex = m_editField->text().isEmpty() ? m_currentIndex : -1;
                    rebuildPopup();
                }
                else
                    setOpen(true);
            });
        }
        updateEditFieldPalette();
        setFocusProxy(m_editField);
        m_editField->show();
    }
    else if (m_editField)
    {
        setFocusProxy(nullptr);
        m_preedit.clear();
        m_editField->clear();
        m_editField->hide();
    }
    m_popup->setInlineEditing(editable);
    if (keepFocus)
        setFocus(Qt::OtherFocusReason);
    m_lastPopupGeometry = {};
    rebuildPopup();
    updateGeometry();
    updateFocusFrame();
    update();
    Q_EMIT editableChanged(m_editable);
}

bool AntSelect::eventFilter(QObject* watched, QEvent* event)
{
    if (watched != m_editField || !m_editable)
        return QWidget::eventFilter(watched, event);

    switch (event->type())
    {
    case QEvent::FocusIn:
        updateFocusFrame();
        update();
        break;
    case QEvent::FocusOut:
        if (static_cast<QFocusEvent*>(event)->reason() != Qt::PopupFocusReason)
            setOpen(false);
        updateFocusFrame();
        update();
        break;
    case QEvent::MouseButtonPress:
        if (static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
            setOpen(true);
        break;
    case QEvent::InputMethod:
        // QLineEdit owns composition. Do not filter or commit an option
        // until the input method delivers committed text via textChanged.
        m_preedit = static_cast<QInputMethodEvent*>(event)->preeditString();
        layoutEditor();
        if (m_selectMode != Ant::SelectMode::Single)
            updateGeometry();
        update();
        break;
    case QEvent::KeyPress:
    {
        auto* key = static_cast<QKeyEvent*>(event);
        const int code = key->key();
        if (code == Qt::Key_Tab || code == Qt::Key_Backtab)
        {
            setOpen(false);
            break;
        }
        if (code == Qt::Key_Up || code == Qt::Key_Down || code == Qt::Key_Return
            || code == Qt::Key_Enter || code == Qt::Key_Escape
            || (code == Qt::Key_Backspace && m_editField->text().isEmpty()))
        {
            if (m_preedit.isEmpty())
                keyPressEvent(key);
            return true;
        }
        break;
    }
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

bool AntSelect::isLoading() const { return m_loading; }

void AntSelect::setLoading(bool loading)
{
    if (m_loading == loading)
    {
        return;
    }
    m_loading = loading;
    m_loadingSpinner.setRunning(m_loading);
    update();
    Q_EMIT loadingChanged(m_loading);
}

bool AntSelect::popupMatchSelectWidth() const { return m_popupMatchSelectWidth; }

void AntSelect::setPopupMatchSelectWidth(bool match)
{
    if (m_popupMatchSelectWidth == match)
        return;
    m_popupMatchSelectWidth = match;
    rebuildPopup();
    Q_EMIT popupMatchSelectWidthChanged(match);
}

int AntSelect::popupWidth() const { return m_popupWidth; }

void AntSelect::setPopupWidth(int width)
{
    width = qBound(0, width, QWIDGETSIZE_MAX - 2 * AntSelectPopup::ShadowMargin);
    if (m_popupWidth == width)
        return;
    m_popupWidth = width;
    rebuildPopup();
    Q_EMIT popupWidthChanged(width);
}

QWidget* AntSelect::popupFooterWidget() const { return m_popupFooter.data(); }

int AntSelect::popupFooterHeight() const
{
    if (!m_popupFooter)
        return 0;
    return qBound(m_popupFooter->minimumHeight(), m_popupFooter->sizeHint().height(),
                  m_popupFooter->maximumHeight()) + antTheme->tokens().paddingXXS;
}

void AntSelect::setPopupFooterWidget(QWidget* footer)
{
    if (footer == m_popupFooter || (footer && (footer == this || footer->isAncestorOf(this)
                                               || isAncestorOf(footer) || footer == m_popup)))
        return;
    disconnect(m_popupFooterDestroyed);
    if (m_popupFooter)
    {
        m_popup->layout()->removeWidget(m_popupFooter);
        m_popupFooter->hide();
        m_popupFooter->deleteLater();
    }
    m_popupFooter = footer;
    if (footer)
    {
        m_popup->layout()->addWidget(footer);
        footer->show();
        m_popupFooterDestroyed = connect(footer, &QObject::destroyed, this, [this]() {
            m_popupFooter.clear();
            QTimer::singleShot(0, this, &AntSelect::rebuildPopup);
        });
    }
    rebuildPopup();
}

bool AntSelect::isOpen() const { return m_open; }

void AntSelect::setOpen(bool open)
{
    if (m_open == open || (open && !isEnabled()))
    {
        return;
    }

    m_open = open;
    m_popup->watchOutsideClicks(m_editable && open);
    updateFocusFrame();

    if (m_open)
    {
        // Restore the anchor even when the previous leave animation was interrupted.
        AntPopupMotion::stop(m_popup);
        if (m_popup->geometry() != m_lastPopupGeometry)
            m_lastPopupGeometry = {};
        m_highlightedIndex = m_editable && m_editField && !m_editField->text().isEmpty() ? -1 : m_currentIndex;
        rebuildPopup();
        updatePopupGeometry();
        const bool above = m_lastPopupGeometry.top() + AntSelectPopup::ShadowMargin < mapToGlobal(QPoint()).y();
        AntPopupMotion::show(m_popup, above ? AntPopupMotion::Placement::Top : AntPopupMotion::Placement::Bottom);
        if (m_editable && m_editField)
            m_editField->setFocus(Qt::PopupFocusReason);
    }
    else
    {
        m_pressed = false;
        if (m_editField)
        {
            const QSignalBlocker blocker(m_editField);
            m_preedit.clear();
            m_editField->clear();
            layoutEditor();
            if (m_selectMode != Ant::SelectMode::Single)
                updateGeometry();
        }
        if (m_popup->isVisible())
        {
            const bool above = m_lastPopupGeometry.top() + AntSelectPopup::ShadowMargin < mapToGlobal(QPoint()).y();
            AntPopupMotion::hide(m_popup, above ? AntPopupMotion::Placement::Top : AntPopupMotion::Placement::Bottom);
        }
    }

    update();
    Q_EMIT openChanged(m_open);
}

int AntSelect::currentIndex() const { return m_currentIndex; }

void AntSelect::setCurrentIndex(int index)
{
    if (index < -1 || index >= m_options.size())
    {
        return;
    }
    if (index >= 0 && m_options.at(index).disabled)
    {
        return;
    }
    if (m_currentIndex == index)
    {
        return;
    }

    const int oldCurrentIndex = m_currentIndex;
    const int oldHighlightedIndex = m_highlightedIndex;
    m_currentIndex = index;
    m_highlightedIndex = index;
    if (m_open)
    {
        if (visibleRowForOption(index) < 0 || !isOptionEnabled(index))
            m_highlightedIndex = nextEnabledIndex(-1, 1);
        ensureHighlightVisible();
    }
    updatePopupOptionRows(QList<int>{oldCurrentIndex, oldHighlightedIndex, m_currentIndex});
    update();
    Q_EMIT currentIndexChanged(m_currentIndex);
    Q_EMIT currentTextChanged(currentText());
    Q_EMIT currentValueChanged(currentValue());
}

void AntSelect::setCurrentText(const QString& text)
{
    const int index = findText(text);
    if (index >= 0)
    {
        setCurrentIndex(index);
        return;
    }

    if (m_editable && m_editField)
    {
        m_editField->setText(text);
    }
}

QString AntSelect::currentText() const
{
    if (m_currentIndex < 0 || m_currentIndex >= m_options.size())
    {
        return QString();
    }
    return m_options.at(m_currentIndex).label;
}

QVariant AntSelect::currentValue() const
{
    if (m_currentIndex < 0 || m_currentIndex >= m_options.size())
    {
        return QVariant();
    }
    return m_options.at(m_currentIndex).value;
}

void AntSelect::setCurrentValue(const QVariant& value)
{
    setCurrentIndex(findData(value));
}

QVariant AntSelect::currentData(int role) const
{
    return itemData(m_currentIndex, role);
}

int AntSelect::count() const { return m_options.size(); }

AntSelectOption AntSelect::optionAt(int index) const
{
    if (index < 0 || index >= m_options.size())
    {
        return {};
    }
    return m_options.at(index);
}

void AntSelect::addOption(const QString& label, const QVariant& value, bool disabled)
{
    m_options.push_back({label, value.isValid() ? value : QVariant(label), disabled});
    rebuildPopup();
    if (m_currentIndex == -1 && !disabled && m_selectMode == Ant::SelectMode::Single)
    {
        setCurrentIndex(m_options.size() - 1);
        return;
    }
    update();
}

void AntSelect::addOptions(const QStringList& labels)
{
    if (labels.isEmpty())
        return;

    const int first = count();
    for (const QString& label : labels)
    {
        m_options.append({label, label, false});
    }
    rebuildPopup();
    if (m_currentIndex == -1 && m_selectMode == Ant::SelectMode::Single)
        setCurrentIndex(first);
    else
        update();
}

void AntSelect::clearOptions()
{
    const bool hadSelection = !m_selectedIndices.isEmpty();
    m_selectedIndices.clear();
    m_options.clear();
    m_currentIndex = -1;
    m_highlightedIndex = -1;
    rebuildPopup();
    update();
    Q_EMIT currentIndexChanged(m_currentIndex);
    Q_EMIT currentTextChanged(QString());
    Q_EMIT currentValueChanged(QVariant());
    if (hadSelection)
        Q_EMIT selectionChanged({});
}

void AntSelect::setOptionText(int index, const QString& text)
{
    setItemText(index, text);
}

void AntSelect::removeOption(int index)
{
    removeItem(index);
}

QVariant AntSelect::optionData(int index, int role) const
{
    return itemData(index, role);
}

void AntSelect::addItem(const QString& text, const QVariant& userData)
{
    addOption(text, userData);
}

void AntSelect::addItems(const QStringList& texts)
{
    addOptions(texts);
}

void AntSelect::insertItem(int index, const QString& text, const QVariant& userData)
{
    index = qBound(0, index, m_options.size());
    const bool shouldSelectInserted = m_currentIndex == -1 && m_selectMode == Ant::SelectMode::Single;

    m_options.insert(index, {text, userData.isValid() ? userData : QVariant(text), false});
    for (int& selectedIndex : m_selectedIndices)
    {
        if (selectedIndex >= index)
        {
            ++selectedIndex;
        }
    }
    if (m_currentIndex >= index)
    {
        ++m_currentIndex;
    }
    if (m_highlightedIndex >= index)
    {
        ++m_highlightedIndex;
    }
    rebuildPopup();
    if (shouldSelectInserted)
    {
        setCurrentIndex(index);
        return;
    }

    update();
}

void AntSelect::insertItems(int index, const QStringList& texts)
{
    index = qBound(0, index, m_options.size());
    for (const QString& text : texts)
    {
        insertItem(index, text);
        ++index;
    }
}

void AntSelect::removeItem(int index)
{
    if (index < 0 || index >= m_options.size())
    {
        return;
    }

    const int oldCurrentIndex = m_currentIndex;
    const QString oldCurrentText = currentText();
    const QVariant oldCurrentValue = currentValue();
    const QList<QVariant> oldSelectedValues = selectedValues();

    m_options.removeAt(index);

    QList<int> adjustedSelectedIndices;
    adjustedSelectedIndices.reserve(m_selectedIndices.size());
    for (int selectedIndex : m_selectedIndices)
    {
        if (selectedIndex == index)
        {
            continue;
        }
        adjustedSelectedIndices.append(selectedIndex > index ? selectedIndex - 1 : selectedIndex);
    }
    m_selectedIndices = adjustedSelectedIndices;

    if (m_currentIndex == index)
    {
        m_currentIndex = -1;
    }
    else if (m_currentIndex > index)
    {
        --m_currentIndex;
    }

    if (m_highlightedIndex == index)
    {
        m_highlightedIndex = -1;
    }
    else if (m_highlightedIndex > index)
    {
        --m_highlightedIndex;
    }

    rebuildPopup();
    update();

    if (oldCurrentIndex != m_currentIndex)
    {
        Q_EMIT currentIndexChanged(m_currentIndex);
    }
    if (oldCurrentText != currentText())
    {
        Q_EMIT currentTextChanged(currentText());
    }
    if (oldCurrentValue != currentValue())
    {
        Q_EMIT currentValueChanged(currentValue());
    }
    if (oldSelectedValues != selectedValues())
    {
        Q_EMIT selectionChanged(selectedValues());
    }
}

QString AntSelect::itemText(int index) const
{
    if (index < 0 || index >= m_options.size())
    {
        return QString();
    }
    return m_options.at(index).label;
}

void AntSelect::setItemText(int index, const QString& text)
{
    if (index < 0 || index >= m_options.size() || m_options.at(index).label == text)
    {
        return;
    }

    m_options[index].label = text;
    if (m_selectedIndices.contains(index))
    {
        layoutEditor();
        updateGeometry();
    }
    rebuildPopup();
    update();
    if (m_currentIndex == index)
    {
        Q_EMIT currentTextChanged(currentText());
    }
}

QVariant AntSelect::itemData(int index, int role) const
{
    if (index < 0 || index >= m_options.size())
    {
        return QVariant();
    }
    if (role == Qt::DisplayRole || role == Qt::EditRole)
    {
        return m_options.at(index).label;
    }
    return m_options.at(index).value;
}

void AntSelect::setItemData(int index, const QVariant& value, int role)
{
    if (index < 0 || index >= m_options.size())
    {
        return;
    }
    if (role == Qt::DisplayRole || role == Qt::EditRole)
    {
        setItemText(index, value.toString());
        return;
    }
    if (m_options.at(index).value == value)
    {
        return;
    }

    m_options[index].value = value;
    rebuildPopup();
    update();
    if (m_currentIndex == index)
    {
        Q_EMIT currentValueChanged(currentValue());
    }
}

int AntSelect::findText(const QString& text, Qt::MatchFlags flags) const
{
    for (int i = 0; i < m_options.size(); ++i)
    {
        if (antSelectTextMatches(m_options.at(i).label, text, flags))
        {
            return i;
        }
    }
    return -1;
}

int AntSelect::findData(const QVariant& data, int role, Qt::MatchFlags flags) const
{
    for (int i = 0; i < m_options.size(); ++i)
    {
        if (antSelectDataMatches(itemData(i, role), data, flags))
        {
            return i;
        }
    }
    return -1;
}

void AntSelect::clear()
{
    clearOptions();
}

int AntSelect::maxVisibleItems() const { return m_maxVisibleItems; }

void AntSelect::setMaxVisibleItems(int count)
{
    count = std::max(1, count);
    if (m_maxVisibleItems == count)
    {
        return;
    }
    m_maxVisibleItems = count;
    rebuildPopup();
    Q_EMIT maxVisibleItemsChanged(m_maxVisibleItems);
}

qreal AntSelect::arrowRotation() const { return m_arrowRotation; }

void AntSelect::setArrowRotation(qreal rotation)
{
    m_arrowRotation = rotation;
    update();
}

bool AntSelect::isHoveredState() const { return m_hovered; }

bool AntSelect::isPressedState() const { return m_pressed; }

int AntSelect::loadingAngle() const { return m_loadingSpinner.angle(); }

QSize AntSelect::sizeHint() const
{
    metrics();
    QSize hint = m_metricsCache.sizeHint;
    // A Fixed vertical policy caps QBoxLayout at the size hint even when
    // heightForWidth() requests more rows. Keep that cap in sync on resize.
    if (m_selectMode != Ant::SelectMode::Single)
        hint.setHeight(layoutTags(isVisible() || testAttribute(Qt::WA_Resized) ? width() : hint.width()));
    return hint;
}

QSize AntSelect::minimumSizeHint() const
{
    metrics();
    return m_metricsCache.minimumSizeHint;
}

int AntSelect::heightForWidth(int availableWidth) const
{
    return m_selectMode == Ant::SelectMode::Single ? -1 : layoutTags(availableWidth);
}

// Measuring, painting and removing a tag all use the same geometry. The overflow
// counter participates in wrapping but has no close button.
int AntSelect::layoutTags(int availableWidth, QList<TagLayout>* tags, QRect* editor) const
{
    const Metrics m = metrics();
    const auto& token = antTheme->tokens();
    const int gap = token.paddingXXS;
    const int tagHeight = m.height - 2 * gap;
    const int left = token.paddingXS + token.lineWidth;
    const int right = gap + token.lineWidth;
    const int icon = qMax(1, token.fontSizeSM - 2 * token.lineWidth);
    const int end = availableWidth - m.paddingX - token.fontSizeSM - gap;
    const int startX = m_prefixIconName.isEmpty() ? gap : m.paddingX + prefixWidth();
    if (end <= startX + left + right || tagHeight <= 0)
        return m.height;
    const QFontMetricsF fm(AntStyleBase::withPixelSize(font(), m.fontSize));
    const int count = m_selectedIndices.size();
    int shown = m_maxTagCount > 0 ? qMin(count, m_maxTagCount) : count;
    const auto overflowLabel = [count](int visible) {
        return QStringLiteral("+ %1 ...").arg(count - visible);
    };
    if (m_responsiveTagCount && shown)
    {
        const int inset = left + (isEnabled() ? gap + icon + right : left);
        qreal used = startX;
        if (m_editable && m_editField)
            used += fm.horizontalAdvance(m_editField->text() + m_preedit) + gap + 5;
        int fit = 0;
        for (int i = 1; i <= shown; ++i)
        {
            used += fm.horizontalAdvance(m_options.at(m_selectedIndices.at(i - 1)).label) + inset;
            if (used > end)
                break;
            if (i == count || used + gap + fm.horizontalAdvance(overflowLabel(i)) + 2 * left <= end)
                fit = i;
            used += gap;
        }
        shown = fit;
    }
    qreal x = startX;
    int y = gap;
    for (int i = 0; i < shown + int(shown < count); ++i)
    {
        const int index = i < shown ? m_selectedIndices.at(i) : -1;
        const QString text = index < 0 ? overflowLabel(shown)
                                       : m_options.at(index).label;
        const bool closable = index >= 0 && isEnabled();
        const int inset = left + (closable ? gap + icon + right : left);
        const qreal w = qMin<qreal>(end - startX, fm.horizontalAdvance(text) + inset);
        if (x > startX && x + w > end)
        {
            x = startX;
            y += tagHeight + gap;
        }
        if (tags)
        {
            const QRectF rect(x, y, w, tagHeight);
            if (rect.bottom() > height())
                break;
            const QRectF close = closable && w >= icon + right
                ? QRectF(rect.right() - right - icon, rect.center().y() - icon / 2.0, icon, icon)
                : QRectF();
            tags->append({rect, close, fm.elidedText(text, Qt::ElideRight, w - inset), index});
        }
        x += w + gap;
    }
    if (m_editable && m_editField)
    {
        const int inset = 2; // QLineEdit's native horizontal text margin.
        const qreal ideal = fm.horizontalAdvance(m_editField->text() + m_preedit) + 2 * inset + 1;
        if (x > startX && x + ideal > end)
        {
            x = startX;
            y += tagHeight + gap;
        }
        if (editor)
        {
            const int start = count ? qMax(startX, qCeil(x) - inset) : m.paddingX + prefixWidth() - inset;
            *editor = QRect(start, y, qMax(1, end - start), tagHeight);
        }
    }
    return y + tagHeight + gap;
}

void AntSelect::layoutEditor()
{
    if (!m_editable || !m_editField)
        return;
    const auto m = metrics();
    m_editField->setFont(AntStyleBase::withPixelSize(font(), m.fontSize));
    QRect box;
    if (m_selectMode == Ant::SelectMode::Single)
    {
        const int inset = m.paddingX + prefixWidth() - 2;
        box = rect().adjusted(inset, 1, -(m.arrowWidth + m.paddingX), -1);
    }
    else
        layoutTags(width(), nullptr, &box);
    m_editField->setGeometry(box);
}

bool AntSelect::isSearching() const
{
    return m_editable && m_editField && (!m_editField->text().isEmpty() || !m_preedit.isEmpty());
}

void AntSelect::enterEvent(AntEnterEvent* event)
{
    m_hovered = true;
    updateFocusFrame();
    update();
    QWidget::enterEvent(event);
}

void AntSelect::leaveEvent(QEvent* event)
{
    m_hovered = false;
    updateFocusFrame();
    m_pressed = false;
    update();
    QWidget::leaveEvent(event);
}

void AntSelect::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && isEnabled())
    {
        const Metrics m = metrics();
        if (canClear() && clearButtonRect(m).contains(antEventPosition(event)))
        {
            clearSelection();
            event->accept();
            return;
        }

        if (m_selectMode != Ant::SelectMode::Single)
        {
            QList<TagLayout> tags;
            layoutTags(width(), &tags);
            for (const TagLayout& tag : std::as_const(tags))
            {
                if (!tag.closeRect.isEmpty() && tag.closeRect.adjusted(-2, -2, 2, 2).contains(antEventPosition(event)))
                {
                    event->accept();
                    removeSelectedIndex(tag.index);
                    return;
                }
            }
        }

        m_pressed = true;
        setFocus(Qt::MouseFocusReason);
        setOpen(!m_open);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntSelect::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_pressed)
    {
        m_pressed = false;
        event->accept();
        update();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AntSelect::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    layoutEditor();
    if (m_selectMode != Ant::SelectMode::Single && event->oldSize().width() != width())
        updateGeometry();
    if (m_open)
        updatePopupGeometry();
}

void AntSelect::keyPressEvent(QKeyEvent* event)
{
    if (!isEnabled())
    {
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_editable && m_editField && !event->text().isEmpty()
        && event->text().at(0).isPrint() && event->key() != Qt::Key_Space
        && !(event->modifiers() & (Qt::ControlModifier | Qt::MetaModifier | Qt::AltModifier)))
    {
        m_editField->insert(event->text());
        event->accept();
        return;
    }

    switch (event->key())
    {
    case Qt::Key_Space:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_selectMode == Ant::SelectMode::Tags && m_editField && !m_editField->text().trimmed().isEmpty())
        {
            if (!atSelectionLimit())
            {
                addTag(m_editField->text().trimmed());
                m_editField->clear();
            }
            event->accept();
            return;
        }
        if (m_open && m_highlightedIndex >= 0)
        {
            if (m_selectMode != Ant::SelectMode::Single)
            {
                toggleOptionFromPopup(m_highlightedIndex);
            }
            else
            {
                selectOptionFromPopup(m_highlightedIndex);
            }
        }
        else
        {
            setOpen(true);
        }
        event->accept();
        return;
    case Qt::Key_Escape:
        setOpen(false);
        event->accept();
        return;
    case Qt::Key_Down:
        // The first down arrow opens at the selected option. Only a subsequent
        // key moves the highlight, so Down + Enter keeps the current value.
        if (m_open)
            setHighlightedIndex(nextEnabledIndex(m_highlightedIndex, 1));
        else
            setOpen(true);
        event->accept();
        return;
    case Qt::Key_Up:
        if (m_open)
            setHighlightedIndex(nextEnabledIndex(m_highlightedIndex, -1));
        event->accept();
        return;
    case Qt::Key_Backspace:
        if (m_selectMode != Ant::SelectMode::Single && (!m_editField || m_editField->text().isEmpty()) && !m_selectedIndices.isEmpty())
        {
            removeSelectedIndex(m_selectedIndices.last());
            event->accept();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
}

void AntSelect::focusInEvent(QFocusEvent* event)
{
    update();
    QWidget::focusInEvent(event);
    updateFocusFrame();
}

void AntSelect::focusOutEvent(QFocusEvent* event)
{
    if (!m_popup->isVisible())
    {
        setOpen(false);
    }
    update();
    QWidget::focusOutEvent(event);
    updateFocusFrame();
}

void AntSelect::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        updateCursor();
        if (!isEnabled())
        {
            m_pressed = false;
            m_hovered = false;
            setOpen(false);
        }
        updateFocusFrame();
        updateGeometry();
        update();
    }
    else if (event->type() == QEvent::FontChange)
    {
        invalidateMetricsCache();
        layoutEditor();
        updateGeometry();
        update();
    }
    QWidget::changeEvent(event);
}

AntSelect::Metrics AntSelect::metrics() const
{
    if (m_metricsCache.valid)
    {
        return m_metricsCache.metrics;
    }

    const auto& token = antTheme->tokens();
    Metrics m;
    m.height = token.controlHeight;
    m.fontSize = token.fontSize;
    m.radius = token.borderRadius;
    m.paddingX = token.paddingSM;
    // Ant Design's showArrowPaddingInlineEnd includes both suffix and gap.
    m.arrowWidth = qCeil(token.fontSize * 1.25);
    m.optionHeight = token.controlHeight;

    if (m_size == Ant::Size::Large)
    {
        m.height = token.controlHeightLG;
        m.fontSize = token.fontSizeLG;
        m.radius = token.borderRadiusLG;
    }
    else if (m_size == Ant::Size::Small)
    {
        m.height = token.controlHeightSM;
        m.radius = token.borderRadiusSM;
        m.paddingX = token.paddingXS;
    }
    m_metricsCache.metrics = m;
    m_metricsCache.sizeHint = QSize(220, m.height);
    m_metricsCache.minimumSizeHint = QSize(96, m.height);
    m_metricsCache.valid = true;
    ++m_metricsResolveCount;
    ++m_sizeHintResolveCount;
    syncSelectPerfCounters();
    return m_metricsCache.metrics;
}

QRectF AntSelect::controlRect() const
{
    return QRectF(rect());
}

QRectF AntSelect::clearButtonRect(const Metrics& metrics) const
{
    const QRectF control = controlRect();
    const qreal size = std::min<qreal>(antTheme->tokens().fontSizeSM, control.height() - 2);
    return QRectF(control.right() - metrics.paddingX - size, control.center().y() - size / 2.0, size, size);
}

QColor AntSelect::borderColor() const
{
    if (!isEnabled() && m_variant == Ant::Variant::Underlined)
        return AntFieldStyle::borderColor(m_status, true, false, false);
    return AntFieldStyle::borderColor(m_status, isEnabled(), m_hovered, hasFocus() || m_open);
}

QColor AntSelect::backgroundColor() const
{
    return AntFieldStyle::backgroundColor(m_variant, m_status, isEnabled(), m_hovered, hasFocus() || m_open);
}

void AntSelect::updateEditFieldPalette()
{
    if (!m_editField)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    QPalette palette = m_editField->palette();
    palette.setColor(QPalette::Base, Qt::transparent);
    palette.setColor(QPalette::Window, Qt::transparent);
    palette.setColor(QPalette::Text, isEnabled() ? token.colorText : token.colorTextDisabled);
    palette.setColor(QPalette::WindowText, isEnabled() ? token.colorText : token.colorTextDisabled);
    palette.setColor(QPalette::Highlight, AntFieldStyle::selectionBackground());
    palette.setColor(QPalette::HighlightedText, token.colorText);
    // The style draws the current value or placeholder behind the native caret.
    palette.setColor(QPalette::PlaceholderText, Qt::transparent);
    if (m_editField->palette() != palette)
    {
        m_editField->setPalette(palette);
    }
    if (m_editField->hasFrame())
    {
        m_editField->setFrame(false);
    }
    m_editField->setAttribute(Qt::WA_TranslucentBackground, true);
    m_editField->setAutoFillBackground(false);
    layoutEditor();
}

void AntSelect::rebuildPopup()
{
    if (!m_open)
    {
        return;
    }
    ++m_popupRebuildCount;
    const int padding = antTheme->tokens().paddingXXS;

    const QString filter = m_editable && m_editField ? m_editField->text() : QString();
    m_visiblePopupIndices.clear();
    m_visiblePopupIndices.reserve(m_options.size());
    m_measuredPopupWidth = 0;
    const bool measure = !m_popupMatchSelectWidth && !m_popupWidth;
    const bool preferPrefix = m_selectMode == Ant::SelectMode::Single && m_currentIndex >= 0
                              && !filter.isEmpty() && m_highlightedIndex < 0;
    const auto field = metrics();
    const QFontMetrics optionFont(AntStyleBase::withPixelSize(font(), field.fontSize));
    for (int i = 0; i < m_options.size(); ++i)
    {
        if (filter.isEmpty() || m_options.at(i).label.contains(filter, Qt::CaseInsensitive))
        {
            m_visiblePopupIndices.append(i);
            // Single-select prefers a value prefix over an earlier substring
            // match, without filtering the other matching labels out.
            if (preferPrefix && m_highlightedIndex < 0 && isOptionEnabled(i)
                && m_options.at(i).value.toString().startsWith(filter))
                m_highlightedIndex = i;
            if (measure)
            {
                const int space = field.paddingX * 2 + field.arrowWidth + padding * 2;
                m_measuredPopupWidth = qMax(m_measuredPopupWidth, optionFont.horizontalAdvance(m_options.at(i).label) + space);
            }
        }
    }

    auto* scroll = m_popup->scrollBar();
    {
        const QSignalBlocker blocker(scroll);
        int capacity = m_maxVisibleItems;
        if (const auto* display = screen())
        {
            const QRect area = display->availableGeometry();
            const int top = mapToGlobal(QPoint()).y();
            // Before a host is shown its default geometry is unrelated to the eventual trigger.
            const int space = isVisible() ? qMax(top - area.top(), area.bottom() + 1 - top - height())
                                          : area.height() - AntSelectPopup::ShadowMargin;
            const int rows = (space - 3 * padding - AntSelectPopup::ShadowMargin - popupFooterHeight()) / metrics().optionHeight;
            capacity = qBound(1, rows, capacity);
        }
        scroll->setPageStep(capacity);
        scroll->setRange(0, std::max(0, visiblePopupOptionCount() - capacity));
        scroll->setVisible(scroll->maximum() > 0);
        if (visibleRowForOption(m_highlightedIndex) < 0 || !isOptionEnabled(m_highlightedIndex))
        {
            scroll->setValue(0);
            m_highlightedIndex = nextEnabledIndex(-1, 1);
        }
        ensureHighlightVisible();
    }
    bindPopupRows();
    m_popup->update();
    syncSelectPerfCounters();
    updatePopupGeometry();
}

void AntSelect::bindPopupRows()
{
    if (!m_open)
        return;
    // Reuse a window of widgets. Scrolling only rebinds the visible slice.
    const int first = m_popup->scrollBar()->value();
    const int rows = std::min(visiblePopupOptionCount(), m_popup->scrollBar()->pageStep());
    const int highlightedRow = visibleRowForOption(m_highlightedIndex);
    if (highlightedRow < first || highlightedRow >= first + rows)
    {
        m_highlightedIndex = -1;
    }

    const int rowHeight = metrics().optionHeight;
    while (m_popupOptionWidgets.size() < rows)
    {
        auto* option = new AntSelectOptionWidget(this, -1, m_popup);
        m_popupOptionWidgets.append(option);
        m_popup->rows()->addWidget(option);
        ++m_popupRowCreateCount;
    }
    for (int row = 0; row < rows; ++row)
    {
        const int index = m_visiblePopupIndices.at(first + row);
        auto* option = m_popupOptionWidgets.at(row);
        option->setIndex(index);
        option->setFixedHeight(rowHeight);
        option->setEnabled(isOptionEnabled(index));
        option->show();
    }
    for (int row = rows; row < m_popupOptionWidgets.size(); ++row)
    {
        m_popupOptionWidgets.at(row)->hide();
    }
}

int AntSelect::visibleRowForOption(int index) const
{
    const auto begin = m_visiblePopupIndices.cbegin();
    const auto end = m_visiblePopupIndices.cend();
    const auto it = std::lower_bound(begin, end, index);
    return it != end && *it == index ? static_cast<int>(it - begin) : -1;
}

void AntSelect::ensureHighlightVisible()
{
    const int row = visibleRowForOption(m_highlightedIndex);
    if (row < 0)
        return;
    auto* scroll = m_popup->scrollBar();
    if (row < scroll->value())
        scroll->setValue(row);
    else if (row - scroll->value() >= scroll->pageStep())
        scroll->setValue(row - scroll->pageStep() + 1);
}

void AntSelect::updatePopupGeometry()
{
    if (!m_popup)
    {
        return;
    }

    const Metrics m = metrics();
    const int optionCount = visiblePopupOptionCount();
    const int visibleCount = std::min(std::max(1, optionCount), m_popup->scrollBar()->pageStep());
    constexpr int shadow = AntSelectPopup::ShadowMargin;
    const int padding = antTheme->tokens().paddingXXS;
    const int panelHeight = optionCount ? visibleCount * m.optionHeight + padding * 2
                                        : AntSelectPopup::emptyPanelHeight();
    const int popupHeight = panelHeight + shadow * 2 + popupFooterHeight();
    const int panelWidth = qMax(width(), m_popupWidth > 0 ? m_popupWidth : m_measuredPopupWidth);
    const QPoint anchor = mapToGlobal(QPoint());
    QRect nextGeometry(anchor.x() - shadow, anchor.y() + height() + padding - shadow,
                       panelWidth + shadow * 2, popupHeight);
    if (const auto* display = screen())
    {
        const QRect area = display->availableGeometry();
        nextGeometry.setWidth(qMin(nextGeometry.width(), area.width()));
        nextGeometry.moveLeft(qBound(area.left(), nextGeometry.left(), area.right() + 1 - nextGeometry.width()));
        if (nextGeometry.bottom() > area.bottom())
            nextGeometry.moveTop(anchor.y() - padding + shadow - popupHeight);
        const int maxTop = qMax(area.top(), area.bottom() + 1 - popupHeight);
        nextGeometry.moveTop(qBound(area.top(), nextGeometry.top(), maxTop));
    }
    nextGeometry = m_popup->setShadowBounds(nextGeometry, QRect(anchor, rect().size()), padding);
    if (m_lastPopupGeometry == nextGeometry)
    {
        ++m_popupGeometrySkipCount;
        syncSelectPerfCounters();
        return;
    }

    if (m_open && m_popup->isVisible() && m_lastPopupGeometry.topLeft() != nextGeometry.topLeft())
        AntPopupMotion::stop(m_popup);
    m_popup->setGeometry(nextGeometry);
    m_lastPopupGeometry = nextGeometry;
    ++m_popupGeometryApplyCount;
    syncSelectPerfCounters();
}

void AntSelect::selectOptionFromPopup(int index)
{
    if (index < 0 || index >= m_options.size() || m_options.at(index).disabled)
    {
        return;
    }

    setCurrentIndex(index);
    setOpen(false);
    Q_EMIT optionSelected(m_currentIndex, currentValue());
    Q_EMIT activated(m_currentIndex);
    Q_EMIT textActivated(currentText());
}

void AntSelect::setHighlightedIndex(int index)
{
    if (m_highlightedIndex == index || index < -1 || index >= m_options.size())
    {
        return;
    }
    if (index >= 0 && !isOptionEnabled(index))
    {
        return;
    }

    const int oldHighlightedIndex = m_highlightedIndex;
    m_highlightedIndex = index;
    ensureHighlightVisible();
    updatePopupOptionRows(QList<int>{oldHighlightedIndex, m_highlightedIndex});
    if (m_highlightedIndex >= 0)
    {
        Q_EMIT highlighted(m_highlightedIndex);
        Q_EMIT textHighlighted(m_options.at(m_highlightedIndex).label);
    }
}

int AntSelect::visiblePopupOptionCount() const
{
    return m_visiblePopupIndices.size();
}

void AntSelect::updatePopupOptionRows(const QList<int>& indices)
{
    if (!m_open)
    {
        return;
    }

    if (!isOptionEnabled(m_highlightedIndex))
        m_highlightedIndex = -1;

    int updatedRows = 0;
    for (AntSelectOptionWidget* option : m_popupOptionWidgets)
    {
        if (!option || !option->isVisible())
        {
            continue;
        }
        const bool enabled = isOptionEnabled(option->index());
        if (enabled != option->isEnabled() || indices.contains(option->index()))
        {
            option->setEnabled(enabled);
            option->update();
            ++updatedRows;
        }
    }

    if (updatedRows > 0)
    {
        m_popupRowUpdateCount += updatedRows;
        syncSelectPerfCounters();
    }
}

void AntSelect::invalidateMetricsCache() const
{
    m_metricsCache.valid = false;
    syncSelectPerfCounters();
}

void AntSelect::syncSelectPerfCounters() const
{
    auto* self = const_cast<AntSelect*>(this);
    self->setProperty("antSelectMetricsResolveCount", m_metricsResolveCount);
    self->setProperty("antSelectSizeHintResolveCount", m_sizeHintResolveCount);
    self->setProperty("antSelectPopupRebuildCount", m_popupRebuildCount);
    self->setProperty("antSelectPopupRowCreateCount", m_popupRowCreateCount);
    self->setProperty("antSelectPopupGeometryApplyCount", m_popupGeometryApplyCount);
    self->setProperty("antSelectPopupGeometrySkipCount", m_popupGeometrySkipCount);
    self->setProperty("antSelectPopupRowUpdateCount", m_popupRowUpdateCount);
}

int AntSelect::nextEnabledIndex(int start, int direction) const
{
    const int rows = visiblePopupOptionCount();
    int row = visibleRowForOption(start);
    if (row < 0)
    {
        row = m_popup->scrollBar()->value() + (direction > 0 ? -1 : std::min(rows, m_popup->scrollBar()->pageStep()));
    }
    for (int i = 0; i < rows; ++i)
    {
        row += direction;
        if (row < 0)
            row = rows - 1;
        else if (row >= rows)
            row = 0;
        const int index = m_visiblePopupIndices.at(row);
        if (isOptionEnabled(index))
            return index;
    }
    return -1;
}

void AntSelect::updateFocusFrame()
{
    AntFieldStyle::transition(m_frameTransition, this, m_hovered, hasFocus() || m_open);
    const auto& token = antTheme->tokens();
    const QColor fill = m_status == Ant::Status::Error ? token.colorErrorBg
        : m_status == Ant::Status::Warning ? token.colorWarningBg : token.colorPrimaryBg;
    AntFocusRing::sync(m_focusRing, this, (hasFocus() || m_open) && m_variant == Ant::Variant::Outlined,
                       metrics().radius, fill);
}

void AntSelect::updateCursor()
{
    setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

bool AntSelect::canClear() const
{
    if (m_selectMode != Ant::SelectMode::Single)
    {
        return isEnabled() && m_allowClear && m_hovered && !m_loading && !m_selectedIndices.isEmpty();
    }
    return isEnabled() && m_allowClear && m_hovered && !m_loading && m_currentIndex >= 0;
}

Ant::SelectMode AntSelect::selectMode() const { return m_selectMode; }

void AntSelect::setSelectMode(Ant::SelectMode mode)
{
    if (m_selectMode == mode)
    {
        return;
    }
    const bool wasSingle = m_selectMode == Ant::SelectMode::Single;
    m_selectMode = mode;
    QSizePolicy policy = sizePolicy();
    policy.setHeightForWidth(mode != Ant::SelectMode::Single);
    setSizePolicy(policy);
    if (m_selectMode == Ant::SelectMode::Single)
    {
        m_selectedIndices.clear();
    }
    else if (wasSingle)
    {
        // Convert current single selection to multi
        m_selectedIndices.clear();
        if (m_currentIndex >= 0)
        {
            m_selectedIndices.append(m_currentIndex);
        }
    }
    // Tags mode requires editable field
    if (m_selectMode == Ant::SelectMode::Tags)
    {
        setEditable(true);
    }
    layoutEditor();
    rebuildPopup();
    updateGeometry();
    update();
    Q_EMIT selectModeChanged(m_selectMode);
}

int AntSelect::maxCount() const { return m_maxCount; }

void AntSelect::setMaxCount(int count)
{
    count = qMax(0, count);
    if (m_maxCount == count)
        return;
    m_maxCount = count;
    if (atSelectionLimit() && m_selectedIndices.size() > count)
        setSelectedIndices(m_selectedIndices.mid(0, count));
    else
        updatePopupOptionRows({});
    Q_EMIT maxCountChanged(m_maxCount);
}

bool AntSelect::atSelectionLimit() const
{
    return m_selectMode != Ant::SelectMode::Single && m_maxCount > 0
        && m_selectedIndices.size() >= m_maxCount;
}

bool AntSelect::isOptionEnabled(int index) const
{
    return index >= 0 && index < m_options.size() && !m_options.at(index).disabled
        && (!atSelectionLimit() || m_selectedIndices.contains(index));
}

int AntSelect::maxTagCount() const { return m_maxTagCount; }

void AntSelect::setResponsiveTagCount(bool responsive)
{
    if (m_responsiveTagCount == responsive)
        return;
    m_responsiveTagCount = responsive;
    layoutEditor();
    updateGeometry();
    update();
    Q_EMIT responsiveTagCountChanged(responsive);
}

void AntSelect::setMaxTagCount(int count)
{
    count = qMax(0, count);
    if (m_maxTagCount == count)
    {
        return;
    }
    m_maxTagCount = count;
    layoutEditor();
    updateGeometry();
    update();
    Q_EMIT maxTagCountChanged(m_maxTagCount);
}

QList<int> AntSelect::selectedIndices() const { return m_selectedIndices; }

QList<QVariant> AntSelect::selectedValues() const
{
    QList<QVariant> values;
    for (int idx : m_selectedIndices)
    {
        if (idx >= 0 && idx < m_options.size())
        {
            values.append(m_options.at(idx).value);
        }
    }
    return values;
}

QStringList AntSelect::selectedTexts() const
{
    QStringList texts;
    for (int idx : m_selectedIndices)
    {
        if (idx >= 0 && idx < m_options.size())
        {
            texts.append(m_options.at(idx).label);
        }
    }
    return texts;
}

void AntSelect::setSelectedIndices(const QList<int>& indices)
{
    const QList<int> oldSelectedIndices = m_selectedIndices;
    m_selectedIndices.clear();
    for (int idx : indices)
    {
        if (idx >= 0 && idx < m_options.size() && !m_options.at(idx).disabled && !m_selectedIndices.contains(idx))
        {
            m_selectedIndices.append(idx);
            if (atSelectionLimit())
                break;
        }
    }
    if (oldSelectedIndices == m_selectedIndices)
        return;
    if (!m_selectedIndices.isEmpty())
    {
        m_currentIndex = m_selectedIndices.last();
    }
    else
    {
        m_currentIndex = -1;
    }
    QList<int> dirtyIndices = oldSelectedIndices;
    for (int idx : m_selectedIndices)
    {
        if (!dirtyIndices.contains(idx))
        {
            dirtyIndices.append(idx);
        }
    }
    updatePopupOptionRows(dirtyIndices);
    update();
    Q_EMIT selectionChanged(selectedValues());
}

void AntSelect::addSelectedIndex(int index)
{
    if (!isOptionEnabled(index) || m_selectedIndices.contains(index))
    {
        return;
    }
    m_selectedIndices.append(index);
    m_currentIndex = index;
    updatePopupOptionRows(QList<int>{index});
    update();
    Q_EMIT selectionChanged(selectedValues());
}

void AntSelect::removeSelectedIndex(int index)
{
    if (!m_selectedIndices.contains(index))
    {
        return;
    }
    const int oldCurrentIndex = m_currentIndex;
    m_selectedIndices.removeOne(index);
    QVariant value;
    if (index >= 0 && index < m_options.size())
    {
        value = m_options.at(index).value;
    }
    m_currentIndex = m_selectedIndices.isEmpty() ? -1 : m_selectedIndices.last();
    updatePopupOptionRows(QList<int>{index, oldCurrentIndex, m_currentIndex});
    update();
    Q_EMIT tagRemoved(value);
    Q_EMIT selectionChanged(selectedValues());
}

void AntSelect::clearSelection()
{
    if (m_selectMode != Ant::SelectMode::Single)
    {
        const QList<int> oldSelectedIndices = m_selectedIndices;
        m_selectedIndices.clear();
        m_currentIndex = -1;
        updatePopupOptionRows(oldSelectedIndices);
        update();
        Q_EMIT selectionChanged(QList<QVariant>());
    }
    else
    {
        setCurrentIndex(-1);
    }
    Q_EMIT cleared();
}

void AntSelect::addTag(const QString& text)
{
    if (text.isEmpty() || atSelectionLimit())
    {
        return;
    }
    // Check if option with this label already exists
    for (int i = 0; i < m_options.size(); ++i)
    {
        if (m_options.at(i).label == text)
        {
            if (!m_selectedIndices.contains(i))
            {
                addSelectedIndex(i);
            }
            return;
        }
    }
    // Add new option and select it
    addOption(text, text);
    addSelectedIndex(m_options.size() - 1);
}

void AntSelect::toggleOptionFromPopup(int index)
{
    if (!isOptionEnabled(index))
    {
        return;
    }

    if (m_selectedIndices.contains(index))
    {
        removeSelectedIndex(index);
    }
    else
    {
        addSelectedIndex(index);
    }
    if (m_editable && m_editField)
        m_editField->clear();
}
