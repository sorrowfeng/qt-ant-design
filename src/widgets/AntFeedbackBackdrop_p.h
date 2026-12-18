#pragma once

#include "core/AntTheme.h"

#include <QImage>
#include <QPainter>
#include <QPointer>
#include <QRunnable>
#include <QThreadPool>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace AntFeedbackOverlay
{
// CSS backdrop-filter: blur(4px). Only the GUI thread touches widgets. A job
// owns its input and output, so even deleting the host mid-filter is safe.
class Backdrop final : public QObject
{
public:
    explicit Backdrop(QWidget* overlay) : QObject(overlay), m_overlay(overlay)
    {
        m_capture.setSingleShot(true);
        connect(&m_capture, &QTimer::timeout, this, [this]() { capture(); });
        m_completion.setInterval(8);
        connect(&m_completion, &QTimer::timeout, this, [this]() {
            if (!m_job || !m_job->ready.load(std::memory_order_acquire))
                return;
            m_completion.stop();
            m_blur = std::move(m_job->image);
            m_job.reset();
            m_overlay->update();
            if (m_pending)
                schedule(m_host, true);
        });
    }

    ~Backdrop() override { clear(); }

    void clear()
    {
        m_capture.stop();
        m_completion.stop();
        if (m_job)
            m_job->cancelled.store(true, std::memory_order_relaxed);
        m_job.reset();
        m_host = nullptr;
        m_pending = false;
        m_source = {};
        m_blur = {};
    }

    void schedule(QWidget* host, bool deferred = false)
    {
        if (!host || m_rendering)
            return;
        m_host = host;
        if (m_job)
        {
            m_pending = true;
            return;
        }
        // A resize/theme change takes priority over a normal window update.
        // Avoid starting a second job for every frame of an opening animation.
        if (!m_capture.isActive() || !deferred)
            m_capture.start(deferred ? 50 : 0);
    }

    void paint(QPainter* painter, const QRect& area, qreal progress) const
    {
        painter->save();
        painter->setOpacity(progress);
        if (!m_blur.isNull())
        {
            painter->setRenderHint(QPainter::SmoothPixmapTransform);
            painter->drawImage(area, m_blur);
        }
        painter->fillRect(area, antTheme->tokens().colorBgMask);
        painter->restore();
    }

private:
    class BlurPool final : public QThreadPool
    {
    public:
        BlurPool() { setMaxThreadCount(2); }
    };

    struct Job
    {
        QImage image;
        QSize logicalSize;
        std::atomic<bool> cancelled{false};
        std::atomic<bool> ready{false};

        void run()
        {
            if (cancelled.load(std::memory_order_relaxed))
                return;
            // Sample the host at its device resolution before reducing to one
            // sample per CSS pixel. Bound working memory on very large windows.
            const QSize target = logicalSize * boundedScale(logicalSize, 1.0, 1200000);
            if (image.size() != target && !target.isEmpty())
                image = image.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            image.setDevicePixelRatio(1);
            QImage temp(image.size(), QImage::Format_RGB32);
            if (!temp.isNull())
            {
                filter(image, temp, false);
                filter(temp, image, true);
            }
            else
                image = {};
            ready.store(true, std::memory_order_release);
        }

        // Separable Gaussian, sampled to three standard deviations. The RGB
        // lanes use 20 bits each, enough for 8-bit channels and 12-bit weights.
        void filter(const QImage& src, QImage& dst, bool vertical) const
        {
            const int length = vertical ? src.height() : src.width();
            const int lines = vertical ? src.width() : src.height();
            const int step = vertical ? 1 : src.width();
            const int stride = vertical ? src.width() : 1;
            const double sigma = 4.0 * length / (vertical ? logicalSize.height() : logicalSize.width());
            const int radius = qMin(12, int(std::ceil(3 * sigma)));
            std::array<int, 13> weights{};
            double normalizer = 1;
            for (int i = 1; i <= radius; ++i)
                normalizer += 2 * std::exp(-0.5 * i * i / (sigma * sigma));
            weights[0] = 4096;
            for (int i = 1; i <= radius; ++i)
            {
                weights[i] = qRound(4096 * std::exp(-0.5 * i * i / (sigma * sigma)) / normalizer);
                weights[0] -= 2 * weights[i];
            }

            std::vector<quint64> padded(length + 2 * radius);
            auto* pixels = padded.data() + radius;
            const auto* input = reinterpret_cast<const QRgb*>(src.constBits());
            auto* output = reinterpret_cast<QRgb*>(dst.bits());
            for (int line = 0; line < lines; ++line)
            {
                if (cancelled.load(std::memory_order_relaxed))
                    return;
                for (int i = 0; i < length; ++i)
                {
                    const QRgb rgb = input[line * step + i * stride];
                    pixels[i] = (quint64(qRed(rgb)) << 40) | (quint64(qGreen(rgb)) << 20) | qBlue(rgb);
                }
                std::fill_n(pixels - radius, radius, pixels[0]);
                std::fill_n(pixels + length, radius, pixels[length - 1]);
                for (int i = 0; i < length; ++i)
                {
                    constexpr quint64 half = (2048ULL << 40) | (2048ULL << 20) | 2048ULL;
                    quint64 sum = half + pixels[i] * weights[0];
                    for (int j = 1; j <= radius; ++j)
                        sum += (pixels[i - j] + pixels[i + j]) * weights[j];
                    output[line * step + i * stride] = qRgb(int(sum >> 52), int((sum >> 32) & 255), int((sum >> 12) & 255));
                }
            }
        }
    };

    static qreal boundedScale(QSize size, qreal requested, int budget)
    {
        return qMin(requested, std::sqrt(double(budget) / (double(size.width()) * size.height())));
    }

    void capture()
    {
        m_pending = false;
        if (!m_host || !m_host->isVisible() || m_host->size().isEmpty() || !m_overlay->isVisible())
            return;
        // Only capture when a worker is available. Never queue a stream of
        // full-size images when many windows resize or close simultaneously.
        static BlurPool pool;
        if (pool.activeThreadCount() >= pool.maxThreadCount())
        {
            m_capture.start(24);
            return;
        }
        const QSize size = m_host->size();
        const qreal scale = boundedScale(size, m_host->devicePixelRatioF(), 4200000);
        QImage frame(size * scale, QImage::Format_RGB32);
        if (frame.isNull())
            return;
        frame.setDevicePixelRatio(scale);
        frame.fill(antTheme->tokens().colorBgContainer);
        // Never call render from paintEvent. Render the parent without children
        // first, then its children in stacking order up to this overlay.
        m_rendering = true;
        QPointer<Backdrop> guard(this);
        QPainter painter(&frame);
        m_host->render(&painter, QPoint(), QRegion(), QWidget::DrawWindowBackground);
        if (!guard)
            return;
        if (!m_host)
        {
            m_rendering = false;
            return;
        }
        QList<QPointer<QWidget>> siblings;
        for (QWidget* child : m_host->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
        {
            if (child == m_overlay)
                break;
            if (child->isVisible() && !child->isWindow())
                siblings.append(child);
        }
        for (const auto& child : std::as_const(siblings))
        {
            if (child)
                child->render(&painter, child->pos(), QRegion(), QWidget::DrawChildren);
            if (!guard)
                return;
        }
        painter.end();
        m_rendering = false;
        // Our own repaint also generates UpdateRequest. Comparing the source
        // keeps an unchanged view idle, including nested modal/drawer masks.
        if (!m_host || frame == m_source)
            return;
        m_job = std::make_shared<Job>();
        m_job->image = frame;
        m_job->logicalSize = size;
        auto* work = QRunnable::create([job = m_job]() { job->run(); });
        if (!pool.tryStart(work))
        {
            delete work;
            m_job.reset();
            m_capture.start(24);
            return;
        }
        m_source = frame;
        m_completion.start();
    }

    QWidget* const m_overlay;
    QPointer<QWidget> m_host;
    QTimer m_capture;
    QTimer m_completion;
    std::shared_ptr<Job> m_job;
    QImage m_source;
    QImage m_blur;
    bool m_rendering = false;
    bool m_pending = false;
};
}
