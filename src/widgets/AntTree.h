#pragma once

#include "core/QtAntDesignExport.h"

#include <QIcon>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QEvent;
class QMouseEvent;
class QPaintEvent;
class QWheelEvent;

struct AntTreeNode
{
    QString key;
    QString title;
    QIcon icon;
    QVector<AntTreeNode> children;
    bool isLeaf = false;
    bool disabled = false;
    bool checkable = true;
    bool selectable = true;
    bool expanded = false;
    bool checked = false;
    bool halfChecked = false;
    bool highlighted = false; // Highlight a filter match independently of selection.
};

struct FlatNode
{
    AntTreeNode* node = nullptr;
    int depth = 0;
    bool isLastChild = false;
};

class QT_ANT_DESIGN_EXPORT AntTree : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(bool selectable READ isSelectable WRITE setSelectable NOTIFY selectableChanged)
    Q_PROPERTY(bool checkable READ isCheckable WRITE setCheckable NOTIFY checkableChanged)
    Q_PROPERTY(bool checkStrictly READ checkStrictly WRITE setCheckStrictly NOTIFY checkStrictlyChanged)
    Q_PROPERTY(bool showLine READ isShowLine WRITE setShowLine NOTIFY showLineChanged)
    Q_PROPERTY(bool showIcon READ isShowIcon WRITE setShowIcon NOTIFY showIconChanged)
    Q_PROPERTY(bool blockNode READ isBlockNode WRITE setBlockNode NOTIFY blockNodeChanged)
    Q_PROPERTY(bool multiple READ isMultiple WRITE setMultiple NOTIFY multipleChanged)

public:
    explicit AntTree(QWidget* parent = nullptr);

    bool isSelectable() const;
    void setSelectable(bool selectable);

    bool isCheckable() const;
    void setCheckable(bool checkable);

    bool checkStrictly() const;
    void setCheckStrictly(bool strict);

    bool isShowLine() const;
    void setShowLine(bool showLine);

    bool isShowIcon() const;
    void setShowIcon(bool showIcon);

    bool isBlockNode() const;
    void setBlockNode(bool block);

    bool isMultiple() const;
    void setMultiple(bool multiple);

    void setTreeData(const QVector<AntTreeNode>& data);
    QVector<AntTreeNode> treeData() const;
    void addNode(const QString& parentKey, const AntTreeNode& node);
    void removeNode(const QString& key);
    AntTreeNode* findNode(const QString& key);
    bool containsNode(const QString& key) const;
    int topLevelNodeCount() const;
    int nodeCount() const;
    void clear();

    QStringList expandedKeys() const;
    QStringList selectedKeys() const;
    QStringList checkedKeys() const;
    QStringList halfCheckedKeys() const;

    void setExpandedKeys(const QStringList& keys);
    void setSelectedKeys(const QStringList& keys);
    void setCheckedKeys(const QStringList& keys);
    void setNodeExpanded(const QString& key, bool expanded);
    void setNodeChecked(const QString& key, bool checked);

    QString currentNodeKey() const;
    void setCurrentNodeKey(const QString& key);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void selectableChanged(bool selectable);
    void checkableChanged(bool checkable);
    void checkStrictlyChanged(bool strict);
    void showLineChanged(bool showLine);
    void showIconChanged(bool showIcon);
    void blockNodeChanged(bool block);
    void multipleChanged(bool multiple);
    void nodeExpanded(const QString& key, bool expanded);
    void nodeSelected(const QString& key);
    void nodeChecked(const QStringList& checkedKeys);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    QVector<FlatNode> flattenVisible() const;
    int rowAtPoint(const QPoint& pos) const;
    QRect rowRect(int row) const;
    void updateRows(int previousRow, int currentRow);
    void invalidateFlatCache();
    void flattenRecursive(const QVector<AntTreeNode>& nodes, int depth, QVector<FlatNode>& result) const;
    void applyCheckedKeys(const QStringList& keys);
    void updateCheckState(AntTreeNode& node);
    void collectCheckedKeys(const QVector<AntTreeNode>& nodes, QStringList& keys, bool half) const;
    void collectExpandedKeys(const QVector<AntTreeNode>& nodes, QStringList& keys) const;
    AntTreeNode* findNodeRecursive(QVector<AntTreeNode>& nodes, const QString& key);
    const AntTreeNode* findNodeRecursive(const QVector<AntTreeNode>& nodes, const QString& key) const;
    int countNodesRecursive(const QVector<AntTreeNode>& nodes) const;
    bool removeNodeRecursive(QVector<AntTreeNode>& nodes, const QString& key);
    void refreshCheckStateDown(AntTreeNode& node, bool checked);
    void refreshCheckStateUp(QVector<AntTreeNode>& nodes);
    int totalVisibleHeight() const;
    void clampScrollY();

    QVector<AntTreeNode> m_data;
    bool m_selectable = true;
    bool m_checkable = false;
    bool m_checkStrictly = false;
    bool m_showLine = false;
    bool m_showIcon = false;
    bool m_blockNode = false;
    bool m_multiple = false;
    int m_scrollY = 0;
    int m_hoveredRow = -1;
    QStringList m_selectedKeys;
    mutable bool m_flatCacheDirty = true;
    mutable QVector<FlatNode> m_cachedFlatNodes;
    mutable int m_flatCacheBuildCount = 0;

    QString m_currentKey;
    friend class AntAccessibleTree;
    friend class AntTreeStyle;
};
