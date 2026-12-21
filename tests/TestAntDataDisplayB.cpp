#include <QSignalSpy>
#include <QTest>
#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QImage>
#include <QLabel>
#include <QListView>
#include <QScrollBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QVBoxLayout>
#include "core/AntQRGenerator.h"
#include "core/AntTheme.h"
#include "widgets/AntList.h"
#include "widgets/AntListy.h"
#include "widgets/AntListWidget.h"
#include "widgets/AntMenu.h"
#include "widgets/AntTable.h"
#include "widgets/AntButton.h"
#include "widgets/AntCheckBox.h"
#include "widgets/AntToolTip.h"
#include "widgets/AntTree.h"
#include "widgets/AntTimeline.h"
#include "widgets/AntDescriptions.h"
#include "widgets/AntQRCode.h"
#include "widgets/AntWatermark.h"
#include "widgets/AntCarousel.h"
#include "widgets/AntCollapse.h"

namespace
{
class ThemeModeRestorerForDataDisplayBTest
{
public:
    ThemeModeRestorerForDataDisplayBTest()
        : m_originalMode(antTheme->themeMode())
    {
    }

    ~ThemeModeRestorerForDataDisplayBTest()
    {
        antTheme->setThemeMode(m_originalMode);
        QCoreApplication::processEvents();
    }

    Ant::ThemeMode alternateMode() const
    {
        return m_originalMode == Ant::ThemeMode::Dark ? Ant::ThemeMode::Default : Ant::ThemeMode::Dark;
    }

private:
    Ant::ThemeMode m_originalMode;
};

class SolidColorTestWidget : public QWidget
{
public:
    explicit SolidColorTestWidget(const QColor& color, QWidget* parent = nullptr)
        : QWidget(parent)
        , m_color(color)
    {
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), m_color);
    }

private:
    QColor m_color;
};

QWidget* visibleListContextMenuPopup()
{
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget* widget : widgets)
    {
        if (widget && widget->objectName() == QStringLiteral("AntListContextMenuPopup") && widget->isVisible())
        {
            return widget;
        }
    }
    return nullptr;
}
} // namespace

class TestAntDataDisplayB : public QObject
{
    Q_OBJECT
private slots:
    void propertiesAndSignals();
    void dataDisplayDefaults();
    void descriptionGridSpacing();
    void collapseKeyboardAndSpacing();
    void timelineHitTestFollowsLayout();
    void listyPropertiesGroupingAndSignals();
    void listyGroupedRowsUseItemIndices();
    void listyCanLoadSuccessivePages();
    void listWidgetCompatibilityApis();
    void listContextMenusUseAntMenu();
    void listItemIconMediaApis();
    void listBulkInsertionCoalescesLayout();
    void listInternalScrolling();
    void listUsesExpandingLayoutPolicy();
    void treeCheckboxConduction();
    void treeCachesFlattenedVisibleNodes();
    void tableHoverUsesRowScopedUpdates();
    void tableWheelScrollUsesBitBltUpdates();
    void tableLargePageWindow();
    void tableCompoundFiltersAndPopup();
    void tablePinnedColumnsAndDetailHitTesting();
    void tableVisibleCellWidgets();
    void tableCellFactoryCanReplaceRows();
    void treeKeyboardNavigationAndScroll();
    void tableModelChangesDuringActivation();
    void tableSortHandlesMixedAndMissingValues();
    void tableEmptyFilterAndDisabledKeyboard();
    void treeRecomputesChecksAfterInsertionAndRemoval();
    void tableSelectionCompatibilityApis();
    void tableSelectionByStableKey();
    void tableSelectionHeaderRespectsModeAndDisabledRows();
    void carouselPlacementAndSlideLifetime();
    void carouselPausesAutoplayAndScopesTransitionWork();
    void collapseCachesSizeHintsAndScopesAnimationUpdates();
    void qrCodeReusesRenderedModuleCache();
    void qrCodeTransparentPaddingAndBorder();
    void qrCodeBoostMatchesAntDesign();
    void qrCodeRejectsInvalidInputs();
    void qrCodeHonorsByteModeCapacity();
    void watermarkCachesRenderedPixmap();
    void timelineCachesPaintLayoutAndColors();
    void descriptionsUpdatesTextWithoutGridRebuildAndCachesSizeHint();
    void listSelectionHighlightUsesBalancedInset();
};

void TestAntDataDisplayB::dataDisplayDefaults()
{
    AntCarousel carousel;
    QVERIFY(!carousel.autoPlay());
    QVERIFY(!carousel.showArrows());
    QVERIFY(carousel.showDots());
    AntTable table;
    QVERIFY(!table.isBordered());
    QCOMPARE(table.size(), Ant::Size::Large);
    AntTree tree;
    QVERIFY(!tree.isCheckable());
    QVERIFY(!tree.isShowIcon());
}

void TestAntDataDisplayB::descriptionGridSpacing()
{
    AntDescriptions descriptions;
    descriptions.setColumnCount(1);
    auto* name = descriptions.addItem(QStringLiteral("Name"), QStringLiteral("Alpha"));
    descriptions.addItem(QStringLiteral("Role"), QStringLiteral("Owner"));
    QCOMPARE(descriptions.sizeHint().height(), 62);
    descriptions.setTitle(QStringLiteral("Profile"));
    QCOMPARE(descriptions.sizeHint().height(), 106);
    name->setLabel(QStringLiteral("Team"));
    bool hasColon = false;
    const auto labels = descriptions.findChildren<QLabel*>();
    for (const auto* label : labels)
        hasColon |= label->text() == QStringLiteral("Team :");
    QVERIFY(hasColon);
    descriptions.setTitle(QString());
    descriptions.setBordered(true);
    QCOMPARE(descriptions.sizeHint().height(), 111);
}

void TestAntDataDisplayB::collapseKeyboardAndSpacing()
{
    AntCollapse collapse;
    collapse.setAccordion(true);
    auto* first = collapse.addPanel(QStringLiteral("First"));
    auto* second = collapse.addPanel(QStringLiteral("Second"));
    QCOMPARE(collapse.sizeHint().height(), 46 * 2 + 3);
    QTest::keyClick(first, Qt::Key_Return);
    QVERIFY(first->isExpanded());
    QTest::keyClick(second, Qt::Key_Space);
    QVERIFY(second->isExpanded());
    QVERIFY(!first->isExpanded());
}

void TestAntDataDisplayB::timelineHitTestFollowsLayout()
{
    AntTimeline timeline;
    timeline.addItem(QString(), QStringLiteral("Alpha"));
    timeline.addItem(QString(), QStringLiteral("Beta"));
    timeline.addItem(QString(), QStringLiteral("Gamma"));
    QCOMPARE(timeline.sizeHint().height(), 144);
    timeline.resize(360, 120);
    QSignalSpy clicks(&timeline, &AntTimeline::itemClicked);
    QTest::mouseClick(&timeline, Qt::LeftButton, Qt::NoModifier, QPoint(30, 60));
    QCOMPARE(clicks.size(), 1);
    QCOMPARE(clicks.takeFirst().first().toInt(), 1);
    timeline.setReverse(true);
    QTest::mouseClick(&timeline, Qt::LeftButton, Qt::NoModifier, QPoint(30, 108));
    QCOMPARE(clicks.size(), 1);
    QCOMPARE(clicks.takeFirst().first().toInt(), 0);
    timeline.setOrientation(Ant::TimelineOrientation::Horizontal);
    timeline.resize(720, 120);
    QTest::mouseClick(&timeline, Qt::LeftButton, Qt::NoModifier, QPoint(200, 40));
    QCOMPARE(clicks.size(), 1);
    QCOMPARE(clicks.takeFirst().first().toInt(), 2);
}

