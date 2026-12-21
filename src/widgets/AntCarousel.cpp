#include "AntCarousel.h"

#include <QAbstractAnimation>
#include <QEasingCurve>
#include <QEvent>
#include <QHideEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>

#include <algorithm>
#include <utility>

#include "core/AntCompat.h"
#include "core/AntTheme.h"

namespace
{
bool verticalSlides(const AntCarousel& carousel)
{
    return carousel.dotPlacement() == Ant::EdgePlacement::Start || carousel.dotPlacement() == Ant::EdgePlacement::End;
}

// Drawing and hit testing must use the same geometry, including the wider active indicator.
QRectF dotRect(const AntCarousel& carousel, int index)
{
    const bool vertical = verticalSlides(carousel);
    const qreal length = vertical ? carousel.height() : carousel.width();
    const qreal extent = vertical ? carousel.width() : carousel.height();
    const bool start = carousel.dotPlacement() == Ant::EdgePlacement::Start;
    const bool nearEdge = vertical ? (start != carousel.isRightToLeft())
                                   : carousel.dotPlacement() == Ant::EdgePlacement::Top;
    const qreal cross = nearEdge ? 12.0 : extent - 15.0;
    const qreal width = index == carousel.currentIndex() ? 24.0 : 16.0;
    qreal offset = (length - 24.0 * carousel.count()) / 2.0 + 24.0 * index;
    if (index > carousel.currentIndex())
        offset += 8.0;
    if (!vertical && carousel.isRightToLeft())
        offset = length - offset - width;
    return vertical ? QRectF(cross, offset, 3.0, width) : QRectF(offset, cross, width, 3.0);
}

QRect arrowRect(const AntCarousel& carousel, bool previous)
{
    const int size = 16;
    const int offset = antTheme->tokens().marginXS;
    if (verticalSlides(carousel))
        return QRect((carousel.width() - size) / 2, previous ? offset : carousel.height() - offset - size, size, size);
    const bool left = previous != carousel.isRightToLeft();
    return QRect(left ? offset : carousel.width() - offset - size, (carousel.height() - size) / 2, size, size);
}

class CarouselDotsOverlay : public QWidget
{
public:
    explicit CarouselDotsOverlay(AntCarousel* carousel)
        : QWidget(carousel)
        , m_carousel(carousel)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_TranslucentBackground);
        setAutoFillBackground(false);
    }

    void setHoveredControl(int index)
    {
        if (m_hoveredControl == index)
            return;
        m_hoveredControl = index;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (!m_carousel || m_carousel->count() <= 1)
            return;

        const auto& token = antTheme->tokens();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);

        const int count = m_carousel->count();
        if (m_carousel->showDots())
        {
            for (int i = 0; i < count; ++i)
            {
                QColor color = token.colorBgContainer;
                color.setAlphaF(i == m_carousel->currentIndex() ? 1.0 : (i == m_hoveredControl ? 0.75 : 0.2));
                painter.setBrush(color);
                painter.drawRoundedRect(dotRect(*m_carousel, i), 1.5, 1.5);
            }
        }

        if (m_carousel->manualNavigationEnabled() && m_carousel->showArrows() && count > 1)
        {
            for (const bool previous : {true, false})
            {
                const QRect rect = arrowRect(*m_carousel, previous);
                painter.save();
                painter.translate(QRectF(rect).center());
                const bool vertical = verticalSlides(*m_carousel);
                if (vertical)
                    painter.rotate(90);
                const bool pointsLeft = vertical ? previous : previous != m_carousel->isRightToLeft();
                if (!pointsLeft)
                    painter.rotate(180);
                painter.setOpacity(m_hoveredControl == (previous ? -2 : -3) ? 1.0 : 0.4);
                painter.setPen(QPen(token.colorTextLightSolid, 2, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
                painter.setBrush(Qt::NoBrush);
                QPainterPath path;
                path.moveTo(0.7, -7.3);
                path.lineTo(-6.6, 0);
                path.lineTo(0.7, 7.3);
                painter.drawPath(path);
                painter.restore();
            }
        }
    }

private:
    int m_hoveredControl = -1; // -2 previous, -3 next, nonnegative dot index
    AntCarousel* m_carousel = nullptr;
};
}

// Keep the incoming slide live and paint the outgoing frame above it. Never
// replace a graphics effect installed by the owner of either slide.
class AntCarousel::FadeOverlay final : public QWidget
{
public:
    explicit FadeOverlay(AntCarousel* parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        hide();
    }

