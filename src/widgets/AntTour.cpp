#include "AntTour.h"

#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>

#include "AntButton.h"
#include "core/AntTheme.h"
#include "widgets/AntFeedbackOverlay_p.h"

namespace
{

class TourTooltip : public QWidget
{
public:
    explicit TourTooltip(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TranslucentBackground, true);
        AntFeedbackOverlay::installPanelShadow(this, [this] { return contentsRect(); });
    }

    void setPlacement(Qt::Alignment side, int coordinate)
    {
        const int arrow = antTheme->tokens().paddingXS;
        setContentsMargins(side == Qt::AlignRight ? arrow : 0,
                           side == Qt::AlignBottom ? arrow : 0,
                           side == Qt::AlignLeft ? arrow : 0,
                           side == Qt::AlignTop ? arrow : 0);
        m_side = side;
        m_coordinate = coordinate;
        update();
    }

    int step = 0;
    int steps = 0;
    int footerWidth = 0;

protected:
    void paintEvent(QPaintEvent*) override
    {
        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF card = contentsRect();
        QPainterPath bubble;
        bubble.addRoundedRect(card, token.borderRadiusLG, token.borderRadiusLG);
        if (m_side)
        {
            const bool vertical = (m_side == Qt::AlignBottom || m_side == Qt::AlignTop);
            const qreal length = vertical ? card.width() : card.height();
            const qreal arrow = token.paddingXS;
            const qreal limit = qMin(length / 2, arrow + token.borderRadiusLG);
            const qreal axis = qBound(limit, qreal(m_coordinate), length - limit);
            QPointF base;
            QPointF tip;
            if (vertical)
            {
                base = QPointF(axis, m_side == Qt::AlignBottom ? card.top() : card.bottom());
                tip = base + QPointF(0, m_side == Qt::AlignBottom ? -arrow : arrow);
            }
            else
            {
                base = QPointF(m_side == Qt::AlignRight ? card.left() : card.right(), axis);
                tip = base + QPointF(m_side == Qt::AlignRight ? -arrow : arrow, 0);
            }
            const QPointF tangent = vertical ? QPointF(arrow, 0) : QPointF(0, arrow);
            bubble.moveTo(base - tangent);
            bubble.lineTo(tip);
            bubble.lineTo(base + tangent);
            bubble.closeSubpath();
        }
        painter.fillPath(bubble, token.colorBgElevated);

        if (steps > 1)
        {
            const int diameter = 6;
            const int available = qMax(0, int(card.width()) - 2 * token.padding - footerWidth);
            const int count = qMin(steps, available / (2 * diameter));
            const int start = qBound(0, step - count / 2, steps - count);
            const qreal top = card.bottom() - token.padding - token.controlHeightSM;
            painter.setPen(Qt::NoPen);
            for (int i = 0; i < count; ++i)
            {
                painter.setBrush(i + start == step ? token.colorPrimary : token.colorFill);
                painter.drawEllipse(QRectF(card.left() + token.padding + i * 2 * diameter, top, diameter, diameter));
            }
        }
    }

private:
    Qt::Alignment m_side;
    int m_coordinate = 0;
};

class TourOverlay : public QDialog
{
public:
    QLabel* titleLabel = nullptr;
    QLabel* descLabel = nullptr;
    AntButton* prevBtn = nullptr;
    AntButton* nextBtn = nullptr;
    AntButton* closeBtn = nullptr;
    QPointer<QWidget> target;
    QMetaObject::Connection targetDestroyedConnection;
    TourTooltip* tooltip = nullptr;
    QPointer<QWidget> host;
    Qt::Alignment placement;
    QRect targetRect;
    QRect spotlightRect;
    QString cachedTitle;
    QString cachedDescription;
    QString cachedNextText;
    bool cachedPrevVisible = false;
    int targetGeometryApplyCount = 0;
    int targetGeometrySkipCount = 0;
    int tooltipGeometryApplyCount = 0;
    int tooltipGeometrySkipCount = 0;
    int contentApplyCount = 0;
    int contentSkipCount = 0;
    int dirtyUpdateCount = 0;
    QString lastUpdateMode;

    TourOverlay(QWidget* parent)
        : QDialog(parent, Qt::FramelessWindowHint)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setModal(true);
        host = parent;
        parent->installEventFilter(this);
        tooltip = new TourTooltip(this);
        tooltip->setObjectName(QStringLiteral("AntTourTooltip"));
        auto* lay = new QVBoxLayout(tooltip);
        lay->setSizeConstraint(QLayout::SetNoConstraint);
        const auto& token = antTheme->tokens();
        lay->setContentsMargins(token.padding, token.padding, token.padding, token.padding);
        lay->setSpacing(token.paddingXS);