void TestAntDataDisplayB::propertiesAndSignals()
{
    // AntList
    auto* list = new AntList;
    QCOMPARE(list->isBordered(), false);
    QCOMPARE(list->isSplit(), true);
    QCOMPARE(list->listSize(), static_cast<int>(AntList::Default));
    QCOMPARE(list->itemCount(), 0);

    QSignalSpy borderSpy(list, &AntList::borderedChanged);
    list->setBordered(true);
    QCOMPARE(list->isBordered(), true);
    QCOMPARE(borderSpy.count(), 1);

    QSignalSpy splitSpy(list, &AntList::splitChanged);
    list->setSplit(false);
    QCOMPARE(list->isSplit(), false);
    QCOMPARE(splitSpy.count(), 1);

    auto* item = new AntListItem;
    list->addItem(item);
    QCOMPARE(list->itemCount(), 1);
    QCOMPARE(list->count(), 1);
    QCOMPARE(list->isEmpty(), false);
    QCOMPARE(list->itemAt(0), item);

    auto* insertedItem = new AntListItem;
    list->insertItem(0, insertedItem);
    QCOMPARE(list->itemAt(0), insertedItem);
    QCOMPARE(list->itemAt(1), item);

    QCOMPARE(list->takeItem(0), insertedItem);
    QCOMPARE(insertedItem->parentWidget(), nullptr);
    QCOMPARE(list->count(), 1);

    list->clear();
    QCOMPARE(list->count(), 0);
    QCOMPARE(list->isEmpty(), true);
    QCOMPARE(item->parentWidget(), nullptr);

    // AntTable
    auto* tbl = new AntTable;
    QCOMPARE(tbl->isBordered(), false);
    QCOMPARE(tbl->tableSize(), Ant::Size::Large);
    QCOMPARE(tbl->isLoading(), false);
    QCOMPARE(tbl->rowSelection(), Ant::TableSelectionMode::None);
    QCOMPARE(tbl->currentPage(), 1);
    QCOMPARE(tbl->pageSize(), 10);
    QCOMPARE(tbl->rowCount(), 0);
    QCOMPARE(tbl->columnCount(), 0);
    QVERIFY(tbl->findChild<AntToolTip*>(QStringLiteral("AntTableRowToolTip")) != nullptr);

    QSignalSpy tBorderSpy(tbl, &AntTable::borderedChanged);
    tbl->setBordered(true);
    QCOMPARE(tbl->isBordered(), true);
    QCOMPARE(tBorderSpy.count(), 1);

    QSignalSpy tSizeSpy(tbl, &AntTable::tableSizeChanged);
    tbl->setTableSize(Ant::Size::Small);
    QCOMPARE(tbl->tableSize(), Ant::Size::Small);
    QCOMPARE(tSizeSpy.count(), 1);

    QSignalSpy tLoadSpy(tbl, &AntTable::loadingChanged);
    tbl->setLoading(true);
    QCOMPARE(tbl->isLoading(), true);
    QCOMPARE(tLoadSpy.count(), 1);

    QSignalSpy selSpy(tbl, &AntTable::rowSelectionChanged);
    tbl->setRowSelection(Ant::TableSelectionMode::Checkbox);
    QCOMPARE(tbl->rowSelection(), Ant::TableSelectionMode::Checkbox);
    QCOMPARE(selSpy.count(), 1);

    QSignalSpy tableColumnsSpy(tbl, &AntTable::columnsChanged);
    tbl->addColumn({QStringLiteral("ID"), QStringLiteral("id"), QStringLiteral("id"), 80});
    QCOMPARE(tbl->columnCount(), 1);
    QCOMPARE(tbl->columnAt(0).key, QStringLiteral("id"));
    QCOMPARE(tbl->headerLabels(), QStringList({QStringLiteral("ID")}));
    QCOMPARE(tableColumnsSpy.count(), 1);

    // Add rows first so pagination works
    QSignalSpy tableRowsSpy(tbl, &AntTable::rowsChanged);
    for (int i = 0; i < 25; ++i) {
        AntTableRow r;
        r.data["id"] = i;
        tbl->addRow(r);
    }
    QCOMPARE(tableRowsSpy.count(), 25);
    QCOMPARE(tbl->cellData(0, QStringLiteral("id")).toInt(), 0);

    QSignalSpy cellSpy(tbl, &AntTable::cellDataChanged);
    tbl->setData(0, QStringLiteral("id"), 100);
    QCOMPARE(tbl->cellData(0, QStringLiteral("id")).toInt(), 100);
    QCOMPARE(cellSpy.count(), 1);

    QSignalSpy pageSpy(tbl, &AntTable::pageChanged);
    tbl->setCurrentPage(2);
    QCOMPARE(tbl->currentPage(), 2);
    QCOMPARE(pageSpy.count(), 1);

    QSignalSpy pageSizeSpy(tbl, &AntTable::pageSizeChanged);
    tbl->setPageSize(20);
    QCOMPARE(tbl->pageSize(), 20);
    QCOMPARE(pageSizeSpy.count(), 1);

    tbl->clearRows();
    QCOMPARE(tbl->rowCount(), 0);
    AntTableRow row;
    row.data["name"] = "Alice";
    tbl->addRow(row);
    QCOMPARE(tbl->rowCount(), 1);
    tbl->clearRows();
    QCOMPARE(tbl->rowCount(), 0);

    auto* sortTbl = new AntTable;
    sortTbl->resize(360, 220);
    sortTbl->addColumn({QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 120});
    AntTableColumn sortAgeColumn{QStringLiteral("Age"), QStringLiteral("age"), QStringLiteral("age"), 120};
    sortAgeColumn.sorter = true;
    sortTbl->addColumn(sortAgeColumn);

    QVector<AntTableRow> sortRows;
    sortRows.push_back({{{QStringLiteral("name"), QStringLiteral("John")}, {QStringLiteral("age"), 28}}});
    sortRows.push_back({{{QStringLiteral("name"), QStringLiteral("Jane")}, {QStringLiteral("age"), 32}}});
    sortRows.push_back({{{QStringLiteral("name"), QStringLiteral("Joe")}, {QStringLiteral("age"), 24}}});
    sortTbl->setRows(sortRows);
    QCOMPARE(sortTbl->rowAt(0).data.value(QStringLiteral("name")).toString(), QStringLiteral("John"));

    QSignalSpy sortSpy(sortTbl, &AntTable::sortChanged);
    QTest::mouseClick(sortTbl, Qt::LeftButton, Qt::NoModifier, QPoint(170, 20));
    QCOMPARE(sortTbl->sortOrder(), Ant::TableSortOrder::Ascending);
    QCOMPARE(sortTbl->rowAt(0).data.value(QStringLiteral("name")).toString(), QStringLiteral("Joe"));
    QTest::mouseClick(sortTbl, Qt::LeftButton, Qt::NoModifier, QPoint(170, 20));
    QCOMPARE(sortTbl->sortOrder(), Ant::TableSortOrder::Descending);
    QCOMPARE(sortTbl->rowAt(0).data.value(QStringLiteral("name")).toString(), QStringLiteral("Jane"));
    QTest::mouseClick(sortTbl, Qt::LeftButton, Qt::NoModifier, QPoint(170, 20));
    QCOMPARE(sortTbl->sortOrder(), Ant::TableSortOrder::None);
    QCOMPARE(sortTbl->currentSortColumn(), QString());
    QCOMPARE(sortTbl->rowAt(0).data.value(QStringLiteral("name")).toString(), QStringLiteral("John"));
    QCOMPARE(sortSpy.count(), 3);

    // AntTree
    auto* tree = new AntTree;
    QCOMPARE(tree->isSelectable(), true);
    QCOMPARE(tree->isCheckable(), false);
    QCOMPARE(tree->isShowLine(), false);
    QCOMPARE(tree->isShowIcon(), false);
    QCOMPARE(tree->isMultiple(), false);

    QSignalSpy treeSelSpy(tree, &AntTree::selectableChanged);
    tree->setSelectable(false);
    QCOMPARE(tree->isSelectable(), false);
    QCOMPARE(treeSelSpy.count(), 1);

    QSignalSpy treeCheckSpy(tree, &AntTree::checkableChanged);
    tree->setCheckable(true);
    QCOMPARE(tree->isCheckable(), true);
    QCOMPARE(treeCheckSpy.count(), 1);

    QSignalSpy lineSpy(tree, &AntTree::showLineChanged);
    tree->setShowLine(true);
    QCOMPARE(tree->isShowLine(), true);
    QCOMPARE(lineSpy.count(), 1);

    QSignalSpy iconSpy(tree, &AntTree::showIconChanged);
    tree->setShowIcon(true);
    QCOMPARE(tree->isShowIcon(), true);
    QCOMPARE(iconSpy.count(), 1);

    QSignalSpy multiSpy(tree, &AntTree::multipleChanged);
    tree->setMultiple(true);
    QCOMPARE(tree->isMultiple(), true);
    QCOMPARE(multiSpy.count(), 1);

    QVector<AntTreeNode> treeData;
    AntTreeNode root;
    root.key = QStringLiteral("root");
    root.title = QStringLiteral("Root");
    root.children.push_back({QStringLiteral("child"), QStringLiteral("Child")});
    treeData.push_back(root);
    tree->setTreeData(treeData);
    QCOMPARE(tree->treeData().size(), 1);
    QCOMPARE(tree->topLevelNodeCount(), 1);
    QCOMPARE(tree->nodeCount(), 2);
    QCOMPARE(tree->containsNode(QStringLiteral("child")), true);

    QSignalSpy expandedSpy(tree, &AntTree::nodeExpanded);
    tree->setNodeExpanded(QStringLiteral("root"), true);
    QCOMPARE(tree->expandedKeys(), QStringList({QStringLiteral("root")}));
    QCOMPARE(expandedSpy.count(), 1);

    QSignalSpy checkedSpy(tree, &AntTree::nodeChecked);
    tree->setNodeChecked(QStringLiteral("child"), true);
    QVERIFY(tree->checkedKeys().contains(QStringLiteral("child")));
    QCOMPARE(checkedSpy.count(), 1);

    tree->clear();
    QCOMPARE(tree->nodeCount(), 0);
    QCOMPARE(tree->selectedKeys().isEmpty(), true);
    QCOMPARE(tree->checkedKeys().isEmpty(), true);

    // AntTimeline
    auto* tl = new AntTimeline;
    QCOMPARE(tl->mode(), Ant::TimelineMode::Start);
    QCOMPARE(tl->orientation(), Ant::TimelineOrientation::Vertical);
    QCOMPARE(tl->dotVariant(), Ant::TimelineDotVariant::Outlined);
    QCOMPARE(tl->isReverse(), false);
    QCOMPARE(tl->count(), 0);

    QSignalSpy modeSpy(tl, &AntTimeline::modeChanged);
    tl->setMode(Ant::TimelineMode::Alternate);
    QCOMPARE(tl->mode(), Ant::TimelineMode::Alternate);
    QCOMPARE(modeSpy.count(), 1);

    QSignalSpy orientSpy(tl, &AntTimeline::orientationChanged);
    tl->setOrientation(Ant::TimelineOrientation::Horizontal);
    QCOMPARE(tl->orientation(), Ant::TimelineOrientation::Horizontal);
    QCOMPARE(orientSpy.count(), 1);

    QSignalSpy dotSpy(tl, &AntTimeline::dotVariantChanged);
    tl->setDotVariant(Ant::TimelineDotVariant::Filled);
    QCOMPARE(tl->dotVariant(), Ant::TimelineDotVariant::Filled);
    QCOMPARE(dotSpy.count(), 1);

    QSignalSpy revSpy(tl, &AntTimeline::reverseChanged);
    tl->setReverse(true);
    QCOMPARE(tl->isReverse(), true);
    QCOMPARE(revSpy.count(), 1);

    tl->addItem("Step 1", "Content 1");
    tl->addItem("Step 2", "Content 2", "green");
    QCOMPARE(tl->count(), 2);
    QCOMPARE(tl->itemAt(0).title, "Step 1");
    QCOMPARE(tl->itemAt(1).color, "green");
    tl->clearItems();
    QCOMPARE(tl->count(), 0);

    // AntDescriptions
    auto* desc = new AntDescriptions;
    QCOMPARE(desc->title(), QString());
    QCOMPARE(desc->extra(), QString());
    QCOMPARE(desc->columnCount(), 3);
    QCOMPARE(desc->isBordered(), false);
    QCOMPARE(desc->isVertical(), false);

    QSignalSpy dTitleSpy(desc, &AntDescriptions::titleChanged);
    desc->setTitle("User Info");
    QCOMPARE(desc->title(), "User Info");
    QCOMPARE(dTitleSpy.count(), 1);

    QSignalSpy dExtraSpy(desc, &AntDescriptions::extraChanged);
    desc->setExtra("Edit");
    QCOMPARE(desc->extra(), "Edit");
    QCOMPARE(dExtraSpy.count(), 1);

    QSignalSpy colSpy(desc, &AntDescriptions::columnCountChanged);
    desc->setColumnCount(2);
    QCOMPARE(desc->columnCount(), 2);
    QCOMPARE(colSpy.count(), 1);

    QSignalSpy dBorderSpy(desc, &AntDescriptions::borderedChanged);
    desc->setBordered(true);
    QCOMPARE(desc->isBordered(), true);
    QCOMPARE(dBorderSpy.count(), 1);

    // variant 别名（上游 v6）
    QCOMPARE(desc->variant(), Ant::Variant::Outlined);
    QSignalSpy dVariantSpy(desc, &AntDescriptions::variantChanged);
    desc->setVariant(Ant::Variant::Borderless);
    QCOMPARE(desc->variant(), Ant::Variant::Borderless);
    QCOMPARE(desc->isBordered(), false);
    QCOMPARE(dVariantSpy.count(), 1);
    QCOMPARE(dBorderSpy.count(), 2);

    QSignalSpy vertSpy(desc, &AntDescriptions::verticalChanged);
    desc->setVertical(true);
    QCOMPARE(desc->isVertical(), true);
    QCOMPARE(vertSpy.count(), 1);

    auto* di = new AntDescriptionsItem("Name", "Alice");
    desc->addItem(di);
    QCOMPARE(desc->items().size(), 1);
    desc->addItem("Age", "30", 2);
    QCOMPARE(desc->items().size(), 2);
    desc->clearItems();
    QCOMPARE(desc->items().size(), 0);

    // AntQRCode
    auto* qr = new AntQRCode;
    QCOMPARE(qr->value(), QStringLiteral("https://github.com/sorrowfeng/qt-ant-design"));
    QVERIFY(!qr->qrMatrix().isEmpty());
    QCOMPARE(qr->qrSize(), 160);
    QCOMPARE(qr->errorLevel(), Ant::QRCodeErrorLevel::M);
    QCOMPARE(qr->iconSize(), 40);
    QCOMPARE(qr->isBordered(), true);
    QCOMPARE(qr->status(), Ant::QRCodeStatus::Active);

    QSignalSpy valSpy(qr, &AntQRCode::valueChanged);
    const auto defaultMatrix = qr->qrMatrix();
    qr->setValue("https://example.com");
    QCOMPARE(qr->value(), "https://example.com");
    QVERIFY(qr->qrMatrix() != defaultMatrix);
    QCOMPARE(valSpy.count(), 1);

    QSignalSpy qrSizeSpy(qr, &AntQRCode::qrSizeChanged);
    qr->setQrSize(200);
    QCOMPARE(qr->qrSize(), 200);
    QCOMPARE(qrSizeSpy.count(), 1);

    QSignalSpy colorSpy(qr, &AntQRCode::colorChanged);
    qr->setColor(Qt::black);
    QCOMPARE(qr->color(), QColor(Qt::black));
    QCOMPARE(colorSpy.count(), 1);

    QSignalSpy bgSpy(qr, &AntQRCode::bgColorChanged);
    qr->setBgColor(Qt::white);
    QCOMPARE(qr->bgColor(), QColor(Qt::white));
    QCOMPARE(bgSpy.count(), 1);

    QSignalSpy levelSpy(qr, &AntQRCode::errorLevelChanged);
    qr->setErrorLevel(Ant::QRCodeErrorLevel::H);
    QCOMPARE(qr->errorLevel(), Ant::QRCodeErrorLevel::H);
    QCOMPARE(levelSpy.count(), 1);

    QSignalSpy qrBorderSpy(qr, &AntQRCode::borderedChanged);
    qr->setBordered(false);
    QCOMPARE(qr->isBordered(), false);
    QCOMPARE(qrBorderSpy.count(), 1);

    QSignalSpy statusSpy(qr, &AntQRCode::statusChanged);
    qr->setStatus(Ant::QRCodeStatus::Expired);
    QCOMPARE(qr->status(), Ant::QRCodeStatus::Expired);
    QCOMPARE(statusSpy.count(), 1);

    // AntWatermark
    auto* wm = new AntWatermark;
    QCOMPARE(wm->content(), QStringList());
    QCOMPARE(wm->rotate(), -22.0);

    QSignalSpy contentSpy(wm, &AntWatermark::contentChanged);
    wm->setContent({"Secret", "Draft"});
    QCOMPARE(wm->content().size(), 2);
    QCOMPARE(contentSpy.count(), 1);

    QSignalSpy rotSpy(wm, &AntWatermark::rotateChanged);
    wm->setRotate(-30.0);
    QCOMPARE(wm->rotate(), -30.0);
    QCOMPARE(rotSpy.count(), 1);

    wm->setContent("Single line");
    QCOMPARE(wm->content().size(), 1);

    // AntCarousel
    auto* car = new AntCarousel;
    QCOMPARE(car->autoPlay(), false);
    QCOMPARE(car->interval(), 3000);
    QCOMPARE(car->showDots(), true);
    QCOMPARE(car->manualNavigationEnabled(), true);
    QCOMPARE(car->showArrows(), false);
    QCOMPARE(car->currentIndex(), 0);
    QCOMPARE(car->count(), 0);

    QSignalSpy autoSpy(car, &AntCarousel::autoPlayChanged);
    car->setAutoPlay(true);
    QCOMPARE(car->autoPlay(), true);
    QCOMPARE(autoSpy.count(), 1);

    QSignalSpy intSpy(car, &AntCarousel::intervalChanged);
    car->setInterval(5000);
    QCOMPARE(car->interval(), 5000);
    QCOMPARE(intSpy.count(), 1);

    QSignalSpy dotsSpy(car, &AntCarousel::showDotsChanged);
    car->setShowDots(false);
    QCOMPARE(car->showDots(), false);
    QCOMPARE(dotsSpy.count(), 1);

    QSignalSpy manualSpy(car, &AntCarousel::manualNavigationEnabledChanged);
    car->setManualNavigationEnabled(false);
    QCOMPARE(car->manualNavigationEnabled(), false);
    QCOMPARE(manualSpy.count(), 1);

    QSignalSpy arrowsSpy(car, &AntCarousel::showArrowsChanged);
    car->setShowArrows(true);
    QCOMPARE(car->showArrows(), true);
    QCOMPARE(arrowsSpy.count(), 1);

    auto* s1 = new QWidget;
    auto* s2 = new QWidget;
    car->resize(240, 160);
    car->addSlide(s1);
    car->addSlide(s2);
    QCOMPARE(car->count(), 2);

    QSignalSpy idxSpy(car, &AntCarousel::currentIndexChanged);
    car->setCurrentIndex(1);
    QCOMPARE(car->currentIndex(), 1);
    QCOMPARE(idxSpy.count(), 1);
    QCOMPARE(car->transitionProgress(), 0.0);
    QVERIFY(!s1->isHidden());
    QVERIFY(!s2->isHidden());
    QCOMPARE(s1->geometry(), car->rect());
    QCOMPARE(s2->geometry().left(), car->width());
    QTRY_VERIFY_WITH_TIMEOUT(s1->isHidden(), 1000);
    QCOMPARE(s2->geometry(), car->rect());

    car->clearSlides();
    QCOMPARE(car->count(), 0);

    // AntCollapse
    auto* col = new AntCollapse;
    QCOMPARE(col->accordion(), false);
    QCOMPARE(col->bordered(), true);

    QSignalSpy accSpy(col, &AntCollapse::accordionChanged);
    col->setAccordion(true);
    QCOMPARE(col->accordion(), true);
    QCOMPARE(accSpy.count(), 1);

    QSignalSpy cbSpy(col, &AntCollapse::borderedChanged);
    col->setBordered(false);
    QCOMPARE(col->bordered(), false);
    QCOMPARE(cbSpy.count(), 1);

    auto* p = col->addPanel("Panel 1");
    QCOMPARE(p->title(), "Panel 1");
    QCOMPARE(p->isExpanded(), false);

    QSignalSpy pTitleSpy(p, &AntCollapsePanel::titleChanged);
    p->setTitle("Updated");
    QCOMPARE(p->title(), "Updated");
    QCOMPARE(pTitleSpy.count(), 1);

    QSignalSpy expSpy(p, &AntCollapsePanel::expandedChanged);
    p->setExpanded(true);
    QCOMPARE(p->isExpanded(), true);
    QCOMPARE(expSpy.count(), 1);
}

