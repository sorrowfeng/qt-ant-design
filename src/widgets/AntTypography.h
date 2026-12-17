#pragma once

#include "core/QtAntDesignExport.h"

#include <QFont>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QWidget>

#include "core/AntTypes.h"

class AntFocusRing;
class QEvent;
class QMouseEvent;
class QLineEdit;

class QT_ANT_DESIGN_EXPORT AntTypography : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(Ant::TypographyType type READ type WRITE setType NOTIFY typeChanged)
    Q_PROPERTY(Ant::TypographyTitleLevel titleLevel READ titleLevel WRITE setTitleLevel NOTIFY titleLevelChanged)
    Q_PROPERTY(bool title READ isTitle WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(bool paragraph READ isParagraph WRITE setParagraph NOTIFY paragraphChanged)
    Q_PROPERTY(bool wordWrap READ wordWrap WRITE setWordWrap NOTIFY wordWrapChanged)
    Q_PROPERTY(bool disabled READ isDisabled WRITE setDisabled NOTIFY disabledChanged)
    Q_PROPERTY(bool strong READ isStrong WRITE setStrong NOTIFY strongChanged)
    Q_PROPERTY(bool underline READ isUnderline WRITE setUnderline NOTIFY underlineChanged)
    Q_PROPERTY(bool delete_ READ isDelete WRITE setDelete NOTIFY deleteChanged)
    Q_PROPERTY(bool code READ isCode WRITE setCode NOTIFY codeChanged)
    Q_PROPERTY(bool mark READ isMark WRITE setMark NOTIFY markChanged)
    Q_PROPERTY(bool italic READ isItalic WRITE setItalic NOTIFY italicChanged)
    Q_PROPERTY(bool copyable READ isCopyable WRITE setCopyable NOTIFY copyableChanged)
    Q_PROPERTY(bool editable READ isEditable WRITE setEditable NOTIFY editableChanged)
    Q_PROPERTY(bool ellipsis READ isEllipsis WRITE setEllipsis NOTIFY ellipsisChanged)
    Q_PROPERTY(int ellipsisRows READ ellipsisRows WRITE setEllipsisRows NOTIFY ellipsisRowsChanged)
    Q_PROPERTY(QString href READ href WRITE setHref NOTIFY hrefChanged)
    Q_PROPERTY(Qt::Alignment alignment READ alignment WRITE setAlignment NOTIFY alignmentChanged)

public:
    explicit AntTypography(QWidget* parent = nullptr);
    explicit AntTypography(const QString& text, QWidget* parent = nullptr);

    QString text() const;
    void setText(const QString& text);
    void clear();

    Ant::TypographyType type() const;
    void setType(Ant::TypographyType type);

    bool isTitle() const;
    void setTitle(bool title);
    Ant::TypographyTitleLevel titleLevel() const;
    void setTitleLevel(Ant::TypographyTitleLevel level);

    bool isParagraph() const;
    void setParagraph(bool paragraph);
    bool wordWrap() const;
    void setWordWrap(bool wordWrap);

    bool isDisabled() const;
    void setDisabled(bool disabled);
    bool isStrong() const;
    void setStrong(bool strong);
    bool isUnderline() const;
    void setUnderline(bool underline);
    bool isDelete() const;
    void setDelete(bool del);
    bool isCode() const;
    void setCode(bool code);
    bool isMark() const;
    void setMark(bool mark);
    bool isItalic() const;
    void setItalic(bool italic);

    bool isCopyable() const;
    void setCopyable(bool copyable);
    // 对应上游 Typography editable：双击进入行内编辑，Enter/失焦提交，Esc 取消。
    bool isEditable() const;
    void setEditable(bool editable);
    bool isEditing() const;
    void startEditing();
    void finishEditing(bool commit);
    bool isEllipsis() const;
    void setEllipsis(bool ellipsis);
    int ellipsisRows() const;
    void setEllipsisRows(int rows);

    QString href() const;
    void setHref(const QString& href);
    Qt::Alignment alignment() const;
    void setAlignment(Qt::Alignment alignment);
    int pixelSize() const;
    void setPixelSize(int pixelSize);

    bool isPressed() const;
    bool isCopyHovered() const;
    bool isCopyPressed() const;
    bool isCopied() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;

Q_SIGNALS:
    void textChanged(const QString& text);
    void typeChanged(Ant::TypographyType type);
    void titleChanged(bool title);
    void titleLevelChanged(Ant::TypographyTitleLevel level);
    void paragraphChanged(bool paragraph);
    void wordWrapChanged(bool wordWrap);
    void disabledChanged(bool disabled);
    void strongChanged(bool strong);
    void underlineChanged(bool underline);
    void deleteChanged(bool del);
    void codeChanged(bool code);
    void markChanged(bool mark);
    void italicChanged(bool italic);
    void copyableChanged(bool copyable);
    void editableChanged(bool editable);
    void edited(const QString& text);
    void ellipsisChanged(bool ellipsis);
    void ellipsisRowsChanged(int rows);
    void hrefChanged(const QString& href);
    void alignmentChanged(Qt::Alignment alignment);
    void copied(const QString& text);
    void linkActivated(const QString& href);
    void linkOpenBlocked(const QString& href);

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    friend class AntTypographyStyle;

    int fontSizeForLevel() const;
    QFont createFont() const;
    void copyText();
    void activateLink();
    void updateFocusFrame();
    int actionWidth() const;
    QRect editButtonRect() const;
    QSize measuredSize(int width) const;
    void updateSizePolicy();
    void updateInteractionCursor();
    void syncDisabledState(bool disabled);
    void invalidateTypographyCaches();
    void invalidateCopyButtonRectCache();
    void syncTypographyPerfCounters() const;
    QRect textDrawRect() const;
    QRect copyButtonRect() const;

    QString m_text;
    Ant::TypographyType m_type = Ant::TypographyType::Default;
    Ant::TypographyTitleLevel m_titleLevel = Ant::TypographyTitleLevel::H1;
    bool m_title = false;
    bool m_paragraph = false;
    bool m_disabled = false;
    bool m_strong = false;
    bool m_underline = false;
    bool m_delete = false;
    bool m_code = false;
    bool m_mark = false;
    bool m_italic = false;
    bool m_copyable = false;
    bool m_editable = false;
    bool m_ellipsis = false;
    int m_ellipsisRows = 1;
    int m_pixelSize = -1;
    Qt::Alignment m_alignment = Qt::AlignLeft | Qt::AlignVCenter;
    bool m_keyboardFocus = false;
    QPointer<AntFocusRing> m_focusRing;
    bool m_editHovered = false;
    bool m_editPressed = false;
    bool m_copyHovered = false;
    bool m_copyPressed = false;
    bool m_copied = false;
    bool m_pressed = false;
    QString m_href;
    QPointer<QLineEdit> m_editor;

    mutable bool m_measuredSizeCacheValid = false;
    mutable int m_measuredSizeCacheWidth = 0;
    mutable QString m_measuredSizeCacheText;
    mutable QFont m_measuredSizeCacheFont;
    mutable bool m_measuredSizeCacheCode = false;
    mutable bool m_measuredSizeCacheParagraph = false;
    mutable bool m_measuredSizeCacheEllipsis = false;
    mutable bool m_measuredSizeCacheCopyable = false;
    mutable int m_measuredSizeCacheRows = 1;
    mutable int m_measuredSizeCacheTokenFontSize = 0;
    mutable int m_measuredSizeCachePaddingXS = 0;
    mutable int m_measuredSizeCachePaddingXXS = 0;
    mutable int m_measuredSizeCacheLineWidth = 0;
    mutable QSize m_measuredSizeCacheValue;
    mutable int m_measuredSizeCacheHitCount = 0;
    mutable int m_measuredSizeCacheMissCount = 0;

    mutable bool m_copyButtonRectCacheValid = false;
    mutable QSize m_copyButtonRectCacheSize;
    mutable QString m_copyButtonRectCacheText;
    mutable QFont m_copyButtonRectCacheFont;
    mutable Qt::Alignment m_copyButtonRectCacheAlignment = Qt::AlignLeft | Qt::AlignVCenter;
    mutable int m_copyButtonRectCacheTokenFontSize = 0;
    mutable int m_copyButtonRectCachePaddingXXS = 0;
    mutable QRect m_copyButtonRectCacheValue;
    mutable int m_copyButtonRectCacheHitCount = 0;
    mutable int m_copyButtonRectCacheMissCount = 0;
};
