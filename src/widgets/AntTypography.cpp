#include "AntTypography.h"

#include "core/AntUrlPolicy.h"

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QFontMetrics>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QUrl>

#include "core/AntTheme.h"
#include "core/AntFocusRing_p.h"
#include "core/AntFont.h"
#include "styles/AntTypographyStyle.h"

namespace
{

Qt::Alignment normalizedTypographyAlignment(Qt::Alignment alignment)
{
    const Qt::Alignment horizontal = alignment & Qt::AlignHorizontal_Mask;
    const Qt::Alignment vertical = alignment & Qt::AlignVertical_Mask;
    return (horizontal == 0 ? Qt::AlignLeft : horizontal) |
           (vertical == 0 ? Qt::AlignVCenter : vertical);
}

int alignedTop(const QRect& rect, int height, Qt::Alignment alignment)
{
    if (alignment & Qt::AlignBottom)
    {
        return rect.bottom() - height + 1;
    }
    if (alignment & Qt::AlignVCenter)
    {
        return rect.top() + (rect.height() - height) / 2;
    }
    return rect.top();
}

} // namespace

AntTypography::AntTypography(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntTypographyStyle>(this);
    setMouseTracking(true);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        invalidateTypographyCaches();
        updateFocusFrame();
    });
    updateSizePolicy();
    syncTypographyPerfCounters();
}

AntTypography::AntTypography(const QString& text, QWidget* parent)
    : AntTypography(parent)
{
    m_text = text;
}

QString AntTypography::text() const { return m_text; }

void AntTypography::setText(const QString& text)
{
    if (m_text == text)
    {
        return;
    }
    m_text = text;
    invalidateTypographyCaches();
    updateGeometry();
    update();
    Q_EMIT textChanged(m_text);
}

void AntTypography::clear()
{
    setText(QString());
}

Ant::TypographyType AntTypography::type() const { return m_type; }

void AntTypography::setType(Ant::TypographyType type)
{
    if (m_type == type)
    {
        return;
    }
    m_type = type;
    updateInteractionCursor();
    update();
    Q_EMIT typeChanged(m_type);
}

bool AntTypography::isTitle() const { return m_title; }

void AntTypography::setTitle(bool title)
{
    if (m_title == title)
    {
        return;
    }
    m_title = title;
    invalidateTypographyCaches();
    updateGeometry();
    update();
    Q_EMIT titleChanged(m_title);
}

Ant::TypographyTitleLevel AntTypography::titleLevel() const { return m_titleLevel; }

void AntTypography::setTitleLevel(Ant::TypographyTitleLevel level)
{
    if (m_titleLevel == level)
    {
        return;
    }
    m_titleLevel = level;
    invalidateTypographyCaches();
    if (m_title)
    {
        updateGeometry();
    }
    update();
    Q_EMIT titleLevelChanged(m_titleLevel);
}

bool AntTypography::isParagraph() const { return m_paragraph; }

void AntTypography::setParagraph(bool paragraph)
{
    if (m_paragraph == paragraph)
    {
        return;
    }
    m_paragraph = paragraph;
    invalidateTypographyCaches();
    updateSizePolicy();
    updateGeometry();
    update();
    Q_EMIT paragraphChanged(m_paragraph);
}

bool AntTypography::wordWrap() const { return m_paragraph; }

void AntTypography::setWordWrap(bool wordWrap)
{
    if (m_paragraph == wordWrap)
    {
        return;
    }
    setParagraph(wordWrap);
    Q_EMIT wordWrapChanged(wordWrap);
}

bool AntTypography::isDisabled() const { return m_disabled; }

void AntTypography::setDisabled(bool disabled)
{
    if (isEnabled() != !disabled)
    {
        QWidget::setEnabled(!disabled);
    }
    syncDisabledState(disabled);
}