void TestAntDataDisplayB::carouselPlacementAndSlideLifetime()
{
    AntCarousel carousel;
    carousel.setAutoPlay(false);
    carousel.resize(320, 180);
    auto* first = new QWidget;
    auto* second = new QWidget;
    carousel.addSlide(first);
    carousel.addSlide(second);
    carousel.addSlide(second);
    QCOMPARE(carousel.count(), 2);
    QCOMPARE(carousel.dotPlacement(), Ant::EdgePlacement::Bottom);
    QSignalSpy spy(&carousel, &AntCarousel::dotPlacementChanged);
    carousel.setDotPlacement(Ant::EdgePlacement::Start);
    carousel.setDotPlacement(Ant::EdgePlacement::Start);
    QCOMPARE(spy.count(), 1);
    carousel.setLayoutDirection(Qt::LeftToRight);
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));
    QTest::mouseClick(&carousel, Qt::LeftButton, Qt::NoModifier, QPoint(13, 106));
    QCOMPARE(carousel.currentIndex(), 1);
    carousel.setTransitionProgress(0.5);
    QCOMPARE(second->pos(), QPoint(0, 90));
    QCOMPARE(first->pos(), QPoint(0, -90));
    carousel.setLayoutDirection(Qt::RightToLeft);
    QTest::mouseClick(&carousel, Qt::LeftButton, Qt::NoModifier, QPoint(307, 74));
    QCOMPARE(carousel.currentIndex(), 0);
    carousel.setDotPlacement(Ant::EdgePlacement::Top);
    QTest::mouseClick(&carousel, Qt::LeftButton, Qt::NoModifier, QPoint(144, 13));
    QCOMPARE(carousel.currentIndex(), 1);
    delete first;
    QCOMPARE(carousel.count(), 1);
    QCOMPARE(carousel.currentIndex(), 0);
    QCOMPARE(second->geometry(), carousel.rect());
    QVERIFY(!carousel.property("antCarouselTransitionRunning").toBool());
    second->setParent(nullptr);
    QCOMPARE(carousel.count(), 0);
    delete second;
}

void TestAntDataDisplayB::carouselPausesAutoplayAndScopesTransitionWork()
{
    AntCarousel carousel;
    carousel.setAutoPlay(true);
    carousel.setShowArrows(true);
    carousel.resize(260, 160);
    carousel.setInterval(1000);
    auto* first = new SolidColorTestWidget(QColor(QStringLiteral("#1677ff")));
    first->setObjectName(QStringLiteral("first-slide"));
    auto* second = new SolidColorTestWidget(QColor(QStringLiteral("#52c41a")));
    second->setObjectName(QStringLiteral("second-slide"));
    carousel.addSlide(first);
    carousel.addSlide(second);

    QVERIFY(!carousel.property("antCarouselAutoPlayTimerActive").toBool());
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));
    QTRY_VERIFY(carousel.property("antCarouselAutoPlayTimerActive").toBool());

    carousel.setInterval(80);
    const int timerRefreshBeforeManualNext = carousel.property("antCarouselAutoPlayTimerRefreshCount").toInt();
    carousel.next();
    QCOMPARE(carousel.currentIndex(), 1);
    QVERIFY(carousel.property("antCarouselAutoPlayTimerRefreshCount").toInt() > timerRefreshBeforeManualNext);
    QVERIFY(carousel.property("antCarouselTransitionRunning").toBool());
    QVERIFY(!carousel.property("antCarouselAutoPlayTimerActive").toBool());
    QVERIFY(carousel.property("antCarouselDeferredAutoPlayRestart").toBool());
    QTest::qWait(220);
    QCOMPARE(carousel.currentIndex(), 1);
    QVERIFY(!carousel.property("antCarouselAutoPlayTimerActive").toBool());
    carousel.setInterval(1000);
    QTRY_COMPARE_WITH_TIMEOUT(second->geometry(), carousel.rect(), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(!carousel.property("antCarouselTransitionRunning").toBool(), 1000);
    QVERIFY(carousel.property("antCarouselAutoPlayTimerActive").toBool());
    QVERIFY(!carousel.property("antCarouselDeferredAutoPlayRestart").toBool());
    carousel.previous();
    QCOMPARE(carousel.currentIndex(), 0);
    QTRY_COMPARE_WITH_TIMEOUT(first->geometry(), carousel.rect(), 1000);

    const int indexBeforeHide = carousel.currentIndex();
    carousel.hide();
    QCoreApplication::processEvents();
    QVERIFY(!carousel.property("antCarouselAutoPlayTimerActive").toBool());
    QTest::qWait(120);
    QCOMPARE(carousel.currentIndex(), indexBeforeHide);

    carousel.setAutoPlay(false);
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));
    QVERIFY(!carousel.property("antCarouselAutoPlayTimerActive").toBool());

    const int dotsPaintBefore = carousel.property("antCarouselDotsPaintUpdateCount").toInt();
    carousel.setCurrentIndex(1);
    QCOMPARE(carousel.currentIndex(), 1);
    QCOMPARE(carousel.property("antCarouselLastUpdateMode").toString(), QStringLiteral("transition"));
    const int dotsPaintAfterStart = carousel.property("antCarouselDotsPaintUpdateCount").toInt();
    const int dotsGeometryAfterStart = carousel.property("antCarouselDotsGeometryUpdateCount").toInt();
    const int slideGeometryAfterStart = carousel.property("antCarouselSlideGeometryUpdateCount").toInt();
    QVERIFY(dotsPaintAfterStart > dotsPaintBefore);

    QTest::qWait(120);
    QVERIFY(carousel.property("antCarouselSlideGeometryUpdateCount").toInt() > slideGeometryAfterStart);
    QCOMPARE(carousel.property("antCarouselDotsPaintUpdateCount").toInt(), dotsPaintAfterStart);
    QCOMPARE(carousel.property("antCarouselDotsGeometryUpdateCount").toInt(), dotsGeometryAfterStart);

    QTRY_VERIFY_WITH_TIMEOUT(first->isHidden(), 1000);
    QCOMPARE(second->geometry(), carousel.rect());

    QSignalSpy slideClickedSpy(&carousel, &AntCarousel::slideClicked);
    QTest::mouseClick(second, Qt::LeftButton, Qt::NoModifier, second->rect().center());
    QCOMPARE(slideClickedSpy.count(), 1);
    QCOMPARE(slideClickedSpy.first().at(0).toInt(), 1);
    QCOMPARE(qvariant_cast<QWidget*>(slideClickedSpy.first().at(1)), second);

    carousel.previous();
    QCOMPARE(carousel.currentIndex(), 0);
    QTRY_COMPARE_WITH_TIMEOUT(first->geometry(), carousel.rect(), 1000);

    carousel.next();
    QCOMPARE(carousel.currentIndex(), 1);
    QTRY_COMPARE_WITH_TIMEOUT(second->geometry(), carousel.rect(), 1000);

    carousel.setCurrentIndex(0);
    QTRY_COMPARE_WITH_TIMEOUT(first->geometry(), carousel.rect(), 1000);
    QTest::mouseClick(&carousel, Qt::LeftButton, Qt::NoModifier, QPoint(carousel.width() - 20, carousel.height() / 2));
    QCOMPARE(carousel.currentIndex(), 1);
    QTRY_COMPARE_WITH_TIMEOUT(second->geometry(), carousel.rect(), 1000);

    carousel.setManualNavigationEnabled(false);
    const int clicksBeforeDisabledNav = slideClickedSpy.count();
    QTest::mouseClick(second, Qt::LeftButton, Qt::NoModifier, QPoint(20, second->height() / 2));
    QCOMPARE(carousel.currentIndex(), 1);
    QCOMPARE(slideClickedSpy.count(), clicksBeforeDisabledNav + 1);

    carousel.setManualNavigationEnabled(true);
    carousel.setShowArrows(false);
    const int clicksBeforeHiddenArrows = slideClickedSpy.count();
    QTest::mouseClick(second, Qt::LeftButton, Qt::NoModifier, QPoint(20, second->height() / 2));
    QCOMPARE(carousel.currentIndex(), 1);
    QCOMPARE(slideClickedSpy.count(), clicksBeforeHiddenArrows + 1);
}

void TestAntDataDisplayB::collapseCachesSizeHintsAndScopesAnimationUpdates()
{
    AntCollapse collapse;
    collapse.resize(320, 180);
    auto* panel = collapse.addPanel(QStringLiteral("Details"));
    auto* content = new QLabel(QStringLiteral("Cached animated content"));
    content->setMinimumHeight(64);
    panel->setContentWidget(content);

    const QSize firstPanelHint = panel->sizeHint();
    const int panelBuilds = panel->property("antCollapsePanelSizeHintBuildCount").toInt();
    const int panelHits = panel->property("antCollapsePanelSizeHintHitCount").toInt();
    QVERIFY(firstPanelHint.height() >= 46);
    QVERIFY(panelBuilds > 0);
    QCOMPARE(panel->sizeHint(), firstPanelHint);
    QCOMPARE(panel->property("antCollapsePanelSizeHintBuildCount").toInt(), panelBuilds);
    QVERIFY(panel->property("antCollapsePanelSizeHintHitCount").toInt() > panelHits);

    const QSize firstCollapseHint = collapse.sizeHint();
    const int collapseBuilds = collapse.property("antCollapseSizeHintBuildCount").toInt();
    const int collapseHits = collapse.property("antCollapseSizeHintHitCount").toInt();
    QCOMPARE(collapse.sizeHint(), firstCollapseHint);
    QCOMPARE(collapse.property("antCollapseSizeHintBuildCount").toInt(), collapseBuilds);
    QVERIFY(collapse.property("antCollapseSizeHintHitCount").toInt() > collapseHits);

    collapse.show();
    QVERIFY(QTest::qWaitForWindowExposed(&collapse));
    const int contentUpdates = panel->property("antCollapsePanelContentRegionUpdateCount").toInt();
    const int layoutUpdates = panel->property("antCollapsePanelLayoutUpdateCount").toInt();
    const int buildsBeforeExpand = panel->property("antCollapsePanelSizeHintBuildCount").toInt();
    panel->setExpanded(true);
    QCOMPARE(panel->isExpanded(), true);
    QTRY_VERIFY(panel->property("antCollapsePanelContentRegionUpdateCount").toInt() > contentUpdates);
    QVERIFY(panel->property("antCollapsePanelLayoutUpdateCount").toInt() > layoutUpdates);
    QTRY_VERIFY_WITH_TIMEOUT(panel->sizeHint().height() > firstPanelHint.height(), 1000);
    QVERIFY(panel->property("antCollapsePanelSizeHintBuildCount").toInt() > buildsBeforeExpand);

    const int updatesAfterExpand = panel->property("antCollapsePanelContentRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(panel->contentWidget()->isVisible(), 1000);
    QTRY_COMPARE_WITH_TIMEOUT(panel->property("antCollapsePanelLastUpdateMode").toString(), QStringLiteral("animation"), 1000);
    panel->setExpanded(false);
    QTRY_VERIFY(panel->property("antCollapsePanelContentRegionUpdateCount").toInt() > updatesAfterExpand);

    const int headerUpdates = panel->property("antCollapsePanelRegionUpdateCount").toInt();
    QEnterEvent enterEvent(QPointF(12, 12), QPointF(12, 12), QPointF(panel->mapToGlobal(QPoint(12, 12))));
    QCoreApplication::sendEvent(panel, &enterEvent);
    QCOMPARE(panel->property("antCollapsePanelLastUpdateMode").toString(), QStringLiteral("hover"));
    QVERIFY(panel->property("antCollapsePanelRegionUpdateCount").toInt() > headerUpdates);
}

void TestAntDataDisplayB::listyPropertiesGroupingAndSignals()
{
    AntListy list;
    auto* w = &list;
    QCOMPARE(w->count(), 0);
    QCOMPARE(w->isGroupingEnabled(), false);
    QCOMPARE(w->hasStickyGroupHeader(), false);
    QCOMPARE(w->isDragSortingEnabled(), false);
    QCOMPARE(w->isLoading(), false);
    QCOMPARE(w->currentRow(), -1);

    QList<AntListyItem> items;
    for (int i = 0; i < 4; ++i)
    {
        AntListyItem item;
        item.key = QStringLiteral("k%1").arg(i);
        item.title = QStringLiteral("Item %1").arg(i);
        item.group = i < 2 ? QStringLiteral("GroupA") : QStringLiteral("GroupB");
        items.append(item);
    }
    w->setItems(items);
    QCOMPARE(w->count(), 4);
    QCOMPARE(w->itemKey(1), QStringLiteral("k1"));
    QCOMPARE(w->itemAt(2).group, QStringLiteral("GroupB"));

    QSignalSpy clickSpy(w, &AntListy::itemClicked);
    QSignalSpy groupingSpy(w, &AntListy::groupingEnabledChanged);
    w->setGroupingEnabled(true);
    QCOMPARE(w->isGroupingEnabled(), true);
    QCOMPARE(groupingSpy.count(), 1);

    QSignalSpy stickySpy(w, &AntListy::stickyGroupHeaderChanged);
    w->setStickyGroupHeader(true);
    QCOMPARE(w->hasStickyGroupHeader(), true);
    QCOMPARE(stickySpy.count(), 1);

    // 拖拽排序与分组互斥：开启拖拽时自动关闭分组
    QSignalSpy dragSpy(w, &AntListy::dragSortingEnabledChanged);
    w->setDragSortingEnabled(true);
    QCOMPARE(w->isDragSortingEnabled(), true);
    QCOMPARE(w->isGroupingEnabled(), false);
    QCOMPARE(dragSpy.count(), 1);

    QSignalSpy loadingSpy(w, &AntListy::loadingChanged);
    w->setLoading(true);
    QCOMPARE(w->isLoading(), true);
    QCOMPARE(loadingSpy.count(), 1);
    w->setLoading(false);
    QCOMPARE(w->isLoading(), false);

    // 滚动定位与当前行
    w->setCurrentRow(2);
    QCOMPARE(w->currentRow(), 2);
    QSignalSpy currentSpy(w, &AntListy::currentRowChanged);
    w->setCurrentRow(1);
    QCOMPARE(w->currentRow(), 1);
    QCOMPARE(currentSpy.count(), 1);

    w->scrollToKey(QStringLiteral("k3"));
    w->scrollToRow(0);
    w->scrollToRow(-1);
    w->scrollToRow(999);

    // 渲染烟测
    w->resize(280, 200);
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w));
    QImage img(w->size(), QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    QPainter painter(&img);
    w->render(&painter);
    painter.end();
    bool hasPixel = false;
    for (int y = 0; y < img.height() && !hasPixel; ++y)
    {
        for (int x = 0; x < img.width(); ++x)
        {
            if (qAlpha(img.pixel(x, y)) > 0)
            {
                hasPixel = true;
                break;
            }
        }
    }
    QVERIFY(hasPixel);
    w->clear();
    QCOMPARE(w->count(), 0);
    QCOMPARE(clickSpy.count(), 0);
}