    void capture(QWidget* from)
    {
        QPixmap frame = from->grab();
        if (!m_frame.isNull() && !frame.isNull())
        {
            // A second navigation during a fade starts from the displayed blend.
            QPainter painter(&frame);
            drawFrame(painter);
        }
        m_frame = frame;
    }

    void display(qreal progress)
    {
        m_opacity = 1.0 - progress;
        setGeometry(parentWidget()->rect());
        if (isHidden())
        {
            show();
            raise();
        }
        update();
    }

    void reset()
    {
        hide();
        m_frame = QPixmap();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        drawFrame(painter);
    }

private:
    void drawFrame(QPainter& painter)
    {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setOpacity(m_opacity);
        painter.drawPixmap(rect(), m_frame);
    }

    qreal m_opacity = 1.0;
    QPixmap m_frame;
};

AntCarousel::AntCarousel(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_timer = new QTimer(this);
    m_timer->setInterval(m_interval);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        if (!shouldAutoPlayTimerRun())
        {
            updateAutoPlayTimer();
            return;
        }
        if (isTransitionRunning())
        {
            resetAutoPlayTimer();
            return;
        }
        setCurrentIndex(m_currentIndex + 1);
    });

    m_dotsOverlay = new CarouselDotsOverlay(this);
    m_dotsOverlay->hide();

    m_transitionAnimation = new QPropertyAnimation(this, "transitionProgress", this);
    m_transitionAnimation->setDuration(500);
    m_transitionAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_transitionAnimation, &QPropertyAnimation::finished, this, &AntCarousel::finishTransition);

    connect(antTheme, &AntTheme::themeChanged, this, [this]() {
        update();
        updateDotsOverlay();
    });
    updateAutoPlayTimer();
    syncCarouselPerfCounters();
}

AntCarousel::~AntCarousel()
{
    for (auto* slide : std::as_const(m_slides))
    {
        slide->removeEventFilter(this);
        disconnect(slide, &QObject::destroyed, this, &AntCarousel::slideDestroyed);
    }
}

void AntCarousel::setFade(bool fade)
{
    if (m_fade == fade)
        return;
    if (isTransitionRunning())
    {
        m_transitionAnimation->stop();
        finishTransition();
    }
    m_fade = fade;
    Q_EMIT fadeChanged(m_fade);
}

bool AntCarousel::autoPlay() const { return m_autoPlay; }
void AntCarousel::setAutoPlay(bool autoPlay)
{
    if (m_autoPlay == autoPlay) return;
    m_autoPlay = autoPlay;
    updateAutoPlayTimer();
    Q_EMIT autoPlayChanged(m_autoPlay);
}

int AntCarousel::interval() const { return m_interval; }
void AntCarousel::setInterval(int ms)
{
    if (m_interval == ms) return;
    m_interval = ms;
    m_timer->setInterval(ms);
    updateAutoPlayTimer();
    Q_EMIT intervalChanged(m_interval);
}

Ant::EdgePlacement AntCarousel::dotPlacement() const { return m_dotPlacement; }

void AntCarousel::setDotPlacement(Ant::EdgePlacement placement)
{
    if (m_dotPlacement == placement)
        return;
    m_dotPlacement = placement;
    layoutTransitionSlides();
    updateDotsOverlay();
    Q_EMIT dotPlacementChanged(placement);
}

bool AntCarousel::showDots() const { return m_showDots; }
void AntCarousel::setShowDots(bool show)
{
    if (m_showDots == show) return;
    m_showDots = show;
    updateDotsOverlay();
    Q_EMIT showDotsChanged(m_showDots);
}

bool AntCarousel::manualNavigationEnabled() const { return m_manualNavigationEnabled; }

void AntCarousel::setManualNavigationEnabled(bool enabled)
{
    if (m_manualNavigationEnabled == enabled)
        return;
    m_manualNavigationEnabled = enabled;
    updateDotsOverlay();
    Q_EMIT manualNavigationEnabledChanged(m_manualNavigationEnabled);
}

bool AntCarousel::showArrows() const { return m_showArrows; }

void AntCarousel::setShowArrows(bool show)
{
    if (m_showArrows == show)
        return;
    m_showArrows = show;
    updateDotsOverlay();
    Q_EMIT showArrowsChanged(m_showArrows);
}