void AntTypography::syncDisabledState(bool disabled)
{
    if (m_disabled == disabled)
    {
        updateInteractionCursor();
        return;
    }
    m_disabled = disabled;
    updateInteractionCursor();
    update();
    Q_EMIT disabledChanged(m_disabled);
}

bool AntTypography::isStrong() const { return m_strong; }

void AntTypography::setStrong(bool strong)
{
    if (m_strong == strong)
    {
        return;
    }
    m_strong = strong;
    invalidateTypographyCaches();
    updateGeometry();
    update();
    Q_EMIT strongChanged(m_strong);
}

bool AntTypography::isUnderline() const { return m_underline; }

void AntTypography::setUnderline(bool underline)
{
    if (m_underline == underline)
    {
        return;
    }
    m_underline = underline;
    invalidateCopyButtonRectCache();
    update();
    Q_EMIT underlineChanged(m_underline);
}

bool AntTypography::isDelete() const { return m_delete; }

void AntTypography::setDelete(bool del)
{
    if (m_delete == del)
    {
        return;
    }
    m_delete = del;
    update();
    Q_EMIT deleteChanged(m_delete);
}

bool AntTypography::isCode() const { return m_code; }

void AntTypography::setCode(bool code)
{
    if (m_code == code)
    {
        return;
    }
    m_code = code;
    invalidateTypographyCaches();
    updateGeometry();
    update();
    Q_EMIT codeChanged(m_code);
}

bool AntTypography::isMark() const { return m_mark; }

void AntTypography::setMark(bool mark)
{
    if (m_mark == mark)
    {
        return;
    }
    m_mark = mark;
    update();
    Q_EMIT markChanged(m_mark);
}

bool AntTypography::isItalic() const { return m_italic; }

void AntTypography::setItalic(bool italic)
{
    if (m_italic == italic)
    {
        return;
    }
    m_italic = italic;
    invalidateTypographyCaches();
    update();
    Q_EMIT italicChanged(m_italic);
}

bool AntTypography::isCopyable() const { return m_copyable; }

void AntTypography::setCopyable(bool copyable)
{
    if (m_copyable == copyable)
    {
        return;
    }
    m_copyable = copyable;
    updateInteractionCursor();
    invalidateTypographyCaches();
    updateGeometry();
    update();
    Q_EMIT copyableChanged(m_copyable);
}

bool AntTypography::isEditable() const { return m_editable; }

void AntTypography::setEditable(bool editable)
{
    if (m_editable == editable)
    {
        return;
    }
    m_editable = editable;
    invalidateTypographyCaches();
    updateGeometry();
    if (!m_editable)
    {
        finishEditing(false);
    }
    updateInteractionCursor();
    update();
    Q_EMIT editableChanged(m_editable);
}

bool AntTypography::isEditing() const { return m_editor && m_editor->isVisibleTo(const_cast<AntTypography*>(this)); }

void AntTypography::startEditing()
{
    if (!m_editable || m_disabled || isEditing())
    {
        return;
    }
    if (!m_editor)
    {
        m_editor = new QLineEdit(this);
        m_editor->setFrame(false);
        m_editor->setAttribute(Qt::WA_TranslucentBackground);
        connect(m_editor, &QLineEdit::returnPressed, this, [this]() { finishEditing(true); });
    }
    m_editor->setText(m_text);
    m_editor->setFont(createFont());
    m_editor->setGeometry(rect().adjusted(0, 0, 0, 0));
    m_editor->selectAll();
    m_editor->show();
    update();
    m_editor->setFocus(Qt::MouseFocusReason);
    m_editor->installEventFilter(this);
}

void AntTypography::finishEditing(bool commit)
{
    if (!isEditing())
    {
        return;
    }
    const QString newText = m_editor->text();
    m_editor->removeEventFilter(this);
    m_editor->hide();
    update();
    if (commit && newText != m_text)
    {
        setText(newText);
        Q_EMIT edited(m_text);
    }
}

bool AntTypography::isEllipsis() const { return m_ellipsis; }

