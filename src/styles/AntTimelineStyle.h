#pragma once

#include "core/QtAntDesignExport.h"

#include "core/AntStyleBase.h"

class AntTimeline;

class QT_ANT_DESIGN_EXPORT AntTimelineStyle : public AntStyleBase
{
    Q_OBJECT

public:
    explicit AntTimelineStyle(QStyle* style = nullptr);
    ~AntTimelineStyle() override = default;

    void polish(QWidget* widget) override;
    void unpolish(QWidget* widget) override;
    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget = nullptr) const override;
    bool drawWidget(QWidget* widget, QPaintEvent* event) override;

protected:
    void onThemeUpdate(QWidget* widget) override;

private:
    friend class AntTimeline;
    static QVector<int> verticalHeights(const AntTimeline* timeline, int width);
    void drawTimeline(const QStyleOption* option, QPainter* painter, const QWidget* widget) const;
};