void TestAntDataDisplayB::listyGroupedRowsUseItemIndices()
{
    AntListy list;
    list.resize(280, 160);
    list.setGroupingEnabled(true);
    list.setStickyGroupHeader(true);
    QList<AntListyItem> items;
    for (int i = 0; i < 27; ++i)
    {
        const QString key = QString::number(i);
        items.append(AntListyItem{key, key, {}, QString::number(i / 3)});
    }
    list.setItems(items);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));
    auto* view = list.findChild<QListView*>();
    QVERIFY(view);
    QCOMPARE(view->model()->rowCount(), 36);
    list.scrollToRow(12);
    const QModelIndex target = view->model()->index(17, 0); // 第 13 个条目前有 5 个分组头
    QCOMPARE(view->indexAt(view->viewport()->rect().center()), target);
    QSignalSpy clicks(&list, &AntListy::itemClicked);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->visualRect(target).center());
    QCOMPARE(clicks.count(), 1);
    QCOMPARE(clicks.first().at(0).toInt(), 12);
    QCOMPARE(clicks.first().at(1).toString(), QStringLiteral("12"));
    list.setCurrentRow(20);
    QCOMPARE(view->currentIndex().row(), 27);
    QCOMPARE(list.currentRow(), 20);

    list.setLoading(true);
    list.addItem(QStringLiteral("Same group"), QStringLiteral("8"));
    list.addItem(QStringLiteral("Next group"), QStringLiteral("9"));
    QCOMPARE(view->model()->rowCount(), 40); // 29 条目、10 组头、1 加载行
    list.setLoading(false);
    QCOMPARE(view->model()->rowCount(), 39);
    QCOMPARE(list.currentRow(), 20);
    list.setCurrentRow(28);
    QCOMPARE(view->currentIndex().row(), 38);
    list.setCurrentRow(-1);
    list.setCurrentRow(list.count());
    QCOMPARE(list.currentRow(), 28);
}

void TestAntDataDisplayB::listyCanLoadSuccessivePages()
{
    AntListy list;
    list.resize(280, 160);
    QList<AntListyItem> page;
    for (int i = 0; i < 12; ++i)
    {
        page.append(AntListyItem{{}, QString::number(i), {}, {}});
    }
    list.setItems(page);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));
    auto* view = list.findChild<QListView*>();
    QVERIFY(view);
    auto* bar = view->verticalScrollBar();
    QTRY_VERIFY(bar->maximum() > 0);
    list.setCurrentRow(1);
    QSignalSpy requests(&list, &AntListy::loadMoreRequested);
    QSignalSpy resets(view->model(), &QAbstractItemModel::modelReset);
    bar->setValue(bar->maximum());
    QCOMPARE(requests.count(), 1);
    list.addItems({});
    bar->setValue(0);
    bar->setValue(bar->maximum());
    QCOMPARE(requests.count(), 1);

    const int firstEnd = bar->maximum();
    list.setLoading(true);
    list.addItems(page);
    QTRY_VERIFY(bar->maximum() > firstEnd);
    bar->setValue(bar->maximum());
    QCOMPARE(requests.count(), 1);
    list.setLoading(false);
    bar->setValue(0);
    bar->setValue(bar->maximum());
    QCOMPARE(requests.count(), 2);
    list.addItem(QStringLiteral("Single item"));
    bar->setValue(0);
    bar->setValue(bar->maximum());
    QCOMPARE(requests.count(), 3);
    QCOMPARE(list.currentRow(), 1);
    QCOMPARE(resets.count(), 0);
}

void TestAntDataDisplayB::listWidgetCompatibilityApis()
{
    AntListWidget list;
    list.addItem(QStringLiteral("Alpha"));
    list.addItems({QStringLiteral("Beta"), QStringLiteral("Gamma")});
    list.insertItem(1, QStringLiteral("Inserted"));

    QCOMPARE(list.count(), 4);
    QCOMPARE(list.item(0)->text(), QStringLiteral("Alpha"));
    QCOMPARE(list.item(1)->text(), QStringLiteral("Inserted"));
    QCOMPARE(list.row(list.item(2)), 2);
    QCOMPARE(list.itemAt(2), list.item(2));

    QSignalSpy itemChangedSpy(&list, &AntList::itemChanged);
    list.item(0)->setData(Qt::UserRole, QStringLiteral("alpha-id"));
    QCOMPARE(list.item(0)->data(Qt::UserRole).toString(), QStringLiteral("alpha-id"));
    list.item(0)->setText(QStringLiteral("Alpha Prime"));
    QCOMPARE(list.item(0)->text(), QStringLiteral("Alpha Prime"));
    QVERIFY(itemChangedSpy.count() >= 2);

    const QList<AntListItem*> found = list.findItems(QStringLiteral("Gamma"), Qt::MatchExactly);
    QCOMPARE(found.size(), 1);
    QCOMPARE(found.first(), list.item(3));

    QSignalSpy currentItemSpy(&list, &AntList::currentItemChanged);
    QSignalSpy currentRowSpy(&list, &AntList::currentRowChanged);
    QSignalSpy selectionSpy(&list, &AntList::itemSelectionChanged);
    list.setCurrentRow(2);
    QCOMPARE(list.currentRow(), 2);
    QCOMPARE(list.currentItem(), list.item(2));
    QCOMPARE(list.selectedItems(), QList<AntListItem*>{list.item(2)});
    QCOMPARE(currentItemSpy.count(), 1);
    QCOMPARE(currentRowSpy.count(), 1);
    QVERIFY(selectionSpy.count() >= 1);

    list.setSelectionMode(QAbstractItemView::MultiSelection);
    list.setItemSelected(list.item(0), true);
    list.setItemSelected(list.item(2), true);
    QCOMPARE(list.selectedItems().size(), 2);

    list.sortItems(Qt::AscendingOrder);
    QCOMPARE(list.item(0)->text(), QStringLiteral("Alpha Prime"));

    list.resize(240, list.sizeHint().height());
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));

    QSignalSpy clickedSpy(&list, &AntList::itemClicked);
    QTest::mouseClick(&list, Qt::LeftButton, Qt::NoModifier, list.visualItemRect(list.item(0)).center());
    QCOMPARE(clickedSpy.count(), 1);
    QCOMPARE(clickedSpy.takeFirst().at(0).value<AntListItem*>(), list.item(0));

    AntListItem* taken = list.takeItem(1);
    QVERIFY(taken != nullptr);
    QCOMPARE(taken->parentWidget(), nullptr);
    delete taken;
    QCOMPARE(list.count(), 3);
}

void TestAntDataDisplayB::listContextMenusUseAntMenu()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    QTest::failOnWarning("QObject: shared QObject was deleted directly. The program is malformed and may crash.");
#endif
    AntListWidget list;
    list.addItems({QStringLiteral("Alpha"), QStringLiteral("Beta"), QStringLiteral("Gamma")});
    list.resize(260, 180);

    auto* fallbackMenu = new AntMenu(&list);
    fallbackMenu->setSelectable(false);
    fallbackMenu->addItem(QStringLiteral("refresh"), QStringLiteral("Refresh"), Ant::IconType::Home);
    list.setContextMenu(fallbackMenu);

    auto* itemMenu = new AntMenu(&list);
    itemMenu->setSelectable(false);
    itemMenu->addItem(QStringLiteral("open"), QStringLiteral("Open"), Ant::IconType::Edit);
    itemMenu->addItem(QStringLiteral("delete"), QStringLiteral("Delete"), Ant::IconType::Delete, QString(), false, true);
    list.setItemContextMenu(list.item(1), itemMenu);

    QSignalSpy requestedSpy(&list, &AntList::contextMenuRequested);
    QSignalSpy aboutToShowSpy(&list, &AntList::contextMenuAboutToShow);
    QSignalSpy itemMenuClickSpy(itemMenu, &AntMenu::itemClicked);

    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));

    const QPoint betaPos = list.visualItemRect(list.item(1)).center();
    QContextMenuEvent betaContextEvent(QContextMenuEvent::Mouse, betaPos, list.mapToGlobal(betaPos));
    QCoreApplication::sendEvent(&list, &betaContextEvent);

    QVERIFY(betaContextEvent.isAccepted());
    QCOMPARE(list.contextMenuItem(), list.item(1));
    QCOMPARE(list.currentItem(), list.item(1));
    QCOMPARE(requestedSpy.count(), 1);
    QCOMPARE(requestedSpy.at(0).at(0).value<AntListItem*>(), list.item(1));
    QCOMPARE(aboutToShowSpy.count(), 1);
    QCOMPARE(aboutToShowSpy.at(0).at(0).value<AntMenu*>(), itemMenu);

    QTRY_VERIFY(visibleListContextMenuPopup() != nullptr);
    QWidget* popup = visibleListContextMenuPopup();
    QVERIFY(popup);
    auto* popupMenu = popup->findChild<AntMenu*>(QStringLiteral("AntListContextMenu"));
    QVERIFY(popupMenu);
    QVERIFY(popupMenu != itemMenu);
    QCOMPARE(popupMenu->itemAt(0).key, QStringLiteral("open"));
    QCOMPARE(popupMenu->itemAt(1).danger, true);

    QPointer<QWidget> popupGuard = popup;
    QTest::mouseClick(popupMenu,
                      Qt::LeftButton,
                      Qt::NoModifier,
                      QPoint(popupMenu->width() / 2, qMin(24, qMax(0, popupMenu->height() - 1))));
    // 隐藏时立即结束当前上下文，不依赖弹窗的延迟销毁。
    QCOMPARE(list.contextMenuItem(), nullptr);
    QTRY_COMPARE(itemMenuClickSpy.count(), 1);
    QCOMPARE(itemMenuClickSpy.takeFirst().at(0).toString(), QStringLiteral("open"));
    QTRY_VERIFY(!popupGuard || !popupGuard->isVisible());

    const QPoint blankPos(12, list.height() - 12);
    QContextMenuEvent blankContextEvent(QContextMenuEvent::Mouse, blankPos, list.mapToGlobal(blankPos));
    QCoreApplication::sendEvent(&list, &blankContextEvent);

    QVERIFY(blankContextEvent.isAccepted());
    QCOMPARE(list.contextMenuItem(), nullptr);
    QCOMPARE(requestedSpy.count(), 2);
    QCOMPARE(aboutToShowSpy.count(), 2);
    QCOMPARE(aboutToShowSpy.at(1).at(0).value<AntMenu*>(), fallbackMenu);

    QTRY_VERIFY(visibleListContextMenuPopup() != nullptr);
    popup = visibleListContextMenuPopup();
    QVERIFY(popup);
    popupMenu = popup->findChild<AntMenu*>(QStringLiteral("AntListContextMenu"));
    QVERIFY(popupMenu);
    QCOMPARE(popupMenu->itemAt(0).key, QStringLiteral("refresh"));
    // 不处理 DeferredDelete，让列表析构时直接回收已关闭的子弹窗。
    popup->close();
}

void TestAntDataDisplayB::listItemIconMediaApis()
{
    auto* item = new AntListItem;
    QSignalSpy iconSpy(item, &AntListItem::iconChanged);
    QSignalSpy iconSizeSpy(item, &AntListItem::iconSizeChanged);

    item->setText(QStringLiteral("Media"));
    item->setIcon(Ant::IconType::Home);
    QVERIFY(item->hasIcon());
    QCOMPARE(item->iconType(), Ant::IconType::Home);
    QCOMPARE(item->iconTheme(), Ant::IconTheme::Outlined);
    QCOMPARE(item->data(Qt::DecorationRole).toInt(), static_cast<int>(Ant::IconType::Home));

    item->setIconName(QStringLiteral("GithubOutlined"), Ant::IconTheme::Outlined);
    QCOMPARE(item->iconName(), QStringLiteral("GithubOutlined"));
    QCOMPARE(item->data(Qt::DecorationRole).toString(), QStringLiteral("GithubOutlined"));

    item->setIconSize(QSize(20, 18));
    QCOMPARE(item->iconSize(), QSize(20, 18));
    QCOMPARE(iconSizeSpy.count(), 1);

    QImage image(18, 18, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor("#ff4d4f"));
    item->setIconImage(image);
    QVERIFY(item->hasIcon());
    QCOMPARE(item->iconImage().size(), image.size());
    QVERIFY(item->data(Qt::DecorationRole).canConvert<QPixmap>());

    AntList list;
    list.setBordered(true);
    list.resize(220, 72);
    list.addItem(item);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));

    QImage rendered(list.size(), QImage::Format_ARGB32_Premultiplied);
    rendered.fill(Qt::transparent);
    QPainter painter(&rendered);
    list.render(&painter);

    int redPixels = 0;
    for (int y = 0; y < rendered.height(); ++y)
    {
        for (int x = 0; x < rendered.width(); ++x)
        {
            const QColor pixel = QColor::fromRgba(rendered.pixel(x, y));
            if (pixel.red() > 220 && pixel.green() < 120 && pixel.blue() < 120 && pixel.alpha() > 180)
            {
                ++redPixels;
            }
        }
    }
    QVERIFY(redPixels > 80);

    item->clearIcon();
    QVERIFY(!item->hasIcon());
    QVERIFY(item->icon().isNull());
    QVERIFY(item->iconPixmap().isNull());
    QVERIFY(iconSpy.count() >= 4);
}

void TestAntDataDisplayB::listBulkInsertionCoalescesLayout()
{
    AntList list;
    QStringList labels;
    for (int i = 0; i < 40; ++i)
    {
        labels.append(QStringLiteral("Item %1").arg(i));
    }

    list.addItems(labels);
    QCOMPARE(list.count(), labels.size());
    QCOMPARE(list.item(0)->text(), QStringLiteral("Item 0"));
    QCOMPARE(list.item(39)->text(), QStringLiteral("Item 39"));
    QCOMPARE(list.property("antListLastBulkOperation").toString(), QStringLiteral("addItems"));
    QCOMPARE(list.property("antListLastBulkItemCount").toInt(), labels.size());
    QCOMPARE(list.property("antListLastBulkLayoutCount").toInt(), 1);

    list.insertItems(2, {QStringLiteral("Inserted A"), QStringLiteral("Inserted B")});
    QCOMPARE(list.count(), 42);
    QCOMPARE(list.item(2)->text(), QStringLiteral("Inserted A"));
    QCOMPARE(list.item(3)->text(), QStringLiteral("Inserted B"));
    QCOMPARE(list.property("antListLastBulkOperation").toString(), QStringLiteral("insertItems"));
    QCOMPARE(list.property("antListLastBulkItemCount").toInt(), 2);
    QCOMPARE(list.property("antListLastBulkLayoutCount").toInt(), 1);

    list.resize(240, 160);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));
    QVERIFY(list.maximumScrollOffset() > 0);
    QVERIFY(list.visualItemRect(list.item(0)).isValid());
}

void TestAntDataDisplayB::listInternalScrolling()
{
    AntListWidget list;
    for (int i = 0; i < 12; ++i)
    {
        list.addItem(QStringLiteral("Item %1").arg(i));
    }
    list.resize(240, 96);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));

    QVERIFY(list.maximumScrollOffset() > 0);
    QCOMPARE(list.verticalScrollOffset(), 0);

    QWheelEvent wheelEvent(QPointF(list.rect().center()),
                           QPointF(list.mapToGlobal(list.rect().center())),
                           QPoint(),
                           QPoint(0, -120),
                           Qt::NoButton,
                           Qt::NoModifier,
                           Qt::NoScrollPhase,
                           false);
    QCoreApplication::sendEvent(&list, &wheelEvent);
    QVERIFY(list.verticalScrollOffset() > 0);
    QVERIFY(list.visualItemRect(list.item(0)).top() < 0);

    list.scrollToItem(list.item(list.count() - 1));
    QVERIFY(list.visualItemRect(list.item(list.count() - 1)).bottom() <= list.rect().bottom());
}