int AntCarousel::currentIndex() const { return m_currentIndex; }
void AntCarousel::setCurrentIndex(int index)
{
    if (m_slides.isEmpty()) return;
    const int requestedIndex = index;
    index = (index % m_slides.size() + m_slides.size()) % m_slides.size();
    if (m_currentIndex == index) return;
    const int previous = m_currentIndex;
    m_currentIndex = index;
    startTransition(previous, m_currentIndex, requestedIndex);
    Q_EMIT currentIndexChanged(m_currentIndex);
}

qreal AntCarousel::transitionProgress() const { return m_transitionProgress; }

void AntCarousel::setTransitionProgress(qreal progress)
{
    const qreal nextProgress = std::clamp(progress, 0.0, 1.0);
    if (qFuzzyCompare(m_transitionProgress + 1.0, nextProgress + 1.0))
        return;
    m_transitionProgress = nextProgress;
    layoutTransitionSlides();
}

int AntCarousel::count() const { return m_slides.size(); }

void AntCarousel::addSlide(QWidget* widget)
{
    if (!widget || widget == this || widget->isAncestorOf(this) || m_slides.contains(widget))
        return;
    widget->setParent(this);
    widget->setMouseTracking(true);
    widget->installEventFilter(this);
    connect(widget, &QObject::destroyed, this, &AntCarousel::slideDestroyed);
    widget->hide();
    m_slides.append(widget);
    updateSlideVisibility();
    updateAutoPlayTimer();
}

void AntCarousel::removeSlide(int index)
{
    if (index < 0 || index >= m_slides.size()) return;
    auto* slide = m_slides.at(index);
    slide->removeEventFilter(this);
    disconnect(slide, &QObject::destroyed, this, &AntCarousel::slideDestroyed);
    slide->hide();
    slide->deleteLater();
    forgetSlide(index);
}

void AntCarousel::slideDestroyed(QObject* slide)
{
    for (int i = 0; i < count(); ++i)
    {
        if (m_slides.at(i) == slide)
        {
            forgetSlide(i);
            return;
        }
    }
}

void AntCarousel::forgetSlide(int index)
{
    m_transitionAnimation->stop();
    if (m_fadeOverlay)
        m_fadeOverlay->reset();
    m_previousIndex = -1;
    m_transitionProgress = 1.0;
    const int oldIndex = m_currentIndex;
    m_slides.removeAt(index);
    if (index < m_currentIndex)
        --m_currentIndex;
    else if (m_currentIndex >= count())
        m_currentIndex = 0;
    updateSlideVisibility();
    updateAutoPlayTimer();
    update();
    if (oldIndex != m_currentIndex)
        Q_EMIT currentIndexChanged(m_currentIndex);
}

void AntCarousel::clearSlides()
{
    m_transitionAnimation->stop();
    if (m_fadeOverlay)
        m_fadeOverlay->reset();
    for (auto* w : m_slides)
    {
        w->removeEventFilter(this);
        disconnect(w, &QObject::destroyed, this, &AntCarousel::slideDestroyed);
        w->hide();
        w->deleteLater();
    }
    m_slides.clear();
    m_currentIndex = 0;
    m_previousIndex = -1;
    m_transitionProgress = 1.0;
    updateDotsOverlay();
    updateAutoPlayTimer();
    update();
}

void AntCarousel::previous()
{
    const int previousIndex = m_currentIndex;
    setCurrentIndex(m_currentIndex - 1);
    if (previousIndex == m_currentIndex)
        resetAutoPlayTimer();
}

void AntCarousel::next()
{
    const int previousIndex = m_currentIndex;
    setCurrentIndex(m_currentIndex + 1);
    if (previousIndex == m_currentIndex)
        resetAutoPlayTimer();
}

bool AntCarousel::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::ParentChange)
    {
        auto* slide = qobject_cast<QWidget*>(watched);
        const int index = m_slides.indexOf(slide);
        if (index >= 0 && slide->parentWidget() != this)
        {
            slide->removeEventFilter(this);
            disconnect(slide, &QObject::destroyed, this, &AntCarousel::slideDestroyed);
            forgetSlide(index);
        }
    }
    if (event->type() == QEvent::MouseMove)
    {
        auto* slide = qobject_cast<QWidget*>(watched);
        if (slide && m_slides.contains(slide))
            updateNavigationHover(slide->mapTo(this, antEventPositionPoint(static_cast<QMouseEvent*>(event))));
    }
    if (event->type() == QEvent::MouseButtonRelease)
    {
        auto* slide = qobject_cast<QWidget*>(watched);
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (slide && mouseEvent->button() == Qt::LeftButton && m_slides.contains(slide))
        {
            const QPoint pos = slide->mapTo(this, antEventPositionPoint(mouseEvent));
            handleManualClick(pos, true);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AntCarousel::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange)
    {
        layoutTransitionSlides();
        updateDotsOverlay();
    }
    if (event->type() == QEvent::EnabledChange)
        updateAutoPlayTimer();
}

