#pragma once

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QWidget>

#include "AntScrollBar.h"
#include "AntSelect.h"
#include "core/AntLocale.h"
#include "core/AntPopupMotion.h"
#include "core/AntTheme.h"
#include "core/AntStyleBase.h"
#include "styles/AntPopupShadow_p.h"

class QEnterEvent;
class QEvent;
class QHideEvent;
class QMouseEvent;
class QPaintEvent;

class AntSelectPopup : public QFrame
{
    class ScrollBar : public AntScrollBar
    {
    public:
        using AntScrollBar::AntScrollBar;
        using AntScrollBar::wheelEvent;
    };

public:
    static constexpr int ShadowMargin = 32;

    static int emptyPanelHeight()
    {
        const auto& t = antTheme->tokens();
        return 2 * (t.margin + t.lineWidth) + emptyImageHeight() + t.marginXS
            + qRound(t.fontSize * t.lineHeight);
    }

    explicit AntSelectPopup(AntSelect* owner)
        : QFrame(owner, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint),
          m_owner(owner)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setObjectName(QStringLiteral("AntSelectPopup"));
        connect(antLocale, &AntLocale::languageChanged, this, [this]() { update(); });
        m_content = new QVBoxLayout(this);
        m_content->setContentsMargins(ShadowMargin, ShadowMargin, ShadowMargin, ShadowMargin);
        m_content->setSpacing(0);
        m_content->setSizeConstraint(QLayout::SetNoConstraint);
        auto* list = new QHBoxLayout;
        list->setSpacing(0);
        m_content->addLayout(list, 1);
        m_rows = new QVBoxLayout;
        m_rows->setObjectName(QStringLiteral("AntSelectRows"));
        m_rows->setSpacing(0);
        list->addLayout(m_rows, 1);
        m_scrollBar = new ScrollBar(Qt::Vertical, this);
        m_scrollBar->setAutoHide(false);
        m_scrollBar->setFocusPolicy(Qt::NoFocus);
        m_scrollBar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Ignored);
        list->addWidget(m_scrollBar);
    }

    ~AntSelectPopup() override
    {
        watchOutsideClicks(false);
    }

    // Keep the native input method and cursor in the trigger. A Qt::Popup
    // would grab keyboard input and redirect it away from the editor.
    void setInlineEditing(bool editable)
    {
        AntPopupMotion::stop(this);
        m_switching = true;
        setWindowFlags((editable ? Qt::ToolTip : Qt::Popup)
                       | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        setAttribute(Qt::WA_ShowWithoutActivating, editable);
        m_switching = false;
        if (m_owner->isOpen())
            show();
        watchOutsideClicks(editable && m_owner->isOpen());
    }

    void watchOutsideClicks(bool watch)
    {
        if (!qApp)
            return;
        if (watch)
            qApp->installEventFilter(this);
        else
            qApp->removeEventFilter(this);
    }

    // A translucent window still intercepts pointer events. Clip only the
    // trigger side of the shadow so the editor remains directly selectable.
    QRect setShadowBounds(QRect bounds, const QRect& trigger, int padding)
    {
        m_topMargin = m_bottomMargin = ShadowMargin;
        if (m_owner->isEditable() && bounds.intersects(trigger))
        {
            if (bounds.center().y() > trigger.center().y())
            {
                const int overlap = qMin(ShadowMargin, trigger.bottom() + 1 - bounds.top());
                m_topMargin -= overlap;
                bounds.adjust(0, overlap, 0, 0);
            }
            else
            {
                const int overlap = qMin(ShadowMargin, bounds.bottom() + 1 - trigger.top());
                m_bottomMargin -= overlap;
                bounds.adjust(0, 0, 0, -overlap);
            }
        }
        m_content->setContentsMargins(ShadowMargin + padding, m_topMargin + padding,
                                      ShadowMargin + padding, m_bottomMargin + padding);
        return bounds;
    }

    QVBoxLayout* rows() const { return m_rows; }
    AntScrollBar* scrollBar() const { return m_scrollBar; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto* target = qobject_cast<QWidget*>(watched);
            if (target && target != m_owner && target != this
                && !isAncestorOf(target) && !m_owner->isAncestorOf(target))
                m_owner->setOpen(false);
        }
        else if ((event->type() == QEvent::Hide && watched == m_owner)
                 || (event->type() == QEvent::WindowDeactivate && watched == m_owner->window()))
            m_owner->setOpen(false);
        return false;
    }

    bool focusNextPrevChild(bool next) override
    {
        if (!m_owner || !m_owner->isOpen())
            return QFrame::focusNextPrevChild(next);
        // Release the popup keyboard grab before moving through the host's
        // tab chain. Waiting for the leave animation would steal focus back.
        QPointer<AntSelect> owner(m_owner);
        AntPopupMotion::stop(this);
        hide();
        if (owner)
            owner->focusNextPrevChild(next);
        return true;
    }

    void wheelEvent(QWheelEvent* event) override
    {
        m_scrollBar->wheelEvent(event);
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        // Qt::Popup can receive the keyboard grab instead of the select.
        m_owner->keyPressEvent(event);
    }

    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event)

        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);

        const QRectF panel = QRectF(rect()).adjusted(ShadowMargin, m_topMargin,
                                                     -ShadowMargin, -m_bottomMargin);
        const QRect shadowBounds = rect().adjusted(0, m_topMargin - ShadowMargin,
                                                    0, ShadowMargin - m_bottomMargin);
        AntPopupShadow::draw(painter, shadowBounds, ShadowMargin);
        painter.setPen(Qt::NoPen);
        painter.setBrush(token.colorBgElevated);
        painter.drawRoundedRect(panel, token.borderRadiusLG, token.borderRadiusLG);
        if (m_owner->visiblePopupOptionCount() == 0)
        {
            const int imageHeight = emptyImageHeight();
            const qreal imageWidth = imageHeight * 64.0 / 41.0;
            const QRectF image(panel.center().x() - imageWidth / 2, panel.top() + token.margin + token.lineWidth,
                               imageWidth, imageHeight);
            AntStyleBase::drawEmptyIllustration(&painter, image, true);
            QColor label = antTheme->isDarkMode() ? Qt::white : Qt::black;
            label.setAlphaF(0.45);
            painter.setPen(label);
            painter.setFont(AntStyleBase::withPixelSize(painter.font(), token.fontSize));
            painter.drawText(QRectF(panel.left(), image.bottom() + token.marginXS, panel.width(),
                                    qRound(token.fontSize * token.lineHeight)),
                             Qt::AlignCenter, antLocale->text(QStringLiteral("Select.emptyText")));
        }
    }

    void hideEvent(QHideEvent* event) override
    {
        if (!m_switching && m_owner && m_owner->isOpen())
        {
            m_owner->setOpen(false);
        }
        QFrame::hideEvent(event);
    }

private:
    static int emptyImageHeight()
    {
        return qRound(antTheme->tokens().fontSize * 2.5);
    }

    int m_topMargin = ShadowMargin;
    int m_bottomMargin = ShadowMargin;
    bool m_switching = false;
    AntSelect* m_owner = nullptr;
    QVBoxLayout* m_content = nullptr;
    QVBoxLayout* m_rows = nullptr;
    ScrollBar* m_scrollBar = nullptr;
};

class AntSelectOptionWidget : public QWidget
{
public:
    AntSelectOptionWidget(AntSelect* select, int index, QWidget* parent)
        : QWidget(parent),
          m_select(select),
          m_index(index)
    {
        setAttribute(Qt::WA_Hover, true);
        setMouseTracking(true);
        setFixedHeight(antTheme->tokens().controlHeight);
        setCursor(Qt::PointingHandCursor);
    }

    void setIndex(int index)
    {
        m_index = index;
        update();
    }

    int index() const
    {
        return m_index;
    }

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(AntEnterEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    AntSelect* m_select = nullptr;
    int m_index = -1;
};