void TestAntDataDisplayB::listUsesExpandingLayoutPolicy()
{
    QWidget host;
    auto* layout = new QVBoxLayout(&host);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* list = new AntList;
    list->setBordered(true);
    for (int i = 0; i < 8; ++i)
    {
        list->addItem(QStringLiteral("Item %1").arg(i + 1));
    }
    layout->addWidget(list, 1);

    host.resize(260, 150);
    host.show();
    QCoreApplication::processEvents();

    QCOMPARE(list->sizePolicy().horizontalPolicy(), QSizePolicy::Expanding);
    QCOMPARE(list->sizePolicy().verticalPolicy(), QSizePolicy::Expanding);
    QCOMPARE(list->width(), host.width());
    QCOMPARE(list->height(), host.height());
    QVERIFY(list->maximumScrollOffset() > 0);

    auto* firstItem = list->itemAt(0);
    QVERIFY(firstItem);
    ThemeModeRestorerForDataDisplayBTest restoreTheme;
    const int itemThemeGeometryUpdates = firstItem->property("antThemeRefreshUpdateGeometryCount").toInt();
    antTheme->setThemeMode(restoreTheme.alternateMode());
    QCoreApplication::processEvents();
    QCOMPARE(firstItem->property("antThemeRefreshSizeHintChanged").toBool(), false);
    QCOMPARE(firstItem->property("antThemeRefreshUpdateGeometryCount").toInt(), itemThemeGeometryUpdates);
}

void TestAntDataDisplayB::treeCheckboxConduction()
{
    AntTree tree;
    tree.setCheckable(true);
    AntTreeNode root{QStringLiteral("root"), QStringLiteral("Root")};
    root.expanded = true;
    AntTreeNode locked{QStringLiteral("locked"), QStringLiteral("Locked")};
    locked.disabled = true;
    locked.children.append(AntTreeNode{QStringLiteral("nested"), QStringLiteral("Nested")});
    root.children = {{QStringLiteral("a"), QStringLiteral("A")},
                     {QStringLiteral("b"), QStringLiteral("B")}, locked};
    tree.setTreeData({root});
    const auto original = tree.treeData();
    tree.resize(260, 160);
    QTest::mouseClick(&tree, Qt::LeftButton, Qt::NoModifier, QPoint(60, 42));
    QVERIFY(!original.first().children.first().checked);
    QCOMPARE(tree.checkedKeys(), QStringList{QStringLiteral("a")});
    QCOMPARE(tree.halfCheckedKeys(), QStringList{QStringLiteral("root")});
    tree.setNodeChecked(QStringLiteral("root"), false);
    QVERIFY(tree.checkedKeys().isEmpty());
    QVERIFY(tree.halfCheckedKeys().isEmpty());

    tree.setCheckedKeys({QStringLiteral("root")});
    const QStringList linked{QStringLiteral("root"), QStringLiteral("a"), QStringLiteral("b")};
    QCOMPARE(tree.checkedKeys(), linked);
    tree.setNodeChecked(QStringLiteral("locked"), true);
    QCOMPARE(tree.checkedKeys(), linked);
    tree.setCheckedKeys({QStringLiteral("locked"), QStringLiteral("a")});
    tree.setNodeChecked(QStringLiteral("root"), false);
    QCOMPARE(tree.checkedKeys(), QStringList{QStringLiteral("locked")});

    QSignalSpy strictSpy(&tree, &AntTree::checkStrictlyChanged);
    tree.setCheckStrictly(true);
    tree.setCheckStrictly(true);
    QCOMPARE(strictSpy.count(), 1);
    tree.setCheckedKeys({QStringLiteral("root")});
    QCOMPARE(tree.checkedKeys(), QStringList{QStringLiteral("root")});
    QTest::mouseClick(&tree, Qt::LeftButton, Qt::NoModifier, QPoint(60, 42));
    tree.setNodeChecked(QStringLiteral("root"), false);
    QCOMPARE(tree.checkedKeys(), QStringList{QStringLiteral("a")});
    QVERIFY(tree.halfCheckedKeys().isEmpty());
    tree.setCheckStrictly(false);
    QCOMPARE(tree.halfCheckedKeys(), QStringList{QStringLiteral("root")});
}

void TestAntDataDisplayB::treeCachesFlattenedVisibleNodes()
{
    QVector<AntTreeNode> roots;
    for (int i = 0; i < 4; ++i)
    {
        AntTreeNode root;
        root.key = QStringLiteral("root-%1").arg(i);
        root.title = QStringLiteral("Root %1").arg(i);
        root.expanded = true;
        for (int j = 0; j < 6; ++j)
        {
            AntTreeNode child;
            child.key = QStringLiteral("root-%1-child-%2").arg(i).arg(j);
            child.title = QStringLiteral("Child %1").arg(j);
            child.isLeaf = true;
            root.children.push_back(child);
        }
        roots.push_back(root);
    }

    AntTree tree;
    tree.setCheckable(true);
    tree.resize(320, 160);
    tree.setTreeData(roots);
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), false);
    QCOMPARE(tree.property("antTreeFlatNodeCount").toInt(), 28);
    const int buildsAfterSetData = tree.property("antTreeFlatCacheBuildCount").toInt();
    QVERIFY(buildsAfterSetData > 0);

    auto renderTree = [&tree]() {
        QImage image(tree.QWidget::size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        tree.render(&painter);
    };

    renderTree();
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), true);
    QCOMPARE(tree.property("antTreeFlatNodeCount").toInt(), 28);
    const int initialBuilds = tree.property("antTreeFlatCacheBuildCount").toInt();
    QCOMPARE(initialBuilds, buildsAfterSetData);

    renderTree();
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), true);
    QCOMPARE(tree.property("antTreeFlatCacheBuildCount").toInt(), initialBuilds);

    tree.setCheckedKeys({QStringLiteral("root-1-child-2")});
    const int buildsBeforeCheckedRender = tree.property("antTreeFlatCacheBuildCount").toInt();
    renderTree();
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), false);
    QVERIFY(tree.property("antTreeFlatCacheBuildCount").toInt() > buildsBeforeCheckedRender);
    const int checkedBuilds = tree.property("antTreeFlatCacheBuildCount").toInt();
    renderTree();
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), true);
    QCOMPARE(tree.property("antTreeFlatCacheBuildCount").toInt(), checkedBuilds);

    QMouseEvent moveToFirstRow(QEvent::MouseMove, QPointF(120, 14), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&tree, &moveToFirstRow);
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), true);
    QCOMPARE(tree.property("antTreeLastUpdateMode").toString(), QStringLiteral("row"));
    QCOMPARE(tree.property("antTreeLastRowUpdateCount").toInt(), 1);

    QMouseEvent moveToSecondRow(QEvent::MouseMove, QPointF(120, 42), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&tree, &moveToSecondRow);
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), true);
    QCOMPARE(tree.property("antTreeLastUpdateMode").toString(), QStringLiteral("row"));
    QCOMPARE(tree.property("antTreeLastRowUpdateCount").toInt(), 2);
    QCOMPARE(tree.property("antTreeFlatCacheBuildCount").toInt(), checkedBuilds);

    tree.setNodeExpanded(QStringLiteral("root-0"), false);
    const int collapsedBuilds = tree.property("antTreeFlatCacheBuildCount").toInt();
    QVERIFY(collapsedBuilds > initialBuilds);
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), false);
    QCOMPARE(tree.property("antTreeFlatNodeCount").toInt(), 22);

    renderTree();
    QCOMPARE(tree.property("antTreeFlatCacheHit").toBool(), true);
    QCOMPARE(tree.property("antTreeFlatCacheBuildCount").toInt(), collapsedBuilds);
}

void TestAntDataDisplayB::tableHoverUsesRowScopedUpdates()
{
    AntTable table;
    table.resize(360, 240);
    table.addColumn({QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 140});
    table.addColumn({QStringLiteral("Age"), QStringLiteral("age"), QStringLiteral("age"), 80});
    for (int i = 0; i < 5; ++i)
    {
        AntTableRow row;
        row.data[QStringLiteral("name")] = QStringLiteral("User %1").arg(i);
        row.data[QStringLiteral("age")] = i + 20;
        table.addRow(row);
    }

    const auto sendMouseMove = [&table](const QPoint& pos) {
        QMouseEvent event(QEvent::MouseMove, QPointF(pos), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&table, &event);
    };

    sendMouseMove(QPoint(120, 72));
    QCOMPARE(table.property("antTableLastUpdateMode").toString(), QStringLiteral("row"));
    QCOMPARE(table.property("antTableLastRowUpdateCount").toInt(), 1);

    sendMouseMove(QPoint(120, 128));
    QCOMPARE(table.property("antTableLastUpdateMode").toString(), QStringLiteral("row"));
    QCOMPARE(table.property("antTableLastRowUpdateCount").toInt(), 2);

    QEvent leaveEvent(QEvent::Leave);
    QCoreApplication::sendEvent(&table, &leaveEvent);
    QCOMPARE(table.property("antTableLastUpdateMode").toString(), QStringLiteral("row"));
    QCOMPARE(table.property("antTableLastRowUpdateCount").toInt(), 1);
}

void TestAntDataDisplayB::tableWheelScrollUsesBitBltUpdates()
{
    AntTable table;
    table.resize(360, 240);
    table.addColumn({QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 140});
    table.addColumn({QStringLiteral("Age"), QStringLiteral("age"), QStringLiteral("age"), 80});
    // No pagination: one long page so the body actually scrolls.
    table.setPageSize(200);
    for (int i = 0; i < 40; ++i)
    {
        AntTableRow row;
        row.data[QStringLiteral("name")] = QStringLiteral("User %1").arg(i);
        row.data[QStringLiteral("age")] = i + 20;
        table.addRow(row);
    }

    QCOMPARE(table.scrollY(), 0);

    const auto sendWheel = [&table](int y, int pixels = 0) {
        QWheelEvent event(QPointF(table.rect().center()),
                           QPointF(table.mapToGlobal(table.rect().center())),
                           QPoint(0, pixels),
                           QPoint(0, y),
                           Qt::NoButton,
                           Qt::NoModifier,
                           Qt::NoScrollPhase,
                           false);
        QCoreApplication::sendEvent(&table, &event);
    };

    sendWheel(0, -7);
    QCOMPARE(table.scrollY(), 7);
    sendWheel(0);
    QCOMPARE(table.scrollY(), 7);
    sendWheel(0, 7);
    QCOMPARE(table.scrollY(), 0);

    // Hidden widget: the wheel handler falls back to a body-scoped update.
    sendWheel(-120);
    QVERIFY(table.scrollY() > 0);
    QCOMPARE(table.property("antTableLastUpdateMode").toString(), QStringLiteral("body"));

    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));

    // Visible widget scrolling in range: bit-blit path with a partial repaint.
    sendWheel(120);
    QCOMPARE(table.scrollY(), 0);
    QCOMPARE(table.property("antTableLastUpdateMode").toString(), QStringLiteral("scroll"));
    QCOMPARE(table.property("antTableLastRowUpdateCount").toInt(), 1);

    // Scrolling at the edge must not change the offset and must not repaint.
    sendWheel(120);
    QCOMPARE(table.scrollY(), 0);
    QCOMPARE(table.property("antTableLastUpdateMode").toString(), QStringLiteral("none"));
}

void TestAntDataDisplayB::tableLargePageWindow()
{
    AntTable table;
    table.setPageSize(1);
    table.setRows(QVector<AntTableRow>(100));
    // Constrain all seven slots to 32 px. Wider tables size buttons to the
    // platform font's advance for "100", shifting the first hit target.
    constexpr int margin = 16;
    constexpr int gap = 4;
    constexpr int buttonWidth = 32;
    table.resize(2 * margin + 7 * buttonWidth + 6 * gap, 150);
    const auto click = [&](int fromRight) {
        const int x = table.width() - margin - buttonWidth / 2 - fromRight * (buttonWidth + gap);
        QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier,
                          QPoint(x, table.height() - 24));
    };
    click(5);
    QCOMPARE(table.currentPage(), 2);
    click(1);
    QCOMPARE(table.currentPage(), 7);
    click(3);
    QCOMPARE(table.currentPage(), 7);
    click(0);
    QCOMPARE(table.currentPage(), 100);
    click(5);
    QCOMPARE(table.currentPage(), 95);
    click(6);
    QCOMPARE(table.currentPage(), 1);
}

void TestAntDataDisplayB::tableSelectionCompatibilityApis()
{
    AntTable table;
    table.addColumn({QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 120});

    QVector<AntTableRow> rows;
    AntTableRow alice;
    alice.data[QStringLiteral("name")] = QStringLiteral("Alice");
    alice.tooltip = QStringLiteral("Firmware A - 12 KB");
    rows.push_back(alice);
    AntTableRow bob;
    bob.data[QStringLiteral("name")] = QStringLiteral("Bob");
    rows.push_back(bob);
    table.setRows(rows);

    QCOMPARE(table.rows().size(), 2);
    QCOMPARE(table.rows().at(0).tooltip, QStringLiteral("Firmware A - 12 KB"));
    QCOMPARE(table.currentRowIndex(), -1);

    QSignalSpy selectionSpy(&table, &AntTable::selectionChanged);
    table.selectRow(1);
    QCOMPARE(table.currentRowIndex(), 1);
    QCOMPARE(table.rowAt(1).selected, true);
    QCOMPARE(table.rowAt(0).selected, false);
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("Bob")}));
    QCOMPARE(selectionSpy.count(), 1);

    table.selectRow(0);
    QCOMPARE(table.currentRowIndex(), 0);
    QCOMPARE(table.rowAt(0).selected, true);
    QCOMPARE(table.rowAt(1).selected, false);
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("Alice")}));
    QCOMPARE(selectionSpy.count(), 2);

    table.setRows(rows);
    QCOMPARE(table.currentRowIndex(), -1);
}

