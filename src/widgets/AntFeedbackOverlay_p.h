#pragma once

#include "core/AntTheme.h"
#include "core/AntFocusRing_p.h"
#include "styles/AntIconPainter.h"
#include "styles/AntPopupShadow_p.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFocusEvent>
#include <QGraphicsDropShadowEffect>
#include <QKeyEvent>
#include <QPainter>
#include <QPointer>
#include <QWidget>

#include <functional>
#include <utility>

namespace AntFeedbackOverlay
{
// A regular card has a smaller shadow than floating feedback panels.
inline void installCardShadow(QWidget* panel)
{
    auto* shadow = new QGraphicsDropShadowEffect(panel);
    panel->setGraphicsEffect(shadow);
    const auto refresh = [panel, shadow]() {
        const auto& token = antTheme->tokens();
        QColor color = token.colorShadow;
        color.setAlphaF(color.alphaF() * 0.12);
        const qreal dpr = panel->devicePixelRatioF();
        shadow->setColor(color);
        shadow->setBlurRadius(token.borderRadius * dpr);
        shadow->setOffset(0, 2 * dpr);
    };
    QObject::connect(antTheme, &AntTheme::themeChanged, shadow, refresh);
    refresh();
}

// Embedded panels have no transparent window margins. Expand only the paint
// bounds so the layout and hit area keep their original dimensions.
class PanelShadow final : public QGraphicsEffect
{
public:
    explicit PanelShadow(QWidget* panel, std::function<QRectF()> surface)
        : QGraphicsEffect(panel), m_surface(std::move(surface))
    {
        connect(antTheme, &AntTheme::themeChanged, this, &QGraphicsEffect::update);
    }

    QRectF boundingRectFor(const QRectF& source) const override
    {
        constexpr int margin = AntPopupShadow::Margin;
        return source.adjusted(-margin, -margin, margin, margin);
    }

protected:
    void draw(QPainter* painter) override
    {
        AntPopupShadow::drawForPanel(*painter, m_surface ? m_surface() : sourceBoundingRect());
        // drawSource() can apply the child offset twice during QWidget::render().
        QPoint offset;
        const auto source = sourcePixmap(Qt::LogicalCoordinates, &offset, NoPad);
        painter->drawPixmap(offset, source);
    }

private:
    std::function<QRectF()> m_surface;
};

inline void installPanelShadow(QWidget* panel, std::function<QRectF()> surface = {})
{
    panel->setGraphicsEffect(new PanelShadow(panel, std::move(surface)));
}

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

inline QPixmap panelShadowPixmap(const QSize& size, qreal ratio, const QRectF& panel)
{
    QPixmap pixmap((size * ratio).expandedTo(QSize(1, 1)));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    AntPopupShadow::drawForPanel(painter, panel, QRectF(QPointF(), QSizeF(pixmap.size()) / ratio));
    painter.end();
    return pixmap;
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