        auto* titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(8);
        titleLabel = new QLabel(tooltip);
        titleLabel->setWordWrap(true);
        titleLabel->setTextFormat(Qt::PlainText);
        titleLabel->setAttribute(Qt::WA_TranslucentBackground, true);
        titleLabel->setAutoFillBackground(false);
        closeBtn = new AntButton();
        closeBtn->setButtonType(Ant::ButtonType::Text);
        closeBtn->setButtonSize(Ant::Size::Small);
        closeBtn->setButtonIconType(Ant::IconType::Close);

        titleRow->addWidget(titleLabel);
        titleRow->addWidget(closeBtn, 0, Qt::AlignTop);
        lay->addLayout(titleRow);

        descLabel = new QLabel(tooltip);
        descLabel->setWordWrap(true);
        descLabel->setTextFormat(Qt::PlainText);
        descLabel->setAttribute(Qt::WA_TranslucentBackground, true);
        descLabel->setAutoFillBackground(false);
        lay->addWidget(descLabel);

        auto* btnRow = new QHBoxLayout();
        btnRow->setContentsMargins(0, 0, 0, 0);
        btnRow->setSpacing(8);
        prevBtn = new AntButton(QStringLiteral("Previous"));
        prevBtn->setButtonSize(Ant::Size::Small);
        nextBtn = new AntButton(QStringLiteral("Next"));
        nextBtn->setButtonType(Ant::ButtonType::Primary);
        nextBtn->setButtonSize(Ant::Size::Small);
        btnRow->addStretch();
        btnRow->addWidget(prevBtn);
        btnRow->addWidget(nextBtn);
        lay->addLayout(btnRow);