void TestAntDataDisplayB::tableSelectionByStableKey()
{
    AntTable table;
    table.setRowSelection(Ant::TableSelectionMode::Checkbox);
    table.setPageSize(2);
    table.addColumn({QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 120});
    table.setRows({{{{QStringLiteral("name"), QStringLiteral("Bob")}, {QStringLiteral("id"), 11}}},
                   {{{QStringLiteral("name"), QStringLiteral("Bob")}, {QStringLiteral("id"), 12}}},
                   {{{QStringLiteral("name"), QStringLiteral("Alice")}, {QStringLiteral("id"), 13}}}});

    QSignalSpy keySpy(&table, &AntTable::rowKeyChanged);
    table.setRowKey(QStringLiteral("id"));
    table.setRowKey(QStringLiteral("id"));
    QCOMPARE(keySpy.count(), 1);
    QCOMPARE(table.rowKey(), QStringLiteral("id"));

    QSignalSpy selectionSpy(&table, &AntTable::selectionChanged);
    table.setSelectedRowKeys({QStringLiteral("12"), QStringLiteral("13"), QStringLiteral("12"), QStringLiteral("missing")});
    QCOMPARE(selectionSpy.count(), 1);
    QCOMPARE(selectionSpy.first().first().toStringList(), QStringList({QStringLiteral("12"), QStringLiteral("13")}));
    QCOMPARE(table.currentRowIndex(), 1);
    QVERIFY(!table.rowAt(0).selected);
    table.setSelectedRowKeys({QStringLiteral("12"), QStringLiteral("13")});
    QCOMPARE(selectionSpy.count(), 1);

    table.setSortOrder(QStringLiteral("name"), Ant::TableSortOrder::Ascending);
    QCOMPARE(table.currentRowIndex(), 2);
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("13"), QStringLiteral("12")}));
    table.setCurrentPage(2);
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, QPoint(24, 28));
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("13")}));
    table.setData(0, QStringLiteral("name"), QStringLiteral("Eve"));
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("13")}));
    table.setData(2, QStringLiteral("id"), 14);
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("14")}));
    QCOMPARE(selectionSpy.last().first().toStringList(), table.selectedRowKeys());
    QSignalSpy pageSpy(&table, &AntTable::pageChanged);
    table.removeRow(2);
    QVERIFY(table.selectedRowKeys().isEmpty());
    QVERIFY(selectionSpy.last().first().toStringList().isEmpty());
    QCOMPARE(table.currentPage(), 1);
    QCOMPARE(pageSpy.count(), 1);
    table.setSelectedRowKeys({QStringLiteral("11")});
    table.setSelectedRowKeys({});
    QVERIFY(table.selectedRowKeys().isEmpty());
    QCOMPARE(table.currentRowIndex(), -1);
}

void TestAntDataDisplayB::tableSelectionHeaderRespectsModeAndDisabledRows()
{
    AntTable table;
    table.setRowKey(QStringLiteral("id"));
    table.setRowSelection(Ant::TableSelectionMode::Radio);
    table.setRows({{{{QStringLiteral("id"), 1}}}, {{{QStringLiteral("id"), 2}}}});
    QSignalSpy spy(&table, &AntTable::selectionChanged);
    table.setSelectedRowKeys({QStringLiteral("missing"), QStringLiteral("2"), QStringLiteral("1")});
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("2")}));
    const auto clickHeader = [&table]() {
        QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, QPoint(24, 28));
    };
    clickHeader();
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, QPoint(24, 140));
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("2")}));
    QCOMPARE(spy.count(), 1);

    auto rows = table.rows();
    rows[0].selected = true;
    table.setRows(rows);
    table.addRow(rows[1]);
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("1")}));

    table.setRowSelection(Ant::TableSelectionMode::Checkbox);
    rows[1].selected = false;
    rows[0].disabled = true;
    rows[0].selected = true;
    rows[1].disabled = true;
    table.setRows(rows);
    spy.clear();
    clickHeader();
    QCOMPARE(spy.count(), 0);
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("1")}));
    rows[1].disabled = false;
    table.setRows(rows);
    clickHeader();
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("1"), QStringLiteral("2")}));
    clickHeader();
    QCOMPARE(table.selectedRowKeys(), QStringList({QStringLiteral("1")}));
    QCOMPARE(spy.count(), 2);
    table.clearRows();
    spy.clear();
    clickHeader();
    QCOMPARE(spy.count(), 0);
}

void TestAntDataDisplayB::timelineCachesPaintLayoutAndColors()
{
    AntTimeline timeline;
    timeline.resize(420, 260);
    timeline.addItem(QStringLiteral("Created"),
                     QStringLiteral("A longer description that wraps and exercises cached vertical item metrics."),
                     QStringLiteral("blue"));
    timeline.addItem(QStringLiteral("Reviewed"), QStringLiteral("Short note."), QStringLiteral("green"));
    timeline.addItem(QStringLiteral("Released"),
                     QStringLiteral("Another wrapped line so repeated paints do not remeasure every item."),
                     QStringLiteral("#722ed1"));

    auto renderTimeline = [&timeline]() {
        QImage image(timeline.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        timeline.render(&painter);
    };

    renderTimeline();
    QCOMPARE(timeline.property("antTimelineLayoutCacheHit").toBool(), false);
    QCOMPARE(timeline.property("antTimelineColorCacheHit").toBool(), false);
    QCOMPARE(timeline.property("antTimelineCachedItemCount").toInt(), 3);

    renderTimeline();
    QCOMPARE(timeline.property("antTimelineLayoutCacheHit").toBool(), true);
    QCOMPARE(timeline.property("antTimelineColorCacheHit").toBool(), true);

    timeline.setReverse(true);
    renderTimeline();
    QCOMPARE(timeline.property("antTimelineLayoutCacheHit").toBool(), false);
    QCOMPARE(timeline.property("antTimelineColorCacheHit").toBool(), true);

    renderTimeline();
    QCOMPARE(timeline.property("antTimelineLayoutCacheHit").toBool(), true);
    QCOMPARE(timeline.property("antTimelineColorCacheHit").toBool(), true);

    timeline.addItem(QStringLiteral("Archived"), QStringLiteral("Cache invalidates after data changes."),
                     QStringLiteral("red"));
    renderTimeline();
    QCOMPARE(timeline.property("antTimelineLayoutCacheHit").toBool(), false);
    QCOMPARE(timeline.property("antTimelineColorCacheHit").toBool(), false);
    QCOMPARE(timeline.property("antTimelineCachedItemCount").toInt(), 4);
}

void TestAntDataDisplayB::qrCodeBoostMatchesAntDesign()
{
    using Level = Ant::QRCodeErrorLevel;
    using Generator = Ant::AntQRGenerator;
    AntQRCode code;
    code.setValue(QStringLiteral("https://ant.design/"));
    QVERIFY(code.boostLevel());
    QCOMPARE(code.errorLevel(), Level::M);
    const auto matrix = code.qrMatrix();
    QCOMPARE(matrix.size(), 25);
    // Ant Design 6.7.4 default output, one 25-bit integer per row.
    static const quint32 expected[] = {
        0x1fdbe7f, 0x1047e41, 0x175525d, 0x175825d, 0x174575d,
        0x1052341, 0x1fd557f, 0x0010700, 0x0aff3ed, 0x1c2c1c1,
        0x0160193, 0x1613470, 0x19e70cb, 0x0caa06d, 0x166a075,
        0x0bacb92, 0x1d495fc, 0x0015f19, 0x1fdc75b, 0x105891d,
        0x174b9fb, 0x175a2bc, 0x174fa35, 0x1054bc8, 0x1fc0723
    };
    for (int row = 0; row < matrix.size(); ++row)
    {
        quint32 actual = 0;
        for (bool dark : matrix.at(row))
            actual = (actual << 1) | quint32(dark);
        QCOMPARE(actual, expected[row]);
    }
    QVERIFY(matrix == Generator::generate(code.value(), Level::Q));
    QSignalSpy boostSpy(&code, &AntQRCode::boostLevelChanged);
    code.setBoostLevel(false);
    QCOMPARE(boostSpy.count(), 1);
    QVERIFY(code.qrMatrix() == Generator::generate(code.value(), Level::M));
    QVERIFY(code.qrMatrix() != matrix);
    code.setBoostLevel(true);
    code.setValue(QString(Generator::maximumDataBytes(10, Level::M), QLatin1Char('a')));
    QVERIFY(code.isEncodingValid());
    QVERIFY(code.qrMatrix() == Generator::generate(code.value(), Level::M, 10));
}

void TestAntDataDisplayB::qrCodeTransparentPaddingAndBorder()
{
    AntQRCode code;
    code.setValue(QStringLiteral("https://ant.design/"));
    code.resize(code.sizeHint());
    QImage image(code.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    code.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    QCOMPARE(image.pixelColor(6, 80).alpha(), 0);
    QVERIFY(image.pixelColor(0, 80).alpha() > 0);
    QVERIFY(image.pixelColor(80, 0).alpha() > 0);
    code.setBgColor(Qt::yellow);
    code.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    QCOMPARE(image.pixelColor(6, 80), QColor(Qt::yellow));
    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
}

void TestAntDataDisplayB::qrCodeReusesRenderedModuleCache()
{
    AntQRCode qr;
    const QSize moduleSize(132, 132);
    const QColor foreground(QStringLiteral("#1677ff"));

    const QPixmap first = qr.cachedQrPixmap(moduleSize, 1.0, foreground);
    QVERIFY(!first.isNull());
    const qint64 firstKey = first.cacheKey();

    const QPixmap second = qr.cachedQrPixmap(moduleSize, 1.0, foreground);
    QCOMPARE(second.cacheKey(), firstKey);

    qr.setStatus(Ant::QRCodeStatus::Expired);
    const QPixmap statusOnly = qr.cachedQrPixmap(moduleSize, 1.0, foreground);
    QCOMPARE(statusOnly.cacheKey(), firstKey);

    const QPixmap highDpi = qr.cachedQrPixmap(moduleSize, 2.0, foreground);
    QVERIFY(!highDpi.isNull());
    QVERIFY(highDpi.cacheKey() != firstKey);
    QCOMPARE(qRound(highDpi.devicePixelRatio() * 1000.0), 2000);

    qr.setValue(QStringLiteral("https://example.com/cache-bust"));
    const QPixmap changedPayload = qr.cachedQrPixmap(moduleSize, 1.0, foreground);
    QVERIFY(changedPayload.cacheKey() != firstKey);
}

void TestAntDataDisplayB::qrCodeRejectsInvalidInputs()
{
    using Generator = Ant::AntQRGenerator;
    using Error = Generator::GenerationError;

    QVERIFY(Generator::isSupportedVersion(Generator::MinimumSupportedVersion));
    QVERIFY(Generator::isSupportedVersion(Generator::MaximumSupportedVersion));
    QVERIFY(!Generator::isSupportedVersion(0));
    QVERIFY(!Generator::isSupportedVersion(11));
    QVERIFY(Generator::isSupportedErrorLevel(Ant::QRCodeErrorLevel::L));
    QVERIFY(Generator::isSupportedErrorLevel(Ant::QRCodeErrorLevel::H));

    const auto negativeLevel = Generator::tryGenerate(
        QStringLiteral("payload"), static_cast<Ant::QRCodeErrorLevel>(-1));
    QCOMPARE(static_cast<int>(negativeLevel.error), static_cast<int>(Error::InvalidErrorLevel));
    QVERIFY(negativeLevel.matrix.isEmpty());

    const auto highLevel = Generator::tryGenerate(
        QStringLiteral("payload"), static_cast<Ant::QRCodeErrorLevel>(4));
    QCOMPARE(static_cast<int>(highLevel.error), static_cast<int>(Error::InvalidErrorLevel));
    QVERIFY(highLevel.matrix.isEmpty());

    for (int version : {-1, 11})
    {
        const auto invalidVersion = Generator::tryGenerate(
            QStringLiteral("payload"), Ant::QRCodeErrorLevel::M, version);
        QCOMPARE(static_cast<int>(invalidVersion.error), static_cast<int>(Error::InvalidVersion));
        QVERIFY(invalidVersion.matrix.isEmpty());
    }

    const auto invalidEmptyVersion = Generator::tryGenerate(
        QString(), Ant::QRCodeErrorLevel::M, 11);
    QCOMPARE(static_cast<int>(invalidEmptyVersion.error), static_cast<int>(Error::InvalidVersion));

    const auto oversizedPayload = Generator::tryGenerate(
        QString(4 * 1024 * 1024, QLatin1Char('A')), Ant::QRCodeErrorLevel::L);
    QCOMPARE(static_cast<int>(oversizedPayload.error), static_cast<int>(Error::DataTooLong));
    QVERIFY(oversizedPayload.matrix.isEmpty());
    QCOMPARE(oversizedPayload.capacityBytes,
             Generator::maximumDataBytes(Generator::MaximumSupportedVersion,
                                         Ant::QRCodeErrorLevel::L));

    AntQRCode qr;
    QVERIFY(qr.isEncodingValid());
    QVERIFY(qr.encodingError().isEmpty());

    QSignalSpy validSpy(&qr, &AntQRCode::encodingValidChanged);
    QSignalSpy errorSpy(&qr, &AntQRCode::encodingErrorChanged);
    QSignalSpy failureSpy(&qr, &AntQRCode::encodingFailed);
    QSignalSpy levelSpy(&qr, &AntQRCode::errorLevelChanged);

    const auto originalLevel = qr.errorLevel();
    qr.setErrorLevel(static_cast<Ant::QRCodeErrorLevel>(4));
    QCOMPARE(static_cast<int>(qr.errorLevel()), 4);
    QVERIFY(!qr.isEncodingValid());
    QVERIFY(!qr.encodingError().isEmpty());
    QVERIFY(qr.qrMatrix().isEmpty());
    QCOMPARE(levelSpy.count(), 1);
    QCOMPARE(validSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 1);
    QCOMPARE(failureSpy.count(), 1);

    qr.setErrorLevel(originalLevel);
    QVERIFY(qr.isEncodingValid());
    QVERIFY(qr.encodingError().isEmpty());
    QVERIFY(!qr.qrMatrix().isEmpty());
    QCOMPARE(levelSpy.count(), 2);
    QCOMPARE(validSpy.count(), 2);
    QCOMPARE(errorSpy.count(), 2);

    qr.setValue(QString(Generator::maximumDataBytes(
                            Generator::MaximumSupportedVersion, originalLevel) + 1,
                        QLatin1Char('A')));
    QVERIFY(!qr.isEncodingValid());
    QVERIFY(!qr.encodingError().isEmpty());
    QVERIFY(qr.qrMatrix().isEmpty());
    QCOMPARE(failureSpy.count(), 2);

    qr.setValue(QStringLiteral("recovered"));
    QVERIFY(qr.isEncodingValid());
    QVERIFY(qr.encodingError().isEmpty());
    QVERIFY(!qr.qrMatrix().isEmpty());

    qr.setValue(QString());
    QVERIFY(!qr.isEncodingValid());
    QVERIFY(qr.qrMatrix().isEmpty());
    QVERIFY(qr.encodingError().isEmpty());
    QCOMPARE(failureSpy.count(), 2);
}

void TestAntDataDisplayB::qrCodeHonorsByteModeCapacity()
{
    using Generator = Ant::AntQRGenerator;
    using Error = Generator::GenerationError;

    static const int expectedCapacities[10][4] = {
        {17, 14, 11, 7},
        {32, 26, 20, 14},
        {53, 42, 32, 24},
        {78, 62, 46, 34},
        {106, 84, 60, 44},
        {134, 106, 74, 58},
        {154, 122, 86, 64},
        {192, 152, 108, 84},
        {230, 180, 130, 98},
        {271, 213, 151, 119},
    };

    const Ant::QRCodeErrorLevel levels[] = {
        Ant::QRCodeErrorLevel::L,
        Ant::QRCodeErrorLevel::M,
        Ant::QRCodeErrorLevel::Q,
        Ant::QRCodeErrorLevel::H,
    };

    for (int version = Generator::MinimumSupportedVersion;
         version <= Generator::MaximumSupportedVersion; ++version)
    {
        for (int levelIndex = 0; levelIndex < 4; ++levelIndex)
        {
            const auto level = levels[levelIndex];
            const int capacity = expectedCapacities[version - 1][levelIndex];
            QCOMPARE(Generator::maximumDataBytes(version, level), capacity);

            const auto atCapacity = Generator::tryGenerate(
                QString(capacity, QLatin1Char('A')), level, version);
            QVERIFY2(atCapacity.succeeded(), "the documented byte-mode capacity must encode");
            QCOMPARE(atCapacity.version, version);
            QCOMPARE(atCapacity.capacityBytes, capacity);
            QCOMPARE(atCapacity.matrix.size(), 17 + version * 4);

            const auto overCapacity = Generator::tryGenerate(
                QString(capacity + 1, QLatin1Char('A')), level, version);
            QCOMPARE(static_cast<int>(overCapacity.error), static_cast<int>(Error::DataTooLong));
            QVERIFY(overCapacity.matrix.isEmpty());
            QCOMPARE(overCapacity.version, version);
            QCOMPARE(overCapacity.capacityBytes, capacity);
        }
    }

    const QString utf8AtCapacity = QString(14, QLatin1Char('A')) + QChar(0x4e2d);
    const QString utf8OverCapacity = QString(15, QLatin1Char('A')) + QChar(0x4e2d);
    QCOMPARE(utf8AtCapacity.size(), 15);
    QCOMPARE(utf8AtCapacity.toUtf8().size(), 17);
    QCOMPARE(utf8OverCapacity.size(), 16);
    QCOMPARE(utf8OverCapacity.toUtf8().size(), 18);

    const auto utf8Accepted = Generator::tryGenerate(
        utf8AtCapacity, Ant::QRCodeErrorLevel::L, 1);
    QVERIFY(utf8Accepted.succeeded());
    QCOMPARE(utf8Accepted.version, 1);

    const auto utf8Rejected = Generator::tryGenerate(
        utf8OverCapacity, Ant::QRCodeErrorLevel::L, 1);
    QCOMPARE(static_cast<int>(utf8Rejected.error), static_cast<int>(Error::DataTooLong));
    QVERIFY(utf8Rejected.matrix.isEmpty());

    for (int levelIndex = 0; levelIndex < 4; ++levelIndex)
    {
        const auto level = levels[levelIndex];
        const int maxCapacity = expectedCapacities[9][levelIndex];
        const auto automatic = Generator::tryGenerate(
            QString(maxCapacity, QLatin1Char('Z')), level);
        QVERIFY(automatic.succeeded());
        QCOMPARE(automatic.version, Generator::MaximumSupportedVersion);

        const auto automaticOverflow = Generator::tryGenerate(
            QString(maxCapacity + 1, QLatin1Char('Z')), level);
        QCOMPARE(static_cast<int>(automaticOverflow.error), static_cast<int>(Error::DataTooLong));
        QVERIFY(automaticOverflow.matrix.isEmpty());
        QCOMPARE(automaticOverflow.capacityBytes, maxCapacity);
    }
}

void TestAntDataDisplayB::watermarkCachesRenderedPixmap()
{
    AntWatermark watermark;
    watermark.resize(260, 180);
    watermark.setContent({QStringLiteral("Secret"), QStringLiteral("Draft")});
    watermark.show();
    QVERIFY(QTest::qWaitForWindowExposed(&watermark));

    watermark.grab();
    const int pixmapBuilds = watermark.property("antWatermarkPixmapBuildCount").toInt();
    const int pixmapHits = watermark.property("antWatermarkPixmapCacheHitCount").toInt();
    QVERIFY(pixmapBuilds > 0);

    watermark.grab();
    QCOMPARE(watermark.property("antWatermarkPixmapBuildCount").toInt(), pixmapBuilds);
    QVERIFY(watermark.property("antWatermarkPixmapCacheHitCount").toInt() > pixmapHits);

    const int buildsBeforeOffset = watermark.property("antWatermarkPixmapBuildCount").toInt();
    watermark.setOffset(QPoint(16, 12));
    QCOMPARE(watermark.property("antWatermarkLastUpdateMode").toString(), QStringLiteral("offset"));
    watermark.grab();
    QVERIFY(watermark.property("antWatermarkPixmapBuildCount").toInt() > buildsBeforeOffset);

    AntWatermarkFont font = watermark.watermarkFont();
    font.fontSize = 18;
    font.color = QColor("#1677ff");
    const int buildsBeforeFont = watermark.property("antWatermarkPixmapBuildCount").toInt();
    watermark.setWatermarkFont(font);
    QCOMPARE(watermark.property("antWatermarkLastUpdateMode").toString(), QStringLiteral("font"));
    watermark.grab();
    QVERIFY(watermark.property("antWatermarkPixmapBuildCount").toInt() > buildsBeforeFont);
}

void TestAntDataDisplayB::descriptionsUpdatesTextWithoutGridRebuildAndCachesSizeHint()
{
    AntDescriptions descriptions;
    descriptions.setTitle(QStringLiteral("User Info"));
    descriptions.setColumnCount(2);
    descriptions.setBordered(true);
    auto* nameItem = descriptions.addItem(QStringLiteral("Name"), QStringLiteral("Alice"));
    descriptions.addItem(QStringLiteral("Role"), QStringLiteral("Designer"));
    descriptions.resize(420, descriptions.sizeHint().height());
    descriptions.show();
    QVERIFY(QTest::qWaitForWindowExposed(&descriptions));

    const QSize firstHint = descriptions.sizeHint();
    QVERIFY(firstHint.width() > 0);
    QVERIFY(descriptions.property("antDescriptionsSizeHintBuildCount").toInt() > 0);
    const int cacheHitsBefore = descriptions.property("antDescriptionsSizeHintCacheHitCount").toInt();
    QCOMPARE(descriptions.sizeHint(), firstHint);
    QVERIFY(descriptions.property("antDescriptionsSizeHintCacheHitCount").toInt() > cacheHitsBefore);

    const int rebuildsBeforeText = descriptions.property("antDescriptionsGridRebuildCount").toInt();
    const int textUpdatesBefore = descriptions.property("antDescriptionsItemTextUpdateCount").toInt();
    nameItem->setContent(QStringLiteral("Alice Chen"));
    QCOMPARE(descriptions.property("antDescriptionsGridRebuildCount").toInt(), rebuildsBeforeText);
    QVERIFY(descriptions.property("antDescriptionsItemTextUpdateCount").toInt() > textUpdatesBefore);

    const int labelUpdatesBefore = descriptions.property("antDescriptionsItemTextUpdateCount").toInt();
    nameItem->setLabel(QStringLiteral("Full name"));
    QCOMPARE(descriptions.property("antDescriptionsGridRebuildCount").toInt(), rebuildsBeforeText);
    QVERIFY(descriptions.property("antDescriptionsItemTextUpdateCount").toInt() > labelUpdatesBefore);

    const int rebuildsBeforeHeader = descriptions.property("antDescriptionsGridRebuildCount").toInt();
    descriptions.setTitle(QStringLiteral("Profile"));
    QCOMPARE(descriptions.property("antDescriptionsGridRebuildCount").toInt(), rebuildsBeforeHeader);

    const int rebuildsBeforeSpan = descriptions.property("antDescriptionsGridRebuildCount").toInt();
    nameItem->setSpan(2);
    QVERIFY(descriptions.property("antDescriptionsGridRebuildCount").toInt() > rebuildsBeforeSpan);
}

void TestAntDataDisplayB::listSelectionHighlightUsesBalancedInset()
{
    AntListWidget list;
    list.setBordered(true);
    list.addItems({QStringLiteral("Alpha"), QStringLiteral("Beta"), QStringLiteral("Gamma")});
    list.setCurrentRow(1);
    list.resize(260, list.sizeHint().height());
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));

    QImage image(list.size(), QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        list.render(&painter, QPoint(), QRegion(), QWidget::DrawChildren);
    }

    const QRect rowRect = list.visualItemRect(list.item(1));
    const QColor selectedColor = antTheme->tokens().colorPrimaryBg;
    auto nearColor = [](const QColor& actual, const QColor& expected) {
        return qAbs(actual.red() - expected.red()) <= 18 &&
               qAbs(actual.green() - expected.green()) <= 18 &&
               qAbs(actual.blue() - expected.blue()) <= 18;
    };

    const QColor leftInset = image.pixelColor(rowRect.left() + 1, rowRect.center().y());
    const QColor rightInset = image.pixelColor(rowRect.right() - 1, rowRect.center().y());
    const QColor topInset = image.pixelColor(rowRect.center().x(), rowRect.top() + 1);
    const QColor bottomInset = image.pixelColor(rowRect.center().x(), rowRect.bottom() - 1);
    const QColor leftFill = image.pixelColor(rowRect.left() + 3, rowRect.center().y());
    const QColor rightFill = image.pixelColor(rowRect.right() - 3, rowRect.center().y());
    const QColor topFill = image.pixelColor(rowRect.center().x(), rowRect.top() + 3);
    const QColor bottomFill = image.pixelColor(rowRect.center().x(), rowRect.bottom() - 3);

    QVERIFY2(!nearColor(leftInset, selectedColor), "selected list row should leave the same left inset as the vertical inset");
    QVERIFY2(!nearColor(rightInset, selectedColor), "selected list row should leave the same right inset as the vertical inset");
    QVERIFY2(!nearColor(topInset, selectedColor), "selected list row should keep its top inset");
    QVERIFY2(!nearColor(bottomInset, selectedColor), "selected list row should keep its bottom inset");
    QVERIFY2(nearColor(leftFill, selectedColor), "selected list row should fill immediately inside the left inset");
    QVERIFY2(nearColor(rightFill, selectedColor), "selected list row should fill immediately inside the right inset");
    QVERIFY2(nearColor(topFill, selectedColor), "selected list row should fill immediately inside the top inset");
    QVERIFY2(nearColor(bottomFill, selectedColor), "selected list row should fill immediately inside the bottom inset");
}