void AntCarousel::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    updateSlideVisibility();
    updateAutoPlayTimer();
}

void AntCarousel::hideEvent(QHideEvent* event)
{
    if (m_timer->isActive())
        m_timer->stop();
    m_restartAutoPlayAfterTransition = false;
    if (m_fade && isTransitionRunning())
    {
        m_transitionAnimation->stop();
        finishTransition();
    }
    syncCarouselPerfCounters();
    QWidget::hideEvent(event);
}

bool AntCarousel::shouldAutoPlayTimerRun() const
{
    return m_autoPlay && isVisible() && isEnabled() && m_slides.size() > 1;
}

bool AntCarousel::isTransitionRunning() const
{
    return m_previousIndex >= 0;
}

void AntCarousel::updateAutoPlayTimer()
{
    const bool shouldRun = shouldAutoPlayTimerRun();
    if (shouldRun && isTransitionRunning())
    {
        if (m_timer->isActive())
            m_timer->stop();
        m_restartAutoPlayAfterTransition = true;
        ++m_autoPlayTimerRefreshCount;
        syncCarouselPerfCounters();
        return;
    }

    if (shouldRun)
    {
        if (!m_timer->isActive())
            m_timer->start(m_interval);
        else if (m_timer->interval() != m_interval)
            m_timer->setInterval(m_interval);
        m_restartAutoPlayAfterTransition = false;
    }
    else if (m_timer->isActive())
    {
        m_timer->stop();
        m_restartAutoPlayAfterTransition = false;
    }
    else
    {
        m_restartAutoPlayAfterTransition = false;
    }

    ++m_autoPlayTimerRefreshCount;
    syncCarouselPerfCounters();
}

void AntCarousel::updateSlideVisibility()
{
    if (isTransitionRunning())
    {
        layoutTransitionSlides();
        return;
    }

    for (int i = 0; i < m_slides.size(); ++i)
    {
        if (i == m_currentIndex)
        {
            if (m_slides[i]->geometry() != rect())
            {
                m_slides[i]->setGeometry(rect());
                ++m_slideGeometryUpdateCount;
            }
            if (m_slides[i]->isHidden())
                m_slides[i]->show();
            m_slides[i]->raise();
        }
        else
        {
            if (!m_slides[i]->isHidden())
                m_slides[i]->hide();
        }
    }
    updateDotsOverlay(false);
    syncCarouselPerfCounters();
}

void AntCarousel::paintEvent(QPaintEvent*)
{
    const auto& token = antTheme->tokens();
    QPainter p(this);

    if (m_slides.isEmpty())
    {
        p.setPen(token.colorTextPlaceholder);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("No slides"));
        return;
    }
}

void AntCarousel::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton && handleManualClick(antEventPositionPoint(e), false))
    {
        e->accept();
        return;
    }
    QWidget::mousePressEvent(e);
}

void AntCarousel::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (isTransitionRunning())
        layoutTransitionSlides();
    else
        updateSlideVisibility();
}

void AntCarousel::updateDotsOverlay(bool repaint)
{
    if (!m_dotsOverlay)
        return;

    const bool shouldShow = m_slides.size() > 1 &&
                            (m_showDots || (m_manualNavigationEnabled && m_showArrows));
    bool needsPaint = repaint;
    if (m_dotsOverlay->geometry() != rect())
    {
        m_dotsOverlay->setGeometry(rect());
        ++m_dotsGeometryUpdateCount;
        needsPaint = true;
    }
    if (m_lastDotsVisible != shouldShow)
    {
        m_dotsOverlay->setVisible(shouldShow);
        m_lastDotsVisible = shouldShow;
        needsPaint = true;
    }
    const int slideCount = m_slides.size();
    if (m_lastDotsCount != slideCount || m_lastDotsActive != m_currentIndex)
    {
        m_lastDotsCount = slideCount;
        m_lastDotsActive = m_currentIndex;
        needsPaint = true;
    }

    if (shouldShow)
    {
        raiseDotsOverlay();
        if (needsPaint)
        {
            ++m_dotsPaintUpdateCount;
            m_dotsOverlay->update();
        }
    }
    syncCarouselPerfCounters();
}