void AntTypography::setEllipsis(bool ellipsis)
{
    if (m_ellipsis == ellipsis)
    {
        return;
    }
    m_ellipsis = ellipsis;
    invalidateTypographyCaches();
    updateSizePolicy();
    updateGeometry();
    update();
    Q_EMIT ellipsisChanged(m_ellipsis);
}

int AntTypography::ellipsisRows() const { return m_ellipsisRows; }

void AntTypography::setEllipsisRows(int rows)
{
    const int clamped = qMax(1, rows);
    if (m_ellipsisRows == clamped)
    {
        return;
    }
    m_ellipsisRows = clamped;
    invalidateTypographyCaches();
    if (m_ellipsis)
    {
        updateGeometry();
        update();
    }
    Q_EMIT ellipsisRowsChanged(m_ellipsisRows);
}

QString AntTypography::href() const { return m_href; }

void AntTypography::setHref(const QString& href)
{
    if (m_href == href)
    {
        return;
    }
    m_href = href;
    updateInteractionCursor();
    Q_EMIT hrefChanged(m_href);
}

Qt::Alignment AntTypography::alignment() const { return m_alignment; }

void AntTypography::setAlignment(Qt::Alignment alignment)
{
    const Qt::Alignment normalized = normalizedTypographyAlignment(alignment);
    if (m_alignment == normalized)
    {
        return;
    }
    m_alignment = normalized;
    invalidateCopyButtonRectCache();
    updateFocusFrame();
    update();
    Q_EMIT alignmentChanged(m_alignment);
}

int AntTypography::pixelSize() const { return m_pixelSize; }

void AntTypography::setPixelSize(int pixelSize)
{
    pixelSize = qMax(1, pixelSize);
    if (m_pixelSize == pixelSize)
    {
        return;
    }
    m_pixelSize = pixelSize;
    QFont f = font();
    f.setPixelSize(m_pixelSize);
    setFont(f);
    invalidateTypographyCaches();
    updateGeometry();
    update();
}

bool AntTypography::isPressed() const { return m_pressed; }

bool AntTypography::isCopyHovered() const { return m_copyHovered; }

bool AntTypography::isCopyPressed() const { return m_copyPressed; }

bool AntTypography::isCopied() const { return m_copied; }

QSize AntTypography::sizeHint() const
{
    const int referenceWidth = width() > 0 ? width() : 400;
    return measuredSize(referenceWidth);
}

QSize AntTypography::minimumSizeHint() const
{
    const auto& token = antTheme->tokens();
    QFont f = createFont();
    QFontMetrics fm(f);
    const int copyBtnWidth = actionWidth();

    if (m_code || (!m_paragraph && !m_ellipsis))
        return measuredSize(width());

    const int paragraphMinWidth = m_ellipsis ? 40 : qMin(measuredSize(400).width(), 120);
    const int lineHeight = m_ellipsis ? fm.height() + token.paddingXS :
                           qMax(fm.height(), f.pixelSize() + token.paddingXS);
    return QSize(qMax(paragraphMinWidth, copyBtnWidth), lineHeight);
}

bool AntTypography::hasHeightForWidth() const
{
    return m_paragraph || m_ellipsis;
}

int AntTypography::heightForWidth(int width) const
{
    return measuredSize(width).height();
}

