#pragma once

#include "core/AntTheme.h"
#include "core/AntFocusRing_p.h"
#include "styles/AntIconPainter.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPointer>
#include <QWidget>

#include <cmath>

namespace AntFeedbackOverlay
{
inline void drawIcon(QPainter& painter, Ant::IconType type, const QRectF& rect, const QColor& color,
                     Ant::IconTheme theme = Ant::IconTheme::Outlined)
{
    const int size = qRound(rect.width() * painter.device()->devicePixelRatioF());
    const auto icon = AntIcon::renderPixmap(AntIcon::iconNameForType(type), size, color, {}, theme);
    if (!icon.isNull())
        painter.drawPixmap(rect, icon, icon.rect());
    else
        AntIconPainter::drawIcon(painter, type, rect, color, theme, antTheme->tokens().colorBgElevated);
}

// The three CSS box-shadow layers, approximated as nested rounded contours.
// Distribute each layer's opacity over its Gaussian profile. This preserves
// the much lower alpha of the dark theme's white shadow token.
inline void drawShadow(QPainter& painter, const QRectF& surface, qreal radius, qreal strength)
{
    painter.save();
    painter.setPen(Qt::NoPen);
    const auto layer = [&](int y, int blur, int spread, qreal opacity) {
        QColor color = antTheme->tokens().colorShadow;
        const qreal alpha = color.alpha() * opacity * strength;
        int drawn = 0;
        for (int d = blur * 2; d >= -blur * 2 && d + spread + y >= 0; --d)
        {
            const qreal cdf = 0.5 * std::erfc((d - 0.5) * std::sqrt(2.0) / blur);
            const int amount = qRound(alpha * cdf) - drawn;
            if (amount <= 0)
                continue;
            color.setAlpha(amount);
            painter.setBrush(color);
            const qreal distance = spread + d;
            const qreal corner = qMax<qreal>(0, radius + distance);
            painter.drawRoundedRect(surface.adjusted(-distance, y - distance, distance, y + distance), corner, corner);
            drawn += amount;
        }
    };
    layer(9, 28, 8, 0.05);
    layer(6, 16, 0, 0.08);
    layer(3, 6, -4, 0.12);
    painter.restore();
}

class CloseButton final : public QAbstractButton
{
public:
    CloseButton(int side, QWidget* parent) : QAbstractButton(parent)
    {
        setFixedSize(side, side);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setAccessibleName(QCoreApplication::translate("AntFeedbackOverlay", "Close"));
    }

    QSize sizeHint() const override { return size(); }

protected:
    void focusInEvent(QFocusEvent* event) override
    {
        QAbstractButton::focusInEvent(event);
        AntFocusRing::syncButton(m_focusRing, this, event->reason() != Qt::MouseFocusReason,
                                 antTheme->tokens().borderRadiusSM);
    }

    void focusOutEvent(QFocusEvent* event) override
    {
        AntFocusRing::syncButton(m_focusRing, this, false, 0);
        QAbstractButton::focusOutEvent(event);
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        {
            event->accept();
            click();
            return;
        }
        QAbstractButton::keyPressEvent(event);
    }

    void enterEvent(AntEnterEvent* event) override { QAbstractButton::enterEvent(event); update(); }
    void leaveEvent(QEvent* event) override { QAbstractButton::leaveEvent(event); update(); }

    void paintEvent(QPaintEvent*) override
    {
        const auto& t = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(isDown() ? t.colorFillSecondary : underMouse() ? t.colorFillTertiary : QColor(Qt::transparent));
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), t.borderRadiusSM, t.borderRadiusSM);
        QRectF icon(0, 0, t.fontSizeLG, t.fontSizeLG);
        icon.moveCenter(QRectF(rect()).center());
        drawIcon(painter, Ant::IconType::Close, icon, underMouse() ? t.colorText : t.colorTextTertiary);
    }

private:
    QPointer<AntFocusRing> m_focusRing;
};

inline bool cycleFocus(QWidget* overlay, bool next)
{
    QWidget* start = QApplication::focusWidget();
    if (!start || !overlay->isAncestorOf(start))
        start = overlay;
    QWidget* current = start;
    do
    {
        current = next ? current->nextInFocusChain() : current->previousInFocusChain();
        if (overlay->isAncestorOf(current) && current->isVisibleTo(overlay) && current->isEnabled()
            && (current->focusPolicy() & Qt::TabFocus) && !current->focusProxy())
        {
            current->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
            return true;
        }
    } while (current != start);
    return true;
}

inline void rememberFocus(QWidget* overlay, QPointer<QWidget>& previous)
{
    QWidget* focused = QApplication::focusWidget();
    if (focused && focused != overlay && !overlay->isAncestorOf(focused) && focused->window() == overlay->window())
        previous = focused;
}

inline void hideAndRestoreFocus(QWidget* overlay, QPointer<QWidget>& previous)
{
    QWidget* focused = QApplication::focusWidget();
    const bool restore = !focused || focused == overlay || overlay->isAncestorOf(focused);
    const QPointer<QWidget> target = previous;
    previous.clear();
    overlay->hide();
    if (restore && target && target->isVisible() && target->isEnabled() && target->window() == overlay->window())
        target->setFocus(Qt::OtherFocusReason);
}
}