        connect(antTheme, &AntTheme::themeChanged, this, [this] { positionTooltip(); });
    }

    ~TourOverlay() override
    {
        if (host)
            host->removeEventFilter(this);
        if (target)
        {
            target->removeEventFilter(this);
        }
    }

    QRect setTarget(QWidget* t)
    {
        if (target == t)
        {
            return updateTargetGeometry();
        }
        if (target)
        {
            target->removeEventFilter(this);
        }
        if (targetDestroyedConnection)
        {
            disconnect(targetDestroyedConnection);
            targetDestroyedConnection = QMetaObject::Connection();
        }
        target = t;
        if (target)
        {
            target->installEventFilter(this);
            targetDestroyedConnection = connect(t, &QObject::destroyed, this, [this]() {
                target.clear();
                updateTargetGeometry();
                positionTooltip();
            });
        }
        return updateTargetGeometry();
    }

    QRect updateTargetGeometry()
    {
        QRect nextTargetRect;
        QRect nextSpotlightRect;
        if (target && target->isVisible())
        {
            QPoint tl = target->mapToGlobal(QPoint(0, 0));
            tl = mapFromGlobal(tl);
            nextTargetRect = QRect(tl, target->size());
            nextSpotlightRect = nextTargetRect.adjusted(-6, -6, 6, 6);
        }

        if (nextTargetRect == targetRect && nextSpotlightRect == spotlightRect)
        {
            ++targetGeometrySkipCount;
            lastUpdateMode = QStringLiteral("targetSkip");
            return QRect();
        }

        const QRect dirty = spotlightRect.united(nextSpotlightRect).adjusted(-6, -6, 6, 6).intersected(rect());
        targetRect = nextTargetRect;
        spotlightRect = nextSpotlightRect;
        ++targetGeometryApplyCount;
        ++dirtyUpdateCount;
        lastUpdateMode = QStringLiteral("target");
        if (!dirty.isEmpty())
        {
            update(dirty);
        }
        else
        {
            update();
        }
        return dirty;
    }

    bool syncContent(const AntTourStep& step, bool isLast, bool prevVisible)
    {
        const QString nextText = isLast ? QStringLiteral("Finish") : QStringLiteral("Next");
        if (cachedTitle == step.title &&
            cachedDescription == step.description &&
            cachedNextText == nextText &&
            cachedPrevVisible == prevVisible)
        {
            ++contentSkipCount;
            lastUpdateMode = QStringLiteral("contentSkip");
            return false;
        }

        cachedTitle = step.title;
        cachedDescription = step.description;
        cachedNextText = nextText;
        cachedPrevVisible = prevVisible;
        titleLabel->setText(step.title);
        descLabel->setText(step.description);
        descLabel->setVisible(!step.description.isEmpty());
        nextBtn->setText(nextText);
        prevBtn->setVisible(prevVisible);
        ++contentApplyCount;
        lastUpdateMode = QStringLiteral("content");
        return true;
    }

    bool syncTooltipGeometry(const QRect& geometry)
    {
        if (tooltip->geometry() == geometry)
        {
            ++tooltipGeometrySkipCount;
            lastUpdateMode = QStringLiteral("tooltipSkip");
            return false;
        }
        tooltip->setGeometry(geometry);
        ++tooltipGeometryApplyCount;
        lastUpdateMode = QStringLiteral("tooltip");
        return true;
    }

    void positionTooltip()
    {
        const auto& token = antTheme->tokens();
        const int padding = token.padding;
        const int lineHeight = qRound(token.fontSize * token.lineHeight);
        const int arrow = token.paddingXS;
        const int gap = token.paddingXXS;
        const int margin = token.paddingXS;
        for (QLabel* label : {titleLabel, descLabel})
        {
            auto font = label->font();
            font.setPixelSize(token.fontSize);
            font.setWeight(label == titleLabel ? QFont::DemiBold : QFont::Normal);
            label->setFont(font);
            auto palette = label->palette();
            palette.setColor(QPalette::WindowText, token.colorText);
            label->setPalette(palette);
        }
        closeBtn->setButtonIconColor(token.colorTextTertiary);
        closeBtn->setFixedSize(lineHeight, lineHeight);
        tooltip->footerWidth = nextBtn->sizeHint().width() + token.marginXS;
        if (cachedPrevVisible)
            tooltip->footerWidth += prevBtn->sizeHint().width() + token.marginXS;
        const int dotsWidth = tooltip->steps > 1 ? qMin(tooltip->steps, 32) * 12 - 6 : 0;
        const int titleExtra = lineHeight + token.marginXS;
        const int naturalWidth = qMax(titleLabel->fontMetrics().horizontalAdvance(cachedTitle) + titleExtra,
                                      descLabel->fontMetrics().horizontalAdvance(cachedDescription));
        const int fit = 2 * padding + qMax(naturalWidth, tooltip->footerWidth + dotsWidth);
        const int w = qMax(1, qMin(qMin(520, width() - 2 * margin - arrow), fit));
        const auto textHeight = [lineHeight](QLabel* label, int available) {
            const int h = label->heightForWidth(qMax(1, available));
            const int fontLine = qMax(1, label->fontMetrics().lineSpacing());
            return qMax(1, qRound(qreal(h) / fontLine)) * lineHeight;
        };
        titleLabel->setFixedHeight(textHeight(titleLabel, w - 2 * padding - titleExtra));
        descLabel->setFixedHeight(textHeight(descLabel, w - 2 * padding));
        int h = 2 * padding + titleLabel->height() + token.paddingXS + token.controlHeightSM;
        if (!cachedDescription.isEmpty())
            h += descLabel->height() + token.paddingXS;

        const QRect anchor = spotlightRect;
        int x = (width() - w) / 2;
        int y = (height() - h) / 2;
        Qt::Alignment side;
        QSize size(w, h);
        int arrowCenter = 0;
        if (anchor.isValid())
        {
            const QPoint center = anchor.topLeft() + QPoint(anchor.width() / 2, anchor.height() / 2);
            const bool horizontal = placement == Qt::AlignLeft || placement == Qt::AlignRight;
            const int before = horizontal ? anchor.x() : anchor.y();
            const int after = horizontal ? width() - anchor.right() - 1 : height() - anchor.bottom() - 1;
            const int required = (horizontal ? w : h) + arrow + margin + gap;
            bool preferBefore = placement == Qt::AlignTop || placement == Qt::AlignLeft;
            if ((preferBefore ? before : after) < required)
                preferBefore = before > after;
            if (horizontal)
            {
                side = preferBefore ? Qt::AlignLeft : Qt::AlignRight;
                size.rwidth() += arrow;
                x = preferBefore ? anchor.left() - gap - size.width() : anchor.right() + 1 + gap;
                y = center.y() - h / 2;
            }
            else
            {
                side = preferBefore ? Qt::AlignTop : Qt::AlignBottom;
                size.rheight() += arrow;
                x = center.x() - w / 2;
                y = preferBefore ? anchor.top() - gap - size.height() : anchor.bottom() + 1 + gap;
            }
            x = qBound(margin, x, qMax(margin, width() - size.width() - margin));
            y = qBound(margin, y, qMax(margin, height() - size.height() - margin));
            arrowCenter = horizontal ? center.y() - y : center.x() - x;
        }
        tooltip->setPlacement(side, arrowCenter);
        syncTooltipGeometry(QRect(QPoint(x, y), size));
        tooltip->layout()->activate();
        update();
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == host && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
        {
            setGeometry(QRect(host->mapToGlobal(QPoint()), host->size()));
            updateTargetGeometry();
            positionTooltip();
        }
        else if (watched == target)
        {
            switch (event->type())
            {
            case QEvent::Move:
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::Hide:
                updateTargetGeometry();
                positionTooltip();
                break;
            default:
                break;
            }
        }
        return QDialog::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent*) override
    {
        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QPainterPath mask;
        mask.addRect(QRectF(rect()));
        if (!spotlightRect.isEmpty())
        {
            QPainterPath hole;
            hole.addRoundedRect(QRectF(spotlightRect), token.borderRadiusXS, token.borderRadiusXS);
            mask = mask.subtracted(hole);
        }
        QColor shade = token.colorBgMask;
        shade.setAlphaF(0.5);
        painter.fillPath(mask, shade);
    }
};

} // namespace