QSize AntTypography::measuredSize(int width) const
{
    const auto& token = antTheme->tokens();
    QFont f = createFont();
    if (m_measuredSizeCacheValid &&
        m_measuredSizeCacheWidth == width &&
        m_measuredSizeCacheText == m_text &&
        m_measuredSizeCacheFont == f &&
        m_measuredSizeCacheCode == m_code &&
        m_measuredSizeCacheParagraph == m_paragraph &&
        m_measuredSizeCacheEllipsis == m_ellipsis &&
        m_measuredSizeCacheCopyable == m_copyable &&
        m_measuredSizeCacheRows == m_ellipsisRows &&
        m_measuredSizeCacheTokenFontSize == token.fontSize &&
        m_measuredSizeCachePaddingXS == token.paddingXS &&
        m_measuredSizeCachePaddingXXS == token.paddingXXS &&
        m_measuredSizeCacheLineWidth == token.lineWidth)
    {
        ++m_measuredSizeCacheHitCount;
        syncTypographyPerfCounters();
        return m_measuredSizeCacheValue;
    }

    ++m_measuredSizeCacheMissCount;
    QFontMetrics fm(f);

    const int copyBtnWidth = actionWidth();
    QSize measured;

    if (m_code)
    {
        const int codePadX = qMax(1, qRound(f.pixelSize() * 0.4));
        const int codePadTop = qMax(1, qRound(f.pixelSize() * 0.2));
        const int codePadBottom = qMax(1, qRound(f.pixelSize() * 0.1));
        const int margin = qRound(f.pixelSize() * 0.2);
        const int textW = fm.horizontalAdvance(m_text) + 2 * (margin + codePadX + token.lineWidth) + copyBtnWidth;
        const int textH = fm.height() + codePadTop + codePadBottom + token.lineWidth * 2;
        measured = QSize(textW, qMax(qRound(token.fontSize * token.lineHeight), textH));
    }
    else if (m_paragraph && !m_ellipsis && !m_mark)
    {
        const int available = qMax(1, (width > 0 ? width : 400) - copyBtnWidth);
        const int lineHeight = qMax(fm.height(), f.pixelSize() + token.paddingXS);
        measured = AntTypographyStyle::layoutParagraph(m_text, f, QRectF(0, 0, available, 0), lineHeight);
        measured.setWidth(qMax(120, measured.width() + copyBtnWidth));
    }
    else if (m_paragraph || m_ellipsis)
    {
        const int availWidth = qMax(1, width > 0 ? width : 400);
        QRect textRect(0, 0, qMax(1, availWidth - copyBtnWidth), QWIDGETSIZE_MAX);
        int flags = Qt::TextWordWrap;
        if (m_ellipsis)
        {
            textRect.setHeight(fm.height() * m_ellipsisRows);
        }
        QRect br = fm.boundingRect(textRect, flags, m_text);
        measured = QSize(qMax(120, br.width() + copyBtnWidth + token.paddingXS), br.height() + token.paddingXS);
    }
    else
    {
        const int textW = fm.horizontalAdvance(m_text) + copyBtnWidth;
        // Ant Design single-line sizes: 14/22, 16/24, 20/28 … 38/46.
        const int lineHeight = f.pixelSize() + token.paddingXS;
        measured = QSize(textW, qMax(fm.height(), lineHeight));
    }

    m_measuredSizeCacheValid = true;
    m_measuredSizeCacheWidth = width;
    m_measuredSizeCacheText = m_text;
    m_measuredSizeCacheFont = f;
    m_measuredSizeCacheCode = m_code;
    m_measuredSizeCacheParagraph = m_paragraph;
    m_measuredSizeCacheEllipsis = m_ellipsis;
    m_measuredSizeCacheCopyable = m_copyable;
    m_measuredSizeCacheRows = m_ellipsisRows;
    m_measuredSizeCacheTokenFontSize = token.fontSize;
    m_measuredSizeCachePaddingXS = token.paddingXS;
    m_measuredSizeCachePaddingXXS = token.paddingXXS;
    m_measuredSizeCacheLineWidth = token.lineWidth;
    m_measuredSizeCacheValue = measured;
    syncTypographyPerfCounters();
    return measured;
}

void AntTypography::updateSizePolicy()
{
    QSizePolicy policy = sizePolicy();
    policy.setHeightForWidth(m_paragraph || m_ellipsis);
    setSizePolicy(policy);
}