void TestAntDataDisplayB::tableCompoundFiltersAndPopup()
{
    AntTable table;
    AntTableColumn id{QStringLiteral("ID"), QStringLiteral("id"), QStringLiteral("id"), 96};
    id.sorter = true;
    AntTableColumn city{QStringLiteral("City"), QStringLiteral("city"), QStringLiteral("location"), 120};
    city.sorter = true;
    city.filters = QStringList{QStringLiteral("London"), QStringLiteral("Tokyo"), QStringLiteral("Berlin")};
    AntTableColumn team{QStringLiteral("Team"), QStringLiteral("team"), QString(), 140};
    team.filters = QStringList{QStringLiteral("A"), QStringLiteral("B")};
    table.setColumns({id, city, team});
    table.setPageSize(2);
    table.setRowSelection(Ant::TableSelectionMode::Checkbox);
    table.setRowKey(id.dataIndex);
    for (int i = 0; i < 6; ++i)
        table.addRow({{{id.dataIndex, i}, {city.dataIndex, city.filters.at(i % 3)},
                       {team.dataIndex, team.filters.at(i % 2)}}});
    table.resize(520, 240);
    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));
    table.setCurrentPage(3);
    table.setSelectedRowKeys({QStringLiteral("5")});
    table.setSortOrder(id.key, Ant::TableSortOrder::Descending);
    QSignalSpy filters(&table, &AntTable::filtersChanged);
    table.setColumnFilter(city.key, {city.filters.at(1), city.filters.at(0), city.filters.at(1)});
    QCOMPARE(table.currentPage(), 1);
    QCOMPARE(table.rowCount(), 4);
    QCOMPARE(table.sourceRowCount(), 6);
    QCOMPARE(table.cellData(0, id.dataIndex).toInt(), 4);
    table.setColumnFilter(team.dataIndex, {team.filters.first()});
    QCOMPARE(table.rowCount(), 2);
    QCOMPARE(table.cellData(1, id.dataIndex).toInt(), 0);
    QCOMPARE(table.selectedRowKeys(), QStringList{QStringLiteral("5")});
    table.setData(0, team.dataIndex, team.filters.last());
    QCOMPARE(table.rowCount(), 1);
    table.clearFilters();
    QCOMPARE(filters.count(), 3);
    QCOMPARE(table.rowCount(), 6);
    QCOMPARE(table.currentRowIndex(), 0);
    QVERIFY(table.rowAt(0).selected);

    const QRect cityCell = table.cellRect(0, 1);
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, QPoint(cityCell.right() - 8, 20));
    auto* popup = table.findChild<QWidget*>(QStringLiteral("AntTableFilterPopup"));
    QVERIFY(popup);
    QTRY_VERIFY(popup->isVisible());
    QCOMPARE(table.currentSortColumn(), id.key);
    const auto options = popup->findChildren<AntCheckBox*>();
    QCOMPARE(options.size(), 3);
    QTest::mouseClick(options.first(), Qt::LeftButton, Qt::NoModifier, QPoint(8, options.first()->height() / 2));
    auto* apply = popup->findChild<AntButton*>(QStringLiteral("AntTableFilterApply"));
    QVERIFY(apply);
    QTest::mouseClick(apply, Qt::LeftButton);
    QCOMPARE(table.columnFilter(city.key), QStringList{city.filters.first()});
    QCOMPARE(table.rowCount(), 2);
    QCOMPARE(table.cellData(0, id.dataIndex).toInt(), 3);
    table.removeColumn(city.key);
    QCOMPARE(table.rowCount(), 6);
    QVERIFY(table.columnFilter(city.key).isEmpty());
}