void AntCarousel::raiseDotsOverlay()
{
    if (!m_dotsOverlay || !m_dotsOverlay->isVisible())
        return;
    m_dotsOverlay->raise();
    ++m_dotsRaiseCount;
}

void AntCarousel::updateNavigationHover(const QPoint& pos)
{
    int index = -1;
    if (m_manualNavigationEnabled && count() > 1)
    {
        index = dotIndexAt(pos);
        if (m_showArrows && arrowRect(*this, true).contains(pos))
            index = -2;
        else if (m_showArrows && arrowRect(*this, false).contains(pos))
            index = -3;
    }
    static_cast<CarouselDotsOverlay*>(m_dotsOverlay)->setHoveredControl(index);
    if (index != -1)
        setCursor(Qt::PointingHandCursor);
    else
        unsetCursor();
}

void AntCarousel::mouseMoveEvent(QMouseEvent* event)
{
    updateNavigationHover(antEventPositionPoint(event));
    QWidget::mouseMoveEvent(event);
}

void AntCarousel::leaveEvent(QEvent* event)
{
    updateNavigationHover(QPoint(-1, -1));
    QWidget::leaveEvent(event);
}

int AntCarousel::dotIndexAt(const QPoint& pos) const
{
    if (!m_showDots || count() <= 1)
        return -1;
    const bool vertical = verticalSlides(*this);
    const QMarginsF hitPadding = vertical ? QMarginsF(8, 4, 8, 4) : QMarginsF(4, 8, 4, 8);
    for (int i = 0; i < count(); ++i)
    {
        if (dotRect(*this, i).marginsAdded(hitPadding).contains(pos))
            return i;
    }
    return -1;
}

bool AntCarousel::handleManualClick(const QPoint& pos, bool emitSlideClick)
{
    if (m_slides.isEmpty())
        return false;

    if (m_manualNavigationEnabled && m_slides.size() > 1)
    {
        const int dotIndex = dotIndexAt(pos);
        if (dotIndex >= 0)
        {
            const int previousIndex = m_currentIndex;
            setCurrentIndex(dotIndex);
            if (previousIndex == m_currentIndex)
                resetAutoPlayTimer();
            return true;
        }
        if (m_showArrows && arrowRect(*this, true).contains(pos))
        {
            previous();
            return true;
        }
        if (m_showArrows && arrowRect(*this, false).contains(pos))
        {
            next();
            return true;
        }
    }

    if (emitSlideClick)
    {
        emitSlideClicked();
        return true;
    }
    return false;
}

void AntCarousel::emitSlideClicked()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_slides.size())
        return;
    Q_EMIT slideClicked(m_currentIndex, m_slides.at(m_currentIndex));
}

void AntCarousel::resetAutoPlayTimer()
{
    if (!shouldAutoPlayTimerRun())
    {
        if (m_timer->isActive())
            m_timer->stop();
        m_restartAutoPlayAfterTransition = false;
        syncCarouselPerfCounters();
        return;
    }
    if (isTransitionRunning())
    {
        if (m_timer->isActive())
            m_timer->stop();
        m_restartAutoPlayAfterTransition = true;
        ++m_autoPlayTimerRefreshCount;
        syncCarouselPerfCounters();
        return;
    }
    m_timer->start(m_interval);
    m_restartAutoPlayAfterTransition = false;
    ++m_autoPlayTimerRefreshCount;
    syncCarouselPerfCounters();
}

void AntCarousel::pauseAutoPlayTimerForTransition()
{
    if (m_timer->isActive())
    {
        m_timer->stop();
    }
    m_restartAutoPlayAfterTransition = shouldAutoPlayTimerRun();
    if (m_restartAutoPlayAfterTransition)
    {
        ++m_autoPlayTimerRefreshCount;
    }
    syncCarouselPerfCounters();
}

void AntCarousel::startTransition(int from, int to, int requestedIndex)
{
    if ((m_fade && !isVisible()) || from < 0 || from >= m_slides.size() || to < 0 || to >= m_slides.size() || rect().isEmpty())
    {
        m_previousIndex = -1;
        m_transitionProgress = 1.0;
        updateSlideVisibility();
        resetAutoPlayTimer();
        return;
    }

    pauseAutoPlayTimerForTransition();
    m_transitionAnimation->stop();
    if (m_fade)
    {
        if (!m_fadeOverlay)
            m_fadeOverlay = new FadeOverlay(this);
        m_fadeOverlay->capture(m_slides.at(from));
    }
    m_previousIndex = from;
    m_transitionDirection = transitionDirection(from, to, requestedIndex);
    m_transitionProgress = 0.0;
    m_lastUpdateMode = QStringLiteral("transition");

    for (int i = 0; i < m_slides.size(); ++i)
    {
        if ((!m_fade && i == from) || i == to)
            m_slides[i]->show();
        else
            m_slides[i]->hide();
    }

    layoutTransitionSlides();
    if (m_fade)
        m_fadeOverlay->raise();
    updateDotsOverlay(true);
    m_transitionAnimation->setStartValue(0.0);
    m_transitionAnimation->setEndValue(1.0);
    m_transitionAnimation->start();
    syncCarouselPerfCounters();
}