void AntTypography::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntTypography::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (m_editable && event->button() == Qt::LeftButton)
    {
        startEditing();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

bool AntTypography::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_editor && m_editor)
    {
        if (event->type() == QEvent::KeyPress)
        {
            auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Escape)
            {
                finishEditing(false);
                return true;
            }
        }
        else if (event->type() == QEvent::FocusOut)
        {
            finishEditing(true);
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntTypography::mousePressEvent(QMouseEvent* event)
{
    if (m_disabled)
    {
        QWidget::mousePressEvent(event);
        return;
    }
    if (event->button() == Qt::LeftButton)
    {
        m_keyboardFocus = false;
        updateFocusFrame();
        if (m_editable && editButtonRect().contains(event->pos()))
        {
            m_editPressed = true;
            update(editButtonRect());
            event->accept();
            return;
        }
    }
    if (event->button() == Qt::LeftButton && m_copyable && copyButtonRect().contains(event->pos()))
    {
        m_copyPressed = true;
        update(copyButtonRect());
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_type == Ant::TypographyType::Link)
    {
        m_pressed = true;
        update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AntTypography::mouseMoveEvent(QMouseEvent* event)
{
    const bool editHovered = m_editable && editButtonRect().contains(event->pos());
    if (m_editHovered != editHovered)
    {
        m_editHovered = editHovered;
        update(editButtonRect());
        updateInteractionCursor();
    }
    const bool copyHovered = m_copyable && copyButtonRect().contains(event->pos());
    if (m_copyHovered != copyHovered)
    {
        const QRect dirtyRect = copyButtonRect();
        m_copyHovered = copyHovered;
        updateInteractionCursor();
        update(dirtyRect);
    }
    QWidget::mouseMoveEvent(event);
}

void AntTypography::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_editPressed)
    {
        m_editPressed = false;
        event->accept();
        update(editButtonRect());
        if (editButtonRect().contains(event->pos()))
            startEditing();
        return;
    }
    if (event->button() == Qt::LeftButton && m_copyPressed)
    {
        m_copyPressed = false;
        event->accept();
        update(copyButtonRect());
        if (!m_disabled && copyButtonRect().contains(event->pos()))
            copyText();
        return;
    }
    if (event->button() == Qt::LeftButton && m_pressed)
    {
        m_pressed = false;
        update();
        event->accept();
        if (!m_disabled && rect().contains(event->pos()) && !editButtonRect().contains(event->pos())
            && !copyButtonRect().contains(event->pos()))
            activateLink();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AntTypography::copyText()
{
    const QString copiedText = m_text;
    m_copied = true;
    QTimer::singleShot(2000, this, [this]() {
        m_copied = false;
        update(copyButtonRect());
    });
    update(copyButtonRect());
    QPointer<AntTypography> guard(this);
    QApplication::clipboard()->setText(copiedText);
    if (guard)
        Q_EMIT copied(copiedText);
}

void AntTypography::activateLink()
{
    if (m_type != Ant::TypographyType::Link)
        return;
    const QString href = m_href;
    QPointer<AntTypography> guard(this);
    Q_EMIT linkActivated(href);
    // Links used as local actions (e.g. Card.extra) need no navigation target.
    if (!guard || href.isEmpty())
        return;
    const bool opened = AntUrlPolicy::openExternalUrl(QUrl::fromUserInput(href));
    if (guard && !opened)
        Q_EMIT linkOpenBlocked(href);
}

void AntTypography::keyPressEvent(QKeyEvent* event)
{
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    const bool action = enter || event->key() == Qt::Key_Space;
    const bool link = m_type == Ant::TypographyType::Link;
    if (m_disabled || isEditing())
        return QWidget::keyPressEvent(event);
    if (m_copyable && (event->matches(QKeySequence::Copy) || (action && !link && !m_editable)))
    {
        event->accept();
        if (!event->isAutoRepeat())
            copyText();
        return;
    }
    if (m_editable && (event->key() == Qt::Key_F2 || (action && !link)))
    {
        event->accept();
        if (!event->isAutoRepeat())
            startEditing();
        return;
    }
    if (link && enter)
    {
        event->accept();
        if (!event->isAutoRepeat())
            activateLink();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AntTypography::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    m_keyboardFocus = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason;
    updateFocusFrame();
}

void AntTypography::focusOutEvent(QFocusEvent* event)
{
    m_keyboardFocus = false;
    updateFocusFrame();
    QWidget::focusOutEvent(event);
}

void AntTypography::updateFocusFrame()
{
    if (!m_keyboardFocus && !m_focusRing)
        return;
    const bool link = m_type == Ant::TypographyType::Link;
    const QRect body = link ? textDrawRect() : m_editable ? editButtonRect() : copyButtonRect();
    AntFocusRing::syncButton(m_focusRing, this, m_keyboardFocus && body.isValid(),
                             antTheme->tokens().borderRadiusXS, Qt::transparent, body);
}

void AntTypography::leaveEvent(QEvent* event)
{
    if (m_copyHovered)
    {
        const QRect dirtyRect = copyButtonRect();
        m_copyHovered = false;
        update(dirtyRect);
    }
    m_editHovered = false;
    updateInteractionCursor();
    QWidget::leaveEvent(event);
}

void AntTypography::resizeEvent(QResizeEvent* event)
{
    if (isEditing())
        m_editor->setGeometry(rect());
    updateFocusFrame();
    QWidget::resizeEvent(event);
}

void AntTypography::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::EnabledChange)
    {
        syncDisabledState(!isEnabled());
    }
    else if (event->type() == QEvent::FontChange || event->type() == QEvent::ApplicationFontChange)
    {
        invalidateTypographyCaches();
    }
    QWidget::changeEvent(event);
}

void AntTypography::updateInteractionCursor()
{
    const bool link = m_type == Ant::TypographyType::Link;
    setFocusPolicy(link || m_copyable || m_editable ? Qt::StrongFocus : Qt::NoFocus);
    setCursor(m_disabled ? Qt::ForbiddenCursor
                         : (link || m_copyHovered || m_editHovered ? Qt::PointingHandCursor : Qt::ArrowCursor));
}

void AntTypography::invalidateTypographyCaches()
{
    m_measuredSizeCacheValid = false;
    invalidateCopyButtonRectCache();
}

void AntTypography::invalidateCopyButtonRectCache()
{
    m_copyButtonRectCacheValid = false;
}

void AntTypography::syncTypographyPerfCounters() const
{
    auto* self = const_cast<AntTypography*>(this);
    self->setProperty("antTypographyMeasuredSizeCacheHitCount", m_measuredSizeCacheHitCount);
    self->setProperty("antTypographyMeasuredSizeCacheMissCount", m_measuredSizeCacheMissCount);
    self->setProperty("antTypographyCopyRectCacheHitCount", m_copyButtonRectCacheHitCount);
    self->setProperty("antTypographyCopyRectCacheMissCount", m_copyButtonRectCacheMissCount);
}

int AntTypography::fontSizeForLevel() const
{
    const auto& token = antTheme->tokens();
    switch (m_titleLevel)
    {
    case Ant::TypographyTitleLevel::H1:
        return 38;
    case Ant::TypographyTitleLevel::H2:
        return 30;
    case Ant::TypographyTitleLevel::H3:
        return 24;
    case Ant::TypographyTitleLevel::H4:
        return token.fontSizeXL;
    case Ant::TypographyTitleLevel::H5:
        return token.fontSizeLG;
    default:
        return token.fontSize;
    }
}

QFont AntTypography::createFont() const
{
    const auto& token = antTheme->tokens();
    QFont f = font();

    if (m_title)
    {
        f.setPixelSize(fontSizeForLevel());
        f.setWeight(QFont::DemiBold);
    }
    else if (m_code)
    {
        f.setFamilies(AntFont::monoFamilies());
        f.setPixelSize(qMax(1, qRound(token.fontSize * 0.85)));
    }
    else
    {
        f.setPixelSize(token.fontSize);
    }

    if (m_strong)
    {
        f.setWeight(QFont::DemiBold);
    }
    if (m_italic)
    {
        f.setItalic(true);
    }
    if (m_underline)
    {
        f.setUnderline(true);
    }
    if (m_pixelSize > 0)
    {
        f.setPixelSize(m_pixelSize);
    }

    return f;
}

int AntTypography::actionWidth() const
{
    const auto& t = antTheme->tokens();
    return (int(m_copyable) + int(m_editable)) * (t.fontSize + t.paddingXXS);
}

QRect AntTypography::textDrawRect() const
{
    QRect area = rect().adjusted(0, 0, -actionWidth(), 0);
    // Align the CSS line box first, then center the glyph run within it.
    if (!hasHeightForWidth() && !(m_alignment & Qt::AlignVCenter))
    {
        const int lineHeight = qMin(area.height(), sizeHint().height());
        const int top = alignedTop(area, lineHeight, m_alignment);
        area.setRect(area.x(), top, area.width(), lineHeight);
    }
    return area;
}

QRect AntTypography::editButtonRect() const
{
    if (!m_editable)
        return {};
    const auto& t = antTheme->tokens();
    const int side = t.fontSize;
    const auto align = normalizedTypographyAlignment(m_alignment);
    const QRect bounds = QFontMetrics(createFont()).boundingRect(textDrawRect(), align | Qt::TextSingleLine, m_text);
    const int x = qBound(0, bounds.right() + 1 + t.paddingXXS, qMax(0, width() - actionWidth() + t.paddingXXS));
    return QRect(x, qMax(0, alignedTop(textDrawRect(), side, hasHeightForWidth() ? align : Qt::AlignVCenter)), side, side);
}

QRect AntTypography::copyButtonRect() const
{
    if (!m_copyable)
    {
        return QRect();
    }
    const auto& token = antTheme->tokens();
    QFont f = createFont();
    const Qt::Alignment align = normalizedTypographyAlignment(m_alignment);
    if (m_copyButtonRectCacheValid &&
        m_copyButtonRectCacheSize == size() &&
        m_copyButtonRectCacheText == m_text &&
        m_copyButtonRectCacheFont == f &&
        m_copyButtonRectCacheAlignment == align &&
        m_copyButtonRectCacheTokenFontSize == token.fontSize &&
        m_copyButtonRectCachePaddingXXS == token.paddingXXS)
    {
        ++m_copyButtonRectCacheHitCount;
        syncTypographyPerfCounters();
        return m_copyButtonRectCacheValue;
    }

    ++m_copyButtonRectCacheMissCount;
    QFontMetrics fm(f);
    const int iconSize = token.fontSize;
    const int gap = token.paddingXXS;
    const int btnW = iconSize;
    const QRect textArea = textDrawRect();
    const QRect textBounds = fm.boundingRect(textArea, align | Qt::TextSingleLine, m_text);
    const int preferredX = textBounds.right() + 1 + gap + (m_editable ? iconSize + gap : 0);
    const int x = qBound(0, preferredX, qMax(0, width() - btnW));
    const int y = qMax(0, alignedTop(textArea, iconSize, hasHeightForWidth() ? align : Qt::AlignVCenter));
    const QRect copyRect(x, y, btnW, iconSize);
    m_copyButtonRectCacheValid = true;
    m_copyButtonRectCacheSize = size();
    m_copyButtonRectCacheText = m_text;
    m_copyButtonRectCacheFont = f;
    m_copyButtonRectCacheAlignment = align;
    m_copyButtonRectCacheTokenFontSize = token.fontSize;
    m_copyButtonRectCachePaddingXXS = token.paddingXXS;
    m_copyButtonRectCacheValue = copyRect;
    syncTypographyPerfCounters();
    return copyRect;
}
