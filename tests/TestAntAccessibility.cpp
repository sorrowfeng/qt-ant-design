#include <QAccessible>
#include <QApplication>
#include <QSet>
#include <QTest>
#include <QWidget>

#include "WidgetInventory.h"

// 无障碍最小覆盖：验证每个公开控件都暴露可用的 Qt 无障碍接口
// （accessibleName/accessibleDescription 读写 + QAccessible 查询），
// 保证屏幕阅读器等辅助技术能识别它们。
//
// 注意：这里不要求控件预设 accessibleName（那是产品文案策略），而是
// 验证无障碍 API 本身对这些控件是"活的"——即 setAccessibleName 之后
// 能正确回读、QAccessible 能查询到非空接口。

class TestAntAccessibility : public QObject
{
    Q_OBJECT

private slots:
    void everyWidgetExposesAccessibleInterface();
    void treeItemsExposeStateAndActions();
    void tableCellsTrackSelectionAndOrdering();
    void virtualItemsAreReleasedWithOwner();
};

namespace
{
QSet<QString> nonWidgetObjects()
{
    return {
        QStringLiteral("AntAffix"),
        QStringLiteral("AntApp"),
        QStringLiteral("AntConfigProvider"),
        QStringLiteral("AntTour"),
    };
}
} // namespace

void TestAntAccessibility::everyWidgetExposesAccessibleInterface()
{
    auto* root = new QWidget;
    int widgetCount = 0;

    for (const AntTestUtils::WidgetFactoryCase& objectCase : AntTestUtils::allWidgetFactoryCases())
    {
        if (nonWidgetObjects().contains(QString::fromLatin1(objectCase.name)))
        {
            continue;
        }

        QObject* object = objectCase.create(root);
        auto* widget = qobject_cast<QWidget*>(object);
        QVERIFY2(widget != nullptr, objectCase.name);
        ++widgetCount;

        // accessibleName 读写往返。
        const QString name = QStringLiteral("Accessible ") + QString::fromLatin1(objectCase.name);
        widget->setAccessibleName(name);
        QCOMPARE(widget->accessibleName(), name);

        // accessibleDescription 读写往返。
        const QString description = QStringLiteral("Description for ") + QString::fromLatin1(objectCase.name);
        widget->setAccessibleDescription(description);
        QCOMPARE(widget->accessibleDescription(), description);

        // QAccessible 能查询到非空接口（辅助技术的入口）。该接口由 Qt 的
        // 无障碍缓存管理，调用者不负责释放。角色必须有效（非 NoRole）。
        QAccessibleInterface* interface = QAccessible::queryAccessibleInterface(widget);
        QVERIFY2(interface != nullptr, objectCase.name);
        QVERIFY2(interface->role() != QAccessible::NoRole, objectCase.name);
    }

    QVERIFY(widgetCount > 0);
    delete root;
}

void TestAntAccessibility::treeItemsExposeStateAndActions()
{
    using Actions = QAccessibleActionInterface;
    AntTree tree;
    tree.setCheckable(true);
    AntTreeNode parent{QStringLiteral("p"), QStringLiteral("Projects")};
    AntTreeNode locked{QStringLiteral("locked"), QStringLiteral("Archived")};
    locked.disabled = true;
    parent.children = {{QStringLiteral("a"), QStringLiteral("Active")}, {QStringLiteral("b")}, locked};
    tree.setTreeData({parent});
    tree.show();
    QVERIFY(QTest::qWaitForWindowExposed(&tree));
    QApplication::setActiveWindow(&tree);
    auto* root = QAccessible::queryAccessibleInterface(&tree);
    QVERIFY(root);
    QCOMPARE(root->role(), QAccessible::Tree);
    QCOMPARE(root->childCount(), 1);
    QVERIFY(!root->child(-1));
    QVERIFY(!root->child(1));
    auto* branch = root->child(0);
    QVERIFY(branch);
    QCOMPARE(branch->role(), QAccessible::TreeItem);
    QCOMPARE(branch->parent(), root);
    QCOMPARE(branch->text(QAccessible::Name), QStringLiteral("Projects"));
    QVERIFY(branch->state().collapsed);
    QVERIFY(branch->actionInterface());
    branch->actionInterface()->doAction(Actions::increaseAction());
    QCOMPARE(root->childCount(), 4);
    QVERIFY(branch->state().expanded);
    auto* item = root->child(1);
    QVERIFY(item);
    QCOMPARE(root->indexOfChild(item), 1);
    QCOMPARE(item->text(QAccessible::Name), QStringLiteral("Active"));
    QCOMPARE(item->text(QAccessible::Description), AntTree::tr("Level %1").arg(2));
    QCOMPARE(root->child(2)->text(QAccessible::Name), QStringLiteral("b"));
    QVERIFY(!item->rect().isEmpty());
    const QPoint pos = item->rect().center();
    QCOMPARE(root->childAt(pos.x(), pos.y()), item);
    item->actionInterface()->doAction(Actions::setFocusAction());
    QCOMPARE(tree.currentNodeKey(), QStringLiteral("a"));
    QTRY_COMPARE(root->focusChild(), item);
    QVERIFY(item->state().focused);
    item->actionInterface()->doAction(Actions::pressAction());
    QVERIFY(item->state().selected);
    item->actionInterface()->doAction(Actions::toggleAction());
    QVERIFY(item->state().checked);
    QVERIFY(branch->state().checkStateMixed);
    auto* disabled = root->child(3);
    QVERIFY(disabled->state().disabled);
    QVERIFY(disabled->actionInterface()->actionNames().isEmpty());
    disabled->actionInterface()->doAction(Actions::pressAction());
    QVERIFY(!disabled->state().selected);
    branch->actionInterface()->doAction(Actions::decreaseAction());
    QCOMPARE(root->childCount(), 1);
    QVERIFY(!item->isValid());
    QVERIFY(item->state().invalid);
    QVERIFY(item->actionInterface()->actionNames().isEmpty());
}