void TestAntDataDisplayB::tablePinnedColumnsAndDetailHitTesting()
{
    AntTable table;
    table.setSize(Ant::Size::Middle);
    AntTableColumn name{QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 100};
    name.fixed = true;
    table.setColumns({name, {QStringLiteral("Age"), QStringLiteral("age"), QStringLiteral("age"), 180},
                      {QStringLiteral("City"), QStringLiteral("city"), QStringLiteral("city"), 200}});
    table.setRowSelection(Ant::TableSelectionMode::Checkbox);
    table.setPageSize(4);
    for (int i = 0; i < 6; ++i)
    {
        AntTableRow row;
        row.data.insert(name.dataIndex, QString::number(i));
        row.disabled = i == 2;
        row.expandedText = QStringLiteral("Details %1").arg(i);
        table.addRow(row);
    }
    table.resize(360, 260);
    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));
    const QRect pinned = table.cellRect(0, 0);
    QCOMPARE(pinned.height(), 47);
    table.setScrollX(3000);
    QVERIFY(table.scrollX() > 0);
    QCOMPARE(table.cellRect(0, 0), pinned);
    QCOMPARE(table.cellRect(0, 2).right(), table.width() - 1);
    QVERIFY(table.cellRect(0, 2).left() > pinned.right());
    QSignalSpy clicked(&table, &AntTable::rowClicked);
    QSignalSpy expanded(&table, &AntTable::rowExpanded);
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, QPoint(pinned.left() - 16, pinned.center().y()));
    QCOMPARE(expanded.count(), 1);
    QVERIFY(table.isRowExpanded(0));
    QCOMPARE(table.cellRect(1, 0).top(), pinned.top() + 2 * pinned.height());
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, pinned.center() + QPoint(0, pinned.height()));
    QCOMPARE(clicked.count(), 0);
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, table.cellRect(1, 2).center());
    QCOMPARE(clicked.count(), 1);
    QCOMPARE(table.currentColumnIndex(), 2);
    QCOMPARE(table.currentRowIndex(), 1);
    QTest::keyClick(&table, Qt::Key_Down);
    QCOMPARE(table.currentRowIndex(), 3);
    QVERIFY(table.scrollY() > 0);
    QTest::keyClick(&table, Qt::Key_Space);
    QCOMPARE(table.selectedRowKeys(), QStringList{QStringLiteral("3")});
    QTest::keyClick(&table, Qt::Key_Return);
    QVERIFY(table.isRowExpanded(3));
    QTest::keyClick(&table, Qt::Key_Left);
    QCOMPARE(table.currentColumnIndex(), 1);
    QVERIFY(!table.cellRect(3, 1).isEmpty());
    QTest::keyClick(&table, Qt::Key_End);
    QCOMPARE(table.currentPage(), 2);
    QCOMPARE(table.currentRowIndex(), 5);
    table.setLoading(true);
    QTest::keyClick(&table, Qt::Key_Home);
    QCOMPARE(table.currentRowIndex(), 5);
    table.setLoading(false);
    table.resize(600, 300);
    QTRY_COMPARE(table.scrollX(), 0);
}

void TestAntDataDisplayB::tableVisibleCellWidgets()
{
    ThemeModeRestorerForDataDisplayBTest theme;
    AntTable table;
    table.setSize(Ant::Size::Middle);
    int clicked = -1;
    int created = 0;
    AntTableColumn id{QStringLiteral("ID"), QStringLiteral("id"), QStringLiteral("id"), 100};
    id.strong = true;
    id.stretch = 1;
    AntTableColumn action{QStringLiteral("Action"), QStringLiteral("label"), QStringLiteral("action"), 100};
    action.stretch = 1;
    action.cellWidgetFactory = [&](QWidget* parent, int index, const AntTableRow& row) {
        ++created;
        auto* button = new AntButton(row.data.value(action.dataIndex).toString(), parent);
        connect(button, &AntButton::clicked, &table, [&, index]() { clicked = index; });
        return button;
    };
    table.setColumns({id, action});
    table.setPageSize(100);
    table.setRowHeight(69);
    table.setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    QVector<AntTableRow> rows(100);
    for (int i = 0; i < rows.size(); ++i)
    {
        rows[i].data[id.dataIndex] = i;
        rows[i].data[action.dataIndex] = QString::number(i);
    }
    rows[2].disabled = true;
    table.setRows(rows);
    QCOMPARE(created, 0);
    table.resize(416, 254);
    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));
    QTRY_VERIFY(table.cellWidget(0, 1));
    QCOMPARE(created, 3);
    QCOMPARE(table.cellRect(0, 0), QRect(0, 47, 200, 69));
    QVERIFY(!table.cellWidget(2, 1)->isEnabled());
    QVERIFY(!table.cellWidget(3, 1));
    QTest::mouseClick(table.cellWidget(1, 1), Qt::LeftButton);
    QCOMPARE(clicked, 1);

    auto* bar = table.findChild<QScrollBar*>();
    for (auto* value : table.findChildren<QScrollBar*>())
        if (value->orientation() == Qt::Vertical)
            bar = value;
    QVERIFY(bar && bar->isVisible());
    bar->setValue(36);
    QTRY_VERIFY(table.cellWidget(3, 1));
    QCOMPARE(created, 4);
    QCOMPARE(table.scrollY(), 36);
    QVERIFY(!table.cellWidget(0, 1)->mask().isEmpty());
    QCOMPARE(table.cellWidget(0, 1)->mask().boundingRect().top(), 36);

    QTest::keyClick(&table, Qt::Key_End);
    QTRY_VERIFY(table.cellWidget(99, 1));
    QVERIFY(!table.cellWidget(0, 1));
    QCOMPARE(bar->value(), bar->maximum());
    QTest::keyClick(table.cellWidget(99, 1), Qt::Key_Space);
    QCOMPARE(clicked, 99);
    table.setSortOrder(id.key, Ant::TableSortOrder::Descending);
    QTRY_VERIFY(table.cellWidget(0, 1));
    QCOMPARE(qobject_cast<AntButton*>(table.cellWidget(0, 1))->text(), QStringLiteral("99"));
    table.setData(0, action.dataIndex, QStringLiteral("edited"));
    QTRY_VERIFY(table.cellWidget(0, 1));
    QCOMPARE(qobject_cast<AntButton*>(table.cellWidget(0, 1))->text(), QStringLiteral("edited"));
    antTheme->setThemeMode(theme.alternateMode());
    QTRY_VERIFY(table.cellWidget(0, 1)->isVisible());
    table.setLoading(true);
    QVERIFY(!table.cellWidget(0, 1));
    table.setLoading(false);
    QTRY_VERIFY(table.cellWidget(0, 1));
    action.hidden = true;
    table.setColumns({id, action});
    QVERIFY(!table.cellWidget(0, 1));
    table.clearRows();
    QVERIFY(!bar->isVisible());
}

void TestAntDataDisplayB::tableCellFactoryCanReplaceRows()
{
    AntTable table;
    AntTableColumn column{QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name")};
    column.cellWidgetFactory = [&](QWidget* parent, int, const AntTableRow& row) {
        if (row.data.isEmpty())
            table.setRows({{{{column.dataIndex, QStringLiteral("replacement")}}}});
        return new AntButton(row.data.value(column.dataIndex).toString(), parent);
    };
    table.setColumns({column});
    table.addRow({});
    table.show();
    QTRY_VERIFY(table.cellWidget(0, 0));
    QCOMPARE(qobject_cast<AntButton*>(table.cellWidget(0, 0))->text(), QStringLiteral("replacement"));
}

void TestAntDataDisplayB::treeKeyboardNavigationAndScroll()
{
    AntTree tree;
    tree.setCheckable(true);
    AntTreeNode root;
    root.key = root.title = QStringLiteral("root");
    for (int i = 0; i < 12; ++i)
    {
        AntTreeNode child;
        child.title = child.key = QString::number(i);
        child.isLeaf = true;
        child.disabled = i == 1;
        root.children.append(child);
    }
    tree.setTreeData({root});
    tree.resize(240, 84);
    tree.show();
    QVERIFY(QTest::qWaitForWindowExposed(&tree));
    QTest::keyClick(&tree, Qt::Key_Down);
    QCOMPARE(tree.currentNodeKey(), root.key);
    QTest::keyClick(&tree, Qt::Key_Right);
    QCOMPARE(tree.expandedKeys(), QStringList{root.key});
    QTest::keyClick(&tree, Qt::Key_Right);
    QCOMPARE(tree.currentNodeKey(), QStringLiteral("0"));
    QTest::keyClick(&tree, Qt::Key_Down);
    QCOMPARE(tree.currentNodeKey(), QStringLiteral("2"));
    QTest::keyClick(&tree, Qt::Key_Space);
    QCOMPARE(tree.checkedKeys(), QStringList{QStringLiteral("2")});
    QCOMPARE(tree.halfCheckedKeys(), QStringList{root.key});
    QTest::keyClick(&tree, Qt::Key_End);
    QTest::keyClick(&tree, Qt::Key_Return);
    QCOMPARE(tree.selectedKeys(), QStringList{QStringLiteral("11")});
    QTest::mouseClick(&tree, Qt::LeftButton, Qt::NoModifier, QPoint(100, 70));
    QCOMPARE(tree.currentNodeKey(), QStringLiteral("11"));
    QTest::keyClick(&tree, Qt::Key_Left);
    QCOMPARE(tree.currentNodeKey(), root.key);
    QTest::keyClick(&tree, Qt::Key_Left);
    QVERIFY(tree.expandedKeys().isEmpty());
    tree.removeNode(root.key);
    QVERIFY(tree.currentNodeKey().isEmpty());
    QVERIFY(tree.selectedKeys().isEmpty());
}

void TestAntDataDisplayB::tableSortHandlesMixedAndMissingValues()
{
    AntTable table;
    const auto field = QStringLiteral("value");
    const auto id = QStringLiteral("id");
    table.setColumns({{field, field, field}});
    const QVariantList mixed{QVariant(), 10, QStringLiteral("2"), 2, QStringLiteral("end")};
    for (int i = 0; i < mixed.size(); ++i)
        table.addRow({{{field, mixed.at(i)}, {id, i}}});
    const auto order = [&table, id]() {
        QList<int> ids;
        for (int i = 0; i < table.rowCount(); ++i)
            ids.append(table.cellData(i, id).toInt());
        return ids;
    };
    table.setSortOrder(field, Ant::TableSortOrder::Ascending);
    QCOMPARE(order(), QList<int>({2, 3, 1, 4, 0}));
    table.setSortOrder(field, Ant::TableSortOrder::Descending);
    QCOMPARE(order(), QList<int>({4, 1, 2, 3, 0}));
    table.setSortOrder(field, Ant::TableSortOrder::None);
    QCOMPARE(order(), QList<int>({0, 1, 2, 3, 4}));
}

void TestAntDataDisplayB::tableModelChangesDuringActivation()
{
    AntTableColumn name{QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 120};
    name.filters = QStringList{QStringLiteral("A"), QStringLiteral("B")};
    AntTable table;
    table.setColumns({name});
    table.setPageSize(1);
    table.setRows({{{{name.dataIndex, QStringLiteral("A")}}}, {{{name.dataIndex, QStringLiteral("B")}}}});
    table.setColumnFilter(name.key, name.filters);
    table.setCurrentPage(2);
    table.setSelectedRowKeys({QStringLiteral("B")});
    const auto reset = connect(&table, &AntTable::pageChanged, &table, &AntTable::clearRows);
    table.setData(1, name.dataIndex, QStringLiteral("C"));
    QCOMPARE(table.sourceRowCount(), 0);
    disconnect(reset);

    table.clearFilters();
    table.setPageSize(5);
    table.setRows({{{{name.dataIndex, QStringLiteral("A")}}}, {{{name.dataIndex, QStringLiteral("B")}}}});
    table.resize(380, 245);
    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));
    connect(&table, &AntTable::currentCellChanged, &table, [&table, name]() {
        table.setSortOrder(name.key, Ant::TableSortOrder::Descending);
    });
    QSignalSpy clicked(&table, &AntTable::rowClicked);
    QTest::mouseClick(&table, Qt::LeftButton, Qt::NoModifier, table.cellRect(0, 0).center());
    QCOMPARE(table.cellData(0, name.dataIndex).toString(), QStringLiteral("B"));
    QVERIFY(!table.rowAt(0).selected);
    QCOMPARE(clicked.count(), 0);

    QPointer<AntTable> transient = new AntTable;
    transient->setColumns({name});
    transient->setRows(table.rows());
    connect(transient, &AntTable::currentCellChanged, transient, [transient]() { delete transient.data(); });
    transient->setCurrentCell(0, 0);
    QVERIFY(transient.isNull());
}

void TestAntDataDisplayB::tableEmptyFilterAndDisabledKeyboard()
{
    AntTableColumn name{QStringLiteral("Name"), QStringLiteral("name"), QStringLiteral("name"), 180};
    name.filters = QStringList{QStringLiteral("A"), QStringLiteral("B")};
    AntTable table;
    table.setColumns({name});
    AntTableRow row;
    row.disabled = true;
    row.expandedText = QStringLiteral("Details");
    row.data.insert(name.dataIndex, name.filters.first());
    table.setRows({row});
    table.resize(380, 220);
    table.show();
    QVERIFY(QTest::qWaitForWindowExposed(&table));
    table.setSelectedRowKeys({name.filters.first()});
    QTest::keyClick(&table, Qt::Key_Return);
    QVERIFY(!table.isRowExpanded(0));
    table.setColumnFilter(name.key, {name.filters.last()});
    QCOMPARE(table.rowCount(), 0);
    QTest::keyClick(&table, Qt::Key_Down, Qt::AltModifier);
    auto* popup = table.findChild<QWidget*>(QStringLiteral("AntTableFilterPopup"));
    QVERIFY(popup);
    QTRY_VERIFY(popup->isVisible());
    auto* reset = popup->findChild<AntButton*>(QStringLiteral("AntTableFilterReset"));
    auto* apply = popup->findChild<AntButton*>(QStringLiteral("AntTableFilterApply"));
    QVERIFY(reset && apply);
    QTest::mouseClick(reset, Qt::LeftButton);
    QTest::mouseClick(apply, Qt::LeftButton);
    QCOMPARE(table.rowCount(), 1);
    QVERIFY(table.rowAt(0).selected);
}

void TestAntDataDisplayB::treeRecomputesChecksAfterInsertionAndRemoval()
{
    AntTree tree;
    tree.setCheckable(true);
    AntTreeNode root;
    root.key = QStringLiteral("root");
    AntTreeNode child;
    child.key = QStringLiteral("A");
    root.children.append(child);
    tree.setTreeData({root});
    tree.setCheckedKeys({child.key});
    QVERIFY(tree.checkedKeys().contains(root.key));
    child.key = QStringLiteral("B");
    tree.addNode(root.key, child);
    QCOMPARE(tree.halfCheckedKeys(), QStringList{root.key});
    child.disabled = true;
    child.key = QStringLiteral("C");
    tree.addNode(root.key, child);
    tree.removeNode(QStringLiteral("A"));
    tree.removeNode(QStringLiteral("B"));
    QVERIFY(tree.halfCheckedKeys().isEmpty());
    QVERIFY(tree.checkedKeys().isEmpty());
}

QTEST_MAIN(TestAntDataDisplayB)
#include "TestAntDataDisplayB.moc"
