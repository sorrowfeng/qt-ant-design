#pragma once

#include <QCommonStyle>
#include <QEvent>
#include <QFocusFrame>
#include <QPainter>
#include <QPointer>

#include "AntStyleBase.h"
#include "AntTheme.h"

// A sibling QFocusFrame tracks the control's geometry without reserving layout
// space or clipping the two-pixel outline to the control's own paint device.
class AntFocusRing final : public QFocusFrame
{
    class RingStyle final : public QCommonStyle
    {
    public:
        explicit RingStyle(int margin) : m_margin(margin) {}

        int pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override
        {
            if (metric == PM_FocusFrameHMargin || metric == PM_FocusFrameVMargin)
                return m_margin;
            return QCommonStyle::pixelMetric(metric, option, widget);
        }

        int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget, QStyleHintReturn* data) const override
        {
            if (hint == SH_FocusFrame_Mask || hint == SH_FocusFrame_AboveWidget)
                return 0;
            return QCommonStyle::styleHint(hint, option, widget, data);
        }
    private:
        int m_margin;
    };

public:
    static void sync(QPointer<AntFocusRing>& ring, QWidget* target, bool active,
                     qreal radius, const QColor& background)
    {
        if (!active || !target->isEnabled() || target->isWindow() || !target->parentWidget())
        {
            if (ring)
                ring->setWidget(nullptr);
            return;
        }
        if (!ring)
            ring = new AntFocusRing(target, antTheme->tokens().controlOutlineWidth);
        ring->m_radius = radius;
        ring->m_color = outlineColor(background, antTheme->tokens().colorBgContainer);
        if (ring->widget() != target)
            ring->setWidget(target);
        ring->update();
    }

    // Buttons reserve no layout space for their shadow or keyboard outline.
    // A switch can be wider than its track, so its outline uses the track bounds.
    static void syncButton(QPointer<AntFocusRing>& ring, QWidget* target, bool focused,
                           int radius, const QColor& shadow = Qt::transparent, const QRectF& body = {})
    {
        if ((!focused && !shadow.alpha()) || !target->isEnabled() || target->isWindow() || !target->parentWidget())
        {
            if (ring)
                ring->setWidget(nullptr);
            return;
        }
        if (!ring)
            ring = new AntFocusRing(target, AntStyleBase::focusPaddingFor());
        ring->m_button = true;
        ring->m_body = body;
        ring->m_focused = focused;
        ring->m_radius = radius;
        ring->m_shadow = shadow;
        if (ring->widget() != target)
            ring->setWidget(target);
        ring->update();
    }

private:
    AntFocusRing(QWidget* target, int margin) : QFocusFrame(target->parentWidget()), m_margin(margin)
    {
        auto* ringStyle = new RingStyle(margin);
        ringStyle->setParent(this);
        setStyle(ringStyle);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        connect(target, &QObject::destroyed, this, [this]() { delete this; });
    }

    // Recover antd's translucent outline from its composite over colorBgContainer.
    static QColor outlineColor(const QColor& fill, const QColor& base)
    {
        if (fill.alpha() != 255)
            return fill;
        for (int opacity = 1; opacity < 100; ++opacity)
        {
            const auto channel = [opacity](int value, int bg) {
                return qRound(bg + (value - bg) * 100.0 / opacity);
            };
            const int r = channel(fill.red(), base.red());
            const int g = channel(fill.green(), base.green());
            const int b = channel(fill.blue(), base.blue());
            if (r >= 0 && g >= 0 && b >= 0 && r <= 255 && g <= 255 && b <= 255)
                return QColor(r, g, b, qRound(255.0 * opacity / 100));
        }
        return fill;
    }

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == widget() && event->type() == QEvent::ParentAboutToChange)
        {
            setWidget(nullptr);
            return false;
        }
        return QFocusFrame::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent*) override
    {
        if (!widget())
            return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        if (m_button)
        {
            const QRectF body = (m_body.isEmpty() ? QRectF(widget()->rect()) : m_body).translated(m_margin, m_margin);
            AntStyleBase::drawButtonBottomShadow(&painter, body, qRound(m_radius), m_shadow);
            if (m_focused)
                AntStyleBase::drawButtonFocusOutline(&painter, body, qRound(m_radius));
            return;
        }
        const qreal width = antTheme->tokens().controlOutlineWidth;
        const qreal half = width / 2;
        painter.setPen(QPen(m_color, width));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(half, half, -half, -half), m_radius + half, m_radius + half);
    }

    const int m_margin;
    bool m_button = false;
    bool m_focused = false;
    QRectF m_body;
    QColor m_shadow;
    qreal m_radius = 0;
    QColor m_color;
};