void TestAntAccessibility::tableCellsTrackSelectionAndOrdering()
{
    using Actions = QAccessibleActionInterface;
    AntTable table;
    AntTableColumn key{QStringLiteral("Id"), QStringLiteral("id")};
    key.hidden = true;
    AntTableColumn name{QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name")};
    name.sorter = true;
    table.setColumns({key, name, {QStringLiteral("Count"), QStringLiteral("count")}});
    table.setRowSelection(Ant::TableSelectionMode::Checkbox);
    table.setPageSize(1);
    AntTableRow first;
    first.data = {{"id", 1}, {"name", "Beta"}, {"count", 16}};
    first.tooltip = QStringLiteral("In progress");
    AntTableRow second;
    second.data = {{"id", 2}, {"name", "Alpha"}, {"count", 8}};
    AntTableRow locked;
    locked.data = {{"id", 3}, {"name", "Gamma"}, {"count", 0}};
    locked.disabled = true;
    table.setRows({first, second, locked});
    table.resize(400, 240);
    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));
    QApplication::setActiveWindow(&table);
    auto* root = QAccessible::queryAccessibleInterface(&table);
    QVERIFY(root);
    QCOMPARE(root->role(), QAccessible::Table);
    auto* model = root->tableInterface();
    QVERIFY(model);
    QCOMPARE(model->rowCount(), 3);
    QCOMPARE(model->columnCount(), 2);
    QCOMPARE(root->childCount(), 6);
    QVERIFY(!model->cellAt(0, -1));
    QVERIFY(!model->cellAt(0, 2));
    QVERIFY(!model->cellAt(3, 0));
    auto* cell = model->cellAt(0, 1);
    QVERIFY(cell);
    QCOMPARE(cell, root->child(1));
    QCOMPARE(cell->role(), QAccessible::Cell);
    QCOMPARE(cell->text(QAccessible::Name), QStringLiteral("16"));
    QCOMPARE(cell->text(QAccessible::Description), QStringLiteral("Count"));
    QCOMPARE(cell->text(QAccessible::Help), first.tooltip);
    auto* location = cell->tableCellInterface();
    QVERIFY(location);
    QCOMPARE(location->table(), root);
    QCOMPARE(location->rowIndex(), 0);
    QCOMPARE(location->columnIndex(), 1);
    const QPoint pos = cell->rect().center();
    QCOMPARE(root->childAt(pos.x(), pos.y()), cell);
    auto* nextPage = model->cellAt(1, 0);
    QVERIFY(nextPage->state().offscreen);
    nextPage->actionInterface()->doAction(Actions::setFocusAction());
    QCOMPARE(table.currentPage(), 2);
    QCOMPARE(table.currentColumnIndex(), 1);
    QTRY_COMPARE(root->focusChild(), nextPage);
    QVERIFY(nextPage->state().focused);
    QVERIFY(!nextPage->state().offscreen);
    nextPage->actionInterface()->doAction(Actions::toggleAction());
    QVERIFY(nextPage->state().checked);
    QCOMPARE(model->selectedCellCount(), 2);
    QCOMPARE(model->selectedRows(), QList<int>{1});
    QVERIFY(!model->selectRow(2));
    QVERIFY(model->cellAt(2, 0)->actionInterface()->actionNames().isEmpty());
    table.setSortOrder(QStringLiteral("name"), Ant::TableSortOrder::Ascending);
    QCOMPARE(model->selectedRows(), QList<int>{0});
    QCOMPARE(cell->text(QAccessible::Value), QStringLiteral("8"));
    QVERIFY(location->isSelected());
    QVERIFY(model->unselectRow(0));
    QCOMPARE(model->selectedRowCount(), 0);
    table.setLoading(true);
    QVERIFY(cell->state().disabled);
    QVERIFY(!model->selectRow(1));
    table.clearRows();
    QVERIFY(!cell->isValid());
    QCOMPARE(location->rowIndex(), -1);
    QVERIFY(!root->focusChild());
}

void TestAntAccessibility::virtualItemsAreReleasedWithOwner()
{
    QAccessible::Id treeItemId;
    QAccessible::Id cellId;
    {
        AntTree tree;
        tree.setTreeData({{QStringLiteral("item")}});
        AntTable table;
        table.setColumns({{QStringLiteral("Name"), QStringLiteral("name")}});
        table.addRow(AntTableRow{});
        auto* branch = QAccessible::queryAccessibleInterface(&tree)->child(0);
        auto* cell = QAccessible::queryAccessibleInterface(&table)->child(0);
        QVERIFY(branch && cell);
        treeItemId = QAccessible::uniqueId(branch);
        cellId = QAccessible::uniqueId(cell);
        QCOMPARE(QAccessible::accessibleInterface(treeItemId), branch);
        QCOMPARE(QAccessible::accessibleInterface(cellId), cell);
    }
    QVERIFY(!QAccessible::accessibleInterface(treeItemId));
    QVERIFY(!QAccessible::accessibleInterface(cellId));
}

QTEST_MAIN(TestAntAccessibility)
#include "TestAntAccessibility.moc"
