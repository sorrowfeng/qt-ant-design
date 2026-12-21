#pragma once

#include "core/QtAntDesignExport.h"

#include <QBrush>
#include <QSize>
#include <QWidget>
#include "core/AntTypes.h"

struct AntThemeTokens;
class QStyle;

class QT_ANT_DESIGN_EXPORT AntWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QBrush backgroundBrush READ backgroundBrush WRITE setBackgroundBrush)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(bool clipChildren READ clipChildren WRITE setClipChildren)

public:
    explicit AntWidget(QWidget* parent = nullptr);
    ~AntWidget() override = default;

    const AntThemeTokens& tokens() const;
    Ant::ThemeMode currentTheme() const;
    QBrush backgroundBrush() const { return m_background; }
    void setBackgroundBrush(const QBrush& brush);
    int cornerRadius() const { return m_radius; }
    void setCornerRadius(int radius);
    bool clipChildren() const { return m_clipChildren; }
    void setClipChildren(bool clip);

protected:
    virtual void onThemeChanged(Ant::ThemeMode mode);
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateClip();
    QBrush m_background;
    int m_radius = 0;
    bool m_clipChildren = false;
    void handleThemeChanged(Ant::ThemeMode mode);
    bool refreshCachedHints();
    void refreshThemeCache();
    void syncPerfCounters() const;

    QStyle* m_cachedStyle = nullptr;
    QSize m_cachedSizeHint;
    QSize m_cachedMinimumSizeHint;
    qint64 m_cachedPaletteKey = 0;
    int m_themeChangeCount = 0;
    int m_repolishCount = 0;
    int m_updateGeometryCount = 0;
    int m_surfaceUpdateCount = 0;
};
