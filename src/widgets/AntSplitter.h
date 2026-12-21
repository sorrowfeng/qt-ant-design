#pragma once

#include "core/QtAntDesignExport.h"

#include <QColor>
#include <QSplitter>
#include <QPointer>

class QAbstractButton;
class AntSplitterHandle;

class QT_ANT_DESIGN_EXPORT AntSplitter : public QSplitter
{
    Q_OBJECT
    Q_PROPERTY(bool childrenCollapsible READ childrenCollapsible WRITE setChildrenCollapsible)

public:
    explicit AntSplitter(QWidget* parent = nullptr);
    explicit AntSplitter(Qt::Orientation orientation, QWidget* parent = nullptr);

    void setChildrenCollapsible(bool collapsible);
    void setCollapsible(int index, bool collapsible);
    QColor handleColor(bool hovered) const;
    int handleThemeRevision() const;

protected:
    QSplitterHandle* createHandle() override;

private:
    friend class AntSplitterHandle;
    friend class AntSplitterStyle;
    void initialize();
    void refreshHandlePalette();
    void updateHandles();
    bool canCollapse(int index) const;
    QList<QPointer<QWidget>> m_collapsiblePanels;
    void syncPerfCounters() const;

    QColor m_handleColor;
    QColor m_hoverHandleColor;
    QColor m_pressedHandleColor;
    QColor m_gripColor;
    int m_barSize = 2;
    int m_triggerSize = 6;
    int m_gripLength = 20;
    int m_handleThemeRevision = 0;
    int m_handlePaletteRefreshCount = 0;
};

class QT_ANT_DESIGN_EXPORT AntSplitterHandle : public QSplitterHandle
{
    Q_OBJECT

public:
    AntSplitterHandle(Qt::Orientation orientation, AntSplitter* parent);

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void moveEvent(QMoveEvent*) override;
    void showEvent(QShowEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void changeEvent(QEvent*) override;
    void enterEvent(AntEnterEvent*) override;
    void leaveEvent(QEvent*) override;

private:
    friend class AntSplitter;
    void syncHitArea();
    void togglePanel(bool start);
    QAbstractButton* m_startButton = nullptr;
    QAbstractButton* m_endButton = nullptr;
    qreal m_restoreFraction = 0.5;
    QColor resolvedColor();
    void invalidateColorCache();
    void syncPerfCounters() const;

    bool m_hovered = false;
    bool m_pressed = false;
    bool m_cachedHovered = false;
    int m_cachedThemeRevision = -1;
    QColor m_cachedColor;
    int m_paintCount = 0;
    int m_colorResolveCount = 0;
    int m_hoverUpdateCount = 0;
};