AntTour::AntTour(QObject* parent) : QObject(parent) {}

AntTour::~AntTour()
{
    QDialog* overlay = m_overlay.data();
    m_overlay.clear();
    m_current = -1;
    if (overlay)
    {
        overlay->hide();
        delete overlay;
    }
}

void AntTour::addStep(const AntTourStep& step)
{
    m_steps.append(step);
    m_stepTargets.append(QPointer<QWidget>(step.target));
}

void AntTour::start(int index)
{
    if (m_steps.isEmpty()) return;
    if (index < 0 || index >= m_steps.size()) return;
    if (m_overlay)
    {
        showStep(index);
        m_overlay->raise();
        return;
    }

    QWidget* target = m_stepTargets.value(index).data();
    QWidget* owner = qobject_cast<QWidget*>(parent());
    auto* topWidget = target ? target->window() : (owner ? owner->window() : QApplication::activeWindow());
    if (!topWidget) { for (auto* w : QApplication::topLevelWidgets()) { if (w->isWindow()) { topWidget = w; break; } } }
    if (!topWidget) return;

    m_overlay = new TourOverlay(topWidget);
    m_overlay->resize(topWidget->size());
    m_overlay->move(topWidget->mapToGlobal(QPoint(0, 0)));

    auto* overlay = dynamic_cast<TourOverlay*>(m_overlay.data());
    connect(overlay, &QDialog::rejected, this, &AntTour::close);
    connect(overlay->prevBtn, &QPushButton::clicked, this, &AntTour::prev);
    connect(overlay->nextBtn, &QPushButton::clicked, this, &AntTour::next);
    connect(overlay->closeBtn, &QPushButton::clicked, this, &AntTour::close);

    showStep(index);
    m_overlay->show();
    syncTourPerfCounters();
}

void AntTour::next()
{
    if (m_current + 1 < m_steps.size()) showStep(m_current + 1);
    else close();
}

void AntTour::prev()
{
    if (m_current > 0) showStep(m_current - 1);
}

void AntTour::close()
{
    if (m_overlay)
    {
        m_overlay->hide();
        m_overlay->deleteLater();
        m_overlay.clear();
    }
    m_current = -1;
    syncTourPerfCounters();
    Q_EMIT finished();
}

void AntTour::showStep(int index)
{
    if (!m_overlay || index < 0 || index >= m_steps.size()) return;
    m_current = index;
    const auto& step = m_steps[m_current];

    auto* overlay = dynamic_cast<TourOverlay*>(m_overlay.data());
    overlay->syncContent(step, index == m_steps.size() - 1, index > 0);
    overlay->tooltip->step = index;
    overlay->tooltip->steps = m_steps.size();
    overlay->placement = step.placement;
    overlay->setTarget(m_stepTargets.value(index).data());
    overlay->positionTooltip();

    syncTourPerfCounters();
    Q_EMIT stepChanged(m_current);
}

void AntTour::syncTourPerfCounters() const
{
    auto* self = const_cast<AntTour*>(this);
    const auto* overlay = dynamic_cast<const TourOverlay*>(m_overlay.data());
    self->setProperty("antTourOverlayVisible", overlay && overlay->isVisible());
    self->setProperty("antTourCurrentIndex", m_current);
    self->setProperty("antTourTargetGeometryApplyCount", overlay ? overlay->targetGeometryApplyCount : 0);
    self->setProperty("antTourTargetGeometrySkipCount", overlay ? overlay->targetGeometrySkipCount : 0);
    self->setProperty("antTourTooltipGeometryApplyCount", overlay ? overlay->tooltipGeometryApplyCount : 0);
    self->setProperty("antTourTooltipGeometrySkipCount", overlay ? overlay->tooltipGeometrySkipCount : 0);
    self->setProperty("antTourContentApplyCount", overlay ? overlay->contentApplyCount : 0);
    self->setProperty("antTourContentSkipCount", overlay ? overlay->contentSkipCount : 0);
    self->setProperty("antTourDirtyUpdateCount", overlay ? overlay->dirtyUpdateCount : 0);
    self->setProperty("antTourLastUpdateMode", overlay ? overlay->lastUpdateMode : QString());
}
