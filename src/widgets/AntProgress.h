#pragma once

#include "core/QtAntDesignExport.h"

#include <QColor>
#include <QFont>
#include <QRectF>
#include <QSize>
#include <QWidget>

#include "core/AntTypes.h"

class AntProgressStyle;
class QEvent;
class QPaintEvent;
class QShowEvent;
class QTimer;

class QT_ANT_DESIGN_EXPORT AntProgress : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int percent READ percent WRITE setPercent NOTIFY percentChanged)
    Q_PROPERTY(int minimum READ minimum WRITE setMinimum NOTIFY rangeChanged)
    Q_PROPERTY(int maximum READ maximum WRITE setMaximum NOTIFY rangeChanged)
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(Ant::ProgressType progressType READ progressType WRITE setProgressType NOTIFY progressTypeChanged)
    Q_PROPERTY(Ant::ProgressStatus status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(bool showInfo READ showInfo WRITE setShowInfo NOTIFY showInfoChanged)
    Q_PROPERTY(bool textVisible READ textVisible WRITE setTextVisible NOTIFY textVisibleChanged)
    Q_PROPERTY(int strokeWidth READ strokeWidth WRITE setStrokeWidth NOTIFY strokeWidthChanged)
    Q_PROPERTY(int gapDegree READ gapDegree WRITE setGapDegree NOTIFY gapDegreeChanged)
    Q_PROPERTY(Ant::EdgePlacement gapPlacement READ gapPlacement WRITE setGapPlacement NOTIFY gapPlacementChanged)
    Q_PROPERTY(int circleSize READ circleSize WRITE setCircleSize NOTIFY circleSizeChanged)

public:
    explicit AntProgress(QWidget* parent = nullptr);

    int percent() const;
    void setPercent(int percent);
    int minimum() const;
    void setMinimum(int minimum);
    int maximum() const;
    void setMaximum(int maximum);
    void setRange(int minimum, int maximum);
    int value() const;
    void setValue(int value);
    void reset();

    Ant::ProgressType progressType() const;
    void setProgressType(Ant::ProgressType type);

    Ant::ProgressStatus status() const;
    void setStatus(Ant::ProgressStatus status);

    bool showInfo() const;
    void setShowInfo(bool showInfo);
    bool textVisible() const;
    void setTextVisible(bool visible);

    int strokeWidth() const;
    void setStrokeWidth(int width);

    int gapDegree() const;
    void setGapDegree(int degrees);
    Ant::EdgePlacement gapPlacement() const;
    void setGapPlacement(Ant::EdgePlacement placement);

    int circleSize() const;
    void setCircleSize(int size);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void percentChanged(int percent);
    void valueChanged(int value);
    void rangeChanged(int minimum, int maximum);
    void progressTypeChanged(Ant::ProgressType type);
    void statusChanged(Ant::ProgressStatus status);
    void showInfoChanged(bool showInfo);
    void textVisibleChanged(bool visible);
    void strokeWidthChanged(int width);
    void gapDegreeChanged(int degrees);
    void gapPlacementChanged(Ant::EdgePlacement placement);
    void circleSizeChanged(int size);

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    friend class AntProgressStyle;

    struct ProgressLayoutCache
    {
        bool valid = false;
        QSize widgetSize;
        QFont font;
        Ant::ThemeMode themeMode = Ant::ThemeMode::Default;
        int tokenFontSize = 0;
        int tokenFontSizeSM = 0;
        bool enabled = true;
        int percent = 0;
        int strokeWidth = 8;
        int circleSize = 120;
        Ant::ProgressType progressType = Ant::ProgressType::Line;
        Ant::ProgressStatus status = Ant::ProgressStatus::Normal;
        bool showInfo = true;
        QSize sizeHint;
        QSize minimumSizeHint;
        QColor progressColor;
        QColor railColor;
        QColor infoColor;
        QString infoText;
        bool hasStatusIcon = false;
        QRectF lineBarRect;
        QRectF lineFilledRect;
        QRectF lineInfoRect;
        QRectF lineStatusIconRect;
        QRectF circleArcRect;
        QRectF circleStatusIconRect;
        qreal circleVisualSize = 0.0;
        qreal circleLineWidth = 0.0;
        int circleStartAngle = 0;
        int circleFullSpan = 0;
        int circleProgressSpan = 0;
        int circleInfoFontSize = 12;
    };

    QColor progressColor() const;
    QColor railColor() const;
    QString infoText() const;
    const ProgressLayoutCache& progressLayout() const;
    void invalidateProgressLayout() const;
    void requestProgressUpdate(const QRect& region, const QString& mode);
    QRect progressDirtyRectForPercent(int oldPercent, int newPercent) const;
    QRect lineFilledRectForPercent(int percent) const;
    QRect progressVisualRect() const;
    QRect activeDirtyRect() const;
    void syncProgressPerfCounters() const;
    void updateAnimationState();
    int percentForValue(int value) const;
    int valueForPercent(int percent) const;
    void syncPercentFromValue();
    void setValueAndPercent(int value, int percent);

    int m_percent = 0;
    int m_minimum = 0;
    int m_maximum = 100;
    int m_value = 0;
    Ant::ProgressType m_progressType = Ant::ProgressType::Line;
    Ant::ProgressStatus m_status = Ant::ProgressStatus::Normal;
    bool m_showInfo = true;
    int m_strokeWidth = 8;
    bool m_explicitStrokeWidth = false;
    int m_circleSize = 120;
    int m_gapDegree = 75;
    Ant::EdgePlacement m_gapPlacement = Ant::EdgePlacement::Bottom;
    int m_activeOffset = 0;
    QTimer* m_activeTimer = nullptr;
    mutable ProgressLayoutCache m_layoutCache;
    mutable int m_layoutBuildCount = 0;
    mutable int m_layoutCacheHitCount = 0;
    int m_valueRegionUpdateCount = 0;
    int m_activeRegionUpdateCount = 0;
    int m_visualRegionUpdateCount = 0;
    QString m_lastUpdateMode;
};