void AntCarousel::layoutTransitionSlides()
{
    if (m_previousIndex < 0 || m_previousIndex >= m_slides.size() || m_currentIndex < 0 || m_currentIndex >= m_slides.size())
        return;

    const QRect base = rect();
    if (m_fade)
    {
        auto* current = m_slides.at(m_currentIndex);
        if (current->geometry() != base)
        {
            current->setGeometry(base);
            ++m_slideGeometryUpdateCount;
        }
        m_fadeOverlay->display(m_transitionProgress);
        if (m_dotsOverlay->geometry() != base)
            updateDotsOverlay();
        syncCarouselPerfCounters();
        return;
    }
    const bool vertical = verticalSlides(*this);
    const int direction = !vertical && isRightToLeft() ? -m_transitionDirection : m_transitionDirection;
    const QPoint travel = vertical ? QPoint(0, direction * base.height()) : QPoint(direction * base.width(), 0);
    const QPoint offset = travel * m_transitionProgress;
    auto* previousSlide = m_slides[m_previousIndex];
    auto* currentSlide = m_slides[m_currentIndex];
    const QRect previousRect = base.translated(-offset);
    const QRect currentRect = base.translated(travel - offset);

    if (previousSlide->geometry() != previousRect)
    {
        previousSlide->setGeometry(previousRect);
        ++m_slideGeometryUpdateCount;
    }
    if (currentSlide->geometry() != currentRect)
    {
        currentSlide->setGeometry(currentRect);
        ++m_slideGeometryUpdateCount;
    }
    if (previousSlide->isHidden())
        previousSlide->show();
    if (currentSlide->isHidden())
        currentSlide->show();
    currentSlide->raise();
    raiseDotsOverlay();
    syncCarouselPerfCounters();
}

void AntCarousel::finishTransition()
{
    if (m_fadeOverlay)
        m_fadeOverlay->reset();
    const bool restartAutoPlay = m_restartAutoPlayAfterTransition;
    m_restartAutoPlayAfterTransition = false;
    m_previousIndex = -1;
    m_transitionProgress = 1.0;
    updateSlideVisibility();
    if (restartAutoPlay && shouldAutoPlayTimerRun())
    {
        m_timer->start(m_interval);
        ++m_autoPlayTimerRefreshCount;
        syncCarouselPerfCounters();
    }
}

int AntCarousel::transitionDirection(int from, int to, int requestedIndex) const
{
    const int slideCount = m_slides.size();
    if (requestedIndex < 0)
        return -1;
    if (requestedIndex >= slideCount)
        return 1;
    return to > from ? 1 : -1;
}

void AntCarousel::syncCarouselPerfCounters() const
{
    auto* self = const_cast<AntCarousel*>(this);
    self->setProperty("antCarouselAutoPlayTimerActive", m_timer && m_timer->isActive());
    self->setProperty("antCarouselAutoPlayTimerRefreshCount", m_autoPlayTimerRefreshCount);
    self->setProperty("antCarouselSlideGeometryUpdateCount", m_slideGeometryUpdateCount);
    self->setProperty("antCarouselDotsGeometryUpdateCount", m_dotsGeometryUpdateCount);
    self->setProperty("antCarouselDotsPaintUpdateCount", m_dotsPaintUpdateCount);
    self->setProperty("antCarouselDotsRaiseCount", m_dotsRaiseCount);
    self->setProperty("antCarouselLastUpdateMode", m_lastUpdateMode);
    self->setProperty("antCarouselManualNavigationEnabled", m_manualNavigationEnabled);
    self->setProperty("antCarouselShowArrows", m_showArrows);
    self->setProperty("antCarouselTransitionRunning", isTransitionRunning());
    self->setProperty("antCarouselDeferredAutoPlayRestart", m_restartAutoPlayAfterTransition);
    self->setProperty("antCarouselAutoPlayTimerRemainingMs", m_timer ? m_timer->remainingTime() : -1);
}
