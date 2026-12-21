#include <QSignalSpy>
#include <QTest>
#include <QComboBox>
#include <QCoreApplication>
#include <QFrame>
#include <QFocusFrame>
#include <QEnterEvent>
#include "core/AntTheme.h"
#include <QLineEdit>
#include <QInputMethodEvent>
#include <QScrollBar>
#include <QScreen>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "widgets/AntSelect.h"

class TestAntSelect : public QObject
{
    Q_OBJECT
private slots:
    void propertiesAndSignals();
    void compactCalendarLabelsFit();
    void defaultsToFirstOptionWhenPopulated();
    void layoutKeepsSelectControlHeight();
    void popupReusesRowsAndScopesUpdates();
    void maxCountLimitsMultipleAndTags();
    void popupFitsAvailableScreen();
    void popupWidthsAndFooterOwnership();
    void inlineSearchPrefersValuePrefix();
    void popupScrollsAndReusesVisibleRows();
    void keyboardOnlyChoosesFilteredOptions();
    void inlineSearchCompositionAndTab();
    void inlineSearchTagsAndOutsideClick();
    void popupGeometryAndFocus();
    void darkFieldColors();
    void keyboardOpeningAndTab();
    void tagRemovalAndWrapping();
    void responsiveTagsAndPrefix();
};

void TestAntSelect::compactCalendarLabelsFit()
{
    AntSelect select;
    select.setSize(Ant::Size::Small);
    select.addItems({QStringLiteral("2026"), QStringLiteral("Dec")});
    // Compare the label area to a wide control without relying on platform fonts.
    for (int i = 0; i < 2; ++i)
    {
        select.setCurrentIndex(i);
        const int width = i == 0 ? 80 : 70;
        select.resize(160, select.sizeHint().height());
        const QRect labelArea(6, 2, width - 30, select.height() - 4);
        const QImage expected = select.grab(labelArea).toImage();
        select.resize(width, select.height());
        QCOMPARE(select.grab(labelArea).toImage(), expected);
    }
}

void TestAntSelect::responsiveTagsAndPrefix()
{
    AntSelect select;
    select.setSelectMode(Ant::SelectMode::Multiple);
    select.addItems({"Apple", "Banana", "Cherry", "Watermelon"});
    select.setSelectedIndices({0, 1, 2, 3});
    const int single = select.heightForWidth(600);
    QVERIFY(select.heightForWidth(180) > single);
    select.setResponsiveTagCount(true);
    QCOMPARE(select.heightForWidth(180), single);
    select.setPrefixIconName("CalendarOutlined");
    QCOMPARE(select.heightForWidth(180), single);
    QCOMPARE(select.selectedIndices().size(), 4);
    select.setSelectMode(Ant::SelectMode::Single);
    select.setEditable(true);
    select.show();
    auto* editor = select.findChild<QLineEdit*>();
    QVERIFY(editor);
    const int x = editor->x();
    select.setPrefixIconName({});
    QVERIFY(editor->x() < x);
}

void TestAntSelect::propertiesAndSignals()
{
    auto* sel = new AntSelect;
    QCOMPARE(sel->selectMode(), Ant::SelectMode::Single);
    QCOMPARE(sel->currentIndex(), -1);
    QCOMPARE(sel->isEditable(), false);
    QCOMPARE(sel->isLoading(), false);
    QCOMPARE(sel->count(), 0);
    QCOMPARE(sel->maxTagCount(), 0);
    QCOMPARE(sel->selectSize(), Ant::Size::Middle);
    QCOMPARE(sel->status(), Ant::Status::Normal);
    QCOMPARE(sel->variant(), Ant::Variant::Outlined);

    // Options
    sel->addOption("Apple", "apple");
    sel->addOption("Banana", "banana");
    sel->addOption("Cherry", "cherry");
    QCOMPARE(sel->count(), 3);

    // Single mode
    QSignalSpy indexSpy(sel, &AntSelect::currentIndexChanged);
    sel->setCurrentIndex(1);
    QCOMPARE(sel->currentIndex(), 1);
    QCOMPARE(sel->currentText(), "Banana");
    QCOMPARE(sel->currentValue().toString(), "banana");
    QCOMPARE(indexSpy.count(), 1);

    // Canonical value API mirrors currentValue and emits its own signal.
    QCOMPARE(sel->value().toString(), "banana");
    QSignalSpy valueSpy(sel, &AntSelect::valueChanged);
    sel->setValue("cherry");
    QCOMPARE(sel->value().toString(), "cherry");
    QCOMPARE(sel->currentValue().toString(), "cherry");
    QCOMPARE(sel->currentIndex(), 2);
    QCOMPARE(valueSpy.count(), 1);
    sel->setValue("cherry");
    QCOMPARE(valueSpy.count(), 1);
    sel->setCurrentIndex(1);

    // Multiple mode
    QSignalSpy modeSpy(sel, &AntSelect::selectModeChanged);
    sel->setSelectMode(Ant::SelectMode::Multiple);
    QCOMPARE(sel->selectMode(), Ant::SelectMode::Multiple);
    QCOMPARE(modeSpy.count(), 1);

    // Clear any prior selection from single mode before testing multi-select
    sel->clearSelection();
    sel->addSelectedIndex(0);
    sel->addSelectedIndex(2);
    QCOMPARE(sel->selectedIndices(), QList<int>({0, 2}));
    QCOMPARE(sel->selectedTexts(), QStringList({"Apple", "Cherry"}));

    sel->removeSelectedIndex(0);
    QCOMPARE(sel->selectedIndices(), QList<int>({2}));

    sel->clearSelection();
    QCOMPARE(sel->selectedIndices().isEmpty(), true);

    // Tags mode
    sel->setSelectMode(Ant::SelectMode::Tags);
    QCOMPARE(sel->selectMode(), Ant::SelectMode::Tags);

    // maxTagCount
    QSignalSpy maxTagSpy(sel, &AntSelect::maxTagCountChanged);
    sel->setMaxTagCount(3);
    QCOMPARE(sel->maxTagCount(), 3);
    QCOMPARE(maxTagSpy.count(), 1);

    // Other properties
    QSignalSpy sizeSpy(sel, &AntSelect::selectSizeChanged);
    sel->setSelectSize(Ant::Size::Large);
    QCOMPARE(sel->selectSize(), Ant::Size::Large);
    QCOMPARE(sizeSpy.count(), 1);

    QSignalSpy statusSpy(sel, &AntSelect::statusChanged);
    sel->setStatus(Ant::Status::Error);
    QCOMPARE(sel->status(), Ant::Status::Error);
    QCOMPARE(statusSpy.count(), 1);

    QSignalSpy variantSpy(sel, &AntSelect::variantChanged);
    sel->setVariant(Ant::Variant::Filled);
    QCOMPARE(sel->variant(), Ant::Variant::Filled);
    QCOMPARE(variantSpy.count(), 1);

    // Option inspection
    AntSelectOption opt0 = sel->optionAt(0);
    QCOMPARE(opt0.label, "Apple");

    sel->clearOptions();
    QCOMPARE(sel->count(), 0);

    // QComboBox-style compatibility helpers
    auto* combo = new AntSelect;
    combo->addItem(QStringLiteral("One"), 1);
    combo->addItems({QStringLiteral("Two"), QStringLiteral("Three")});
    combo->insertItem(1, QStringLiteral("Inserted"), 99);
    QCOMPARE(combo->count(), 4);
    QCOMPARE(combo->itemText(1), QStringLiteral("Inserted"));
    QCOMPARE(combo->itemData(1).toInt(), 99);
    QCOMPARE(combo->findText(QStringLiteral("Two")), 2);
    QCOMPARE(combo->findData(99), 1);
    QCOMPARE(combo->optionData(1).toInt(), 99);

    combo->setOptionText(1, QStringLiteral("Option Renamed"));
    QCOMPARE(combo->itemText(1), QStringLiteral("Option Renamed"));
    combo->setItemText(1, QStringLiteral("Renamed"));
    combo->setItemData(1, 100);
    QCOMPARE(combo->itemText(1), QStringLiteral("Renamed"));
    QCOMPARE(combo->itemData(1).toInt(), 100);
    QCOMPARE(combo->optionData(1).toInt(), 100);

    combo->setCurrentValue(100);
    QCOMPARE(combo->currentIndex(), 1);
    QCOMPARE(combo->currentValue().toInt(), 100);
    combo->setCurrentValue(QStringLiteral("missing"));
    QCOMPARE(combo->currentIndex(), -1);
    QVERIFY(!combo->currentValue().isValid());

    QSignalSpy comboIndexSpy(combo, &AntSelect::currentIndexChanged);
    combo->setCurrentText(QStringLiteral("Three"));
    QCOMPARE(combo->currentIndex(), 3);
    QCOMPARE(combo->currentData().toString(), QStringLiteral("Three"));
    QCOMPARE(comboIndexSpy.count(), 1);

    combo->removeOption(3);
    QCOMPARE(combo->count(), 3);
    QCOMPARE(combo->findText(QStringLiteral("Three")), -1);

    combo->clear();
    QCOMPARE(combo->count(), 0);

    auto* activatedSelect = new AntSelect;
    activatedSelect->addItems({QStringLiteral("Alpha"), QStringLiteral("Beta")});
    QSignalSpy activatedSpy(activatedSelect, &AntSelect::activated);
    QSignalSpy textActivatedSpy(activatedSelect, &AntSelect::textActivated);
    QSignalSpy highlightedSpy(activatedSelect, &AntSelect::highlighted);
    QSignalSpy textHighlightedSpy(activatedSelect, &AntSelect::textHighlighted);
    activatedSelect->setOpen(true);
    QTest::keyClick(activatedSelect, Qt::Key_Down);
    QVERIFY(highlightedSpy.count() >= 1);
    QVERIFY(textHighlightedSpy.count() >= 1);
    QTest::keyClick(activatedSelect, Qt::Key_Return);
    QCOMPARE(activatedSpy.count(), 1);
    QCOMPARE(textActivatedSpy.count(), 1);
    QCOMPARE(activatedSpy.takeFirst().at(0).toInt(), activatedSelect->currentIndex());
    QCOMPARE(textActivatedSpy.takeFirst().at(0).toString(), activatedSelect->currentText());

    // sizeHint
    QSize hint = sel->sizeHint();
    QVERIFY(hint.width() > 0);
    QVERIFY(hint.height() > 0);
}

void TestAntSelect::defaultsToFirstOptionWhenPopulated()
{
    AntSelect added;
    QSignalSpy addedIndexSpy(&added, &AntSelect::currentIndexChanged);
    QSignalSpy addedTextSpy(&added, &AntSelect::currentTextChanged);
    QSignalSpy addedValueSpy(&added, &AntSelect::currentValueChanged);

    added.addOption(QStringLiteral("First"), QStringLiteral("first"));
    QCOMPARE(added.currentIndex(), 0);
    QCOMPARE(added.currentText(), QStringLiteral("First"));
    QCOMPARE(added.currentValue().toString(), QStringLiteral("first"));
    QCOMPARE(addedIndexSpy.count(), 1);
    QCOMPARE(addedTextSpy.count(), 1);
    QCOMPARE(addedValueSpy.count(), 1);

    added.addOption(QStringLiteral("Second"), QStringLiteral("second"));
    QCOMPARE(added.currentIndex(), 0);
    QCOMPARE(addedIndexSpy.count(), 1);

    AntSelect inserted;
    inserted.insertItem(0, QStringLiteral("Inserted"), QStringLiteral("inserted"));
    QCOMPARE(inserted.currentIndex(), 0);
    QCOMPARE(inserted.currentText(), QStringLiteral("Inserted"));
    QCOMPARE(inserted.currentValue().toString(), QStringLiteral("inserted"));
}

void TestAntSelect::layoutKeepsSelectControlHeight()
{
    QWidget host;
    auto* layout = new QVBoxLayout(&host);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* select = new AntSelect;
    select->addItems({QStringLiteral("Alpha"), QStringLiteral("Beta")});
    layout->addWidget(select, 1);

    host.resize(260, 180);
    host.show();
    QCoreApplication::processEvents();

    QComboBox nativeComboBox;
    QCOMPARE(select->sizePolicy().horizontalPolicy(), nativeComboBox.sizePolicy().horizontalPolicy());
    QCOMPARE(select->sizePolicy().verticalPolicy(), QSizePolicy::Fixed);
    QCOMPARE(select->height(), select->sizeHint().height());
    QCOMPARE(select->width(), host.width());
}

void TestAntSelect::popupReusesRowsAndScopesUpdates()
{
    AntSelect select;
    select.addItems({QStringLiteral("Alpha"),
                     QStringLiteral("Beta"),
                     QStringLiteral("Gamma"),
                     QStringLiteral("Delta")});
    select.resize(select.sizeHint());
    select.setOpen(true);
    QCoreApplication::processEvents();

    const int rowCreatesAfterOpen = select.property("antSelectPopupRowCreateCount").toInt();
    QVERIFY(rowCreatesAfterOpen >= 4);
    QVERIFY(select.property("antSelectPopupGeometryApplyCount").toInt() >= 1);
    QVERIFY(select.property("antSelectPopupGeometrySkipCount").toInt() >= 1);

    const int metricsBefore = select.property("antSelectMetricsResolveCount").toInt();
    const int sizeHintsBefore = select.property("antSelectSizeHintResolveCount").toInt();
    select.sizeHint();
    select.minimumSizeHint();
    select.sizeHint();
    QCOMPARE(select.property("antSelectMetricsResolveCount").toInt(), metricsBefore);
    QCOMPARE(select.property("antSelectSizeHintResolveCount").toInt(), sizeHintsBefore);

    const int rowUpdatesBeforeSelection = select.property("antSelectPopupRowUpdateCount").toInt();
    select.setCurrentIndex(2);
    QVERIFY(select.property("antSelectPopupRowUpdateCount").toInt() > rowUpdatesBeforeSelection);
    QCOMPARE(select.property("antSelectPopupRowCreateCount").toInt(), rowCreatesAfterOpen);

    const int rowUpdatesBeforeHighlight = select.property("antSelectPopupRowUpdateCount").toInt();
    QTest::keyClick(&select, Qt::Key_Down);
    QVERIFY(select.property("antSelectPopupRowUpdateCount").toInt() > rowUpdatesBeforeHighlight);

    const int rebuildsBeforeFilter = select.property("antSelectPopupRebuildCount").toInt();
    select.setEditable(true);
    auto* edit = select.findChild<QLineEdit*>();
    QVERIFY(edit);
    edit->setText(QStringLiteral("alp"));
    QCoreApplication::processEvents();
    QVERIFY(select.property("antSelectPopupRebuildCount").toInt() > rebuildsBeforeFilter);
    QCOMPARE(select.property("antSelectPopupRowCreateCount").toInt(), rowCreatesAfterOpen);
}

void TestAntSelect::maxCountLimitsMultipleAndTags()
{
    AntSelect select;
    QCOMPARE(select.maxCount(), 0);
    QSignalSpy limitSpy(&select, &AntSelect::maxCountChanged);
    select.setMaxCount(2);
    select.setMaxCount(2);
    QCOMPARE(limitSpy.count(), 1);
    select.addItems({QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C")});
    select.addOption(QStringLiteral("Disabled"), 3, true);
    select.setCurrentIndex(2);
    QCOMPARE(select.currentIndex(), 2);
    select.setSelectMode(Ant::SelectMode::Multiple);
    select.setMaxTagCount(1);
    QSignalSpy changed(&select, &AntSelect::selectionChanged);
    select.setSelectedIndices({-1, 3, 0, 0, 2, 1});
    select.addSelectedIndex(1);
    select.setSelectedIndices({0, 2, 1});
    QCOMPARE(select.selectedIndices(), QList<int>({0, 2}));
    QCOMPARE(changed.count(), 1);
    select.setOpen(true);
    auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
    QVERIFY(popup);
    auto* rows = popup->findChild<QVBoxLayout*>(QStringLiteral("AntSelectRows"));
    QVERIFY(rows);
    QCOMPARE(rows->count(), 4);
    QVERIFY(rows->itemAt(0)->widget()->isEnabled());
    QVERIFY(!rows->itemAt(1)->widget()->isEnabled());
    QVERIFY(!rows->itemAt(3)->widget()->isEnabled());
    QTest::keyClick(popup, Qt::Key_Up); // Skip B at capacity and deselect A.
    QTest::keyClick(popup, Qt::Key_Return);
    QCOMPARE(select.selectedIndices(), QList<int>({2}));
    QVERIFY(rows->itemAt(1)->widget()->isEnabled());
    QVERIFY(!rows->itemAt(3)->widget()->isEnabled());
    QTest::mouseClick(rows->itemAt(1)->widget(), Qt::LeftButton);
    QCOMPARE(select.selectedIndices(), QList<int>({2, 1}));
    select.setMaxCount(1);
    QCOMPARE(select.selectedIndices(), QList<int>({2}));
    QCOMPARE(select.currentIndex(), 2);
    select.setSelectMode(Ant::SelectMode::Tags);
    select.addTag(QStringLiteral("new"));
    QCOMPARE(select.count(), 4);
    select.setMaxCount(0);
    select.addTag(QStringLiteral("new"));
    QCOMPARE(select.selectedIndices(), QList<int>({2, 4}));
    select.clearOptions();
    select.addItems({QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z")});
    QVERIFY(select.selectedIndices().isEmpty());
    QVERIFY(select.selectedTexts().isEmpty());
}

void TestAntSelect::popupWidthsAndFooterOwnership()
{
    AntSelect select;
    select.resize(150, 32);
    select.addOption(QStringLiteral("A long option for automatic popup width"));
    select.show();
    QVERIFY(QTest::qWaitForWindowExposed(&select));
    select.setOpen(true);
    auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
    QVERIFY(popup);
    QTRY_VERIFY(popup->isVisible());
    const int normal = popup->width();
    const int normalHeight = popup->height();
    select.setPopupMatchSelectWidth(false);
    QVERIFY(popup->width() > normal);
    select.setPopupWidth(210);
    QCOMPARE(popup->width(), normal + 60);
    select.setPopupWidth(0);
    select.setPopupMatchSelectWidth(true);
    QCOMPARE(popup->width(), normal);

    QPointer<QWidget> footer = new QWidget;
    footer->setFixedHeight(32);
    select.setPopupFooterWidget(footer);
    QCOMPARE(select.popupFooterWidget(), footer.data());
    QVERIFY(popup->isAncestorOf(footer));
    QVERIFY(popup->height() >= normalHeight + 32);
    select.setPopupFooterWidget(nullptr);
    QTRY_VERIFY(footer.isNull());
    QCOMPARE(popup->height(), normalHeight);
    footer = new QWidget;
    footer->setFixedHeight(25);
    select.setPopupFooterWidget(footer);
    delete footer.data();
    QTRY_COMPARE(popup->height(), normalHeight);
    QVERIFY(!select.popupFooterWidget());
    select.setOpen(false);
}

void TestAntSelect::popupFitsAvailableScreen()
{
    QWidget host;
    host.setWindowFlag(Qt::FramelessWindowHint);
    const QRect available = host.screen()->availableGeometry();
    host.setGeometry(available.right() - 199, available.bottom() - 63, 200, 64);
    AntSelect select(&host);
    select.setGeometry(16, 16, 180, 32);
    select.setEditable(true);
    select.setMaxVisibleItems(1000);
    QStringList labels;
    for (int i = 0; i < 1000; ++i)
        labels.append(QString::number(i));
    select.addItems(labels);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    select.setOpen(true);
    auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
    QVERIFY(popup);
    QTRY_VERIFY(available.contains(popup->geometry()));
    QVERIFY(popup->geometry().top() < select.mapToGlobal(QPoint()).y());
    QTRY_VERIFY(!popup->geometry().contains(select.mapToGlobal(select.rect().center())));
    auto* bar = popup->findChild<QScrollBar*>();
    QVERIFY(bar);
    QVERIFY(bar->maximum() > 0);
    QCOMPARE(bar->pageStep() + bar->maximum(), 1000);
    select.setCurrentIndex(999);
    QCOMPARE(bar->value(), bar->maximum());
}

void TestAntSelect::popupScrollsAndReusesVisibleRows()
{
    AntSelect select;
    select.setMaxVisibleItems(3);
    QStringList items;
    for (int i = 0; i < 10000; ++i)
        items.append(QString::number(i));
    select.addItems(items);
    QCOMPARE(select.property("antSelectPopupRowCreateCount").toInt(), 0);
    select.setOpen(true);
    auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
    QVERIFY(popup);
    auto* bar = popup->findChild<QScrollBar*>();
    QVERIFY(bar);
    QCOMPARE(bar->maximum(), 9997);
    QCOMPARE(select.property("antSelectPopupRowCreateCount").toInt(), 3);
    QTest::keyClick(popup, Qt::Key_Up);
    QCOMPARE(bar->value(), 9997);
    QTest::keyClick(popup, Qt::Key_Down);
    QCOMPARE(bar->value(), 0);

    const QPoint center = popup->rect().center();
    QWheelEvent wheel(center, popup->mapToGlobal(center), QPoint(), QPoint(0, -120),
                      Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(popup, &wheel);
    QVERIFY(bar->value() > 0);
    bar->setValue(5000);
    auto* rows = popup->findChild<QVBoxLayout*>(QStringLiteral("AntSelectRows"));
    QVERIFY(rows);
    QCOMPARE(rows->count(), 3);
    QTest::mouseClick(rows->itemAt(1)->widget(), Qt::LeftButton);
    QCOMPARE(select.currentIndex(), 5001);
    QCOMPARE(select.currentText(), QStringLiteral("5001"));
    QCOMPARE(select.property("antSelectPopupRowCreateCount").toInt(), 3);
}

void TestAntSelect::keyboardOnlyChoosesFilteredOptions()
{
    AntSelect select;
    select.setEditable(true);
    select.addItems({QStringLiteral("A"), QStringLiteral("Blue"), QStringLiteral("C")});
    select.addOption(QStringLiteral("Blueberry"), 3, true);
    select.addOption(QStringLiteral("Bluish"));
    select.show();
    QVERIFY(QTest::qWaitForWindowExposed(&select));
    auto* edit = select.findChild<QLineEdit*>();
    QVERIFY(edit);
    QTest::keyClick(&select, Qt::Key_B);
    QVERIFY(select.isOpen());
    QVERIFY(edit->isVisible());
    QCOMPARE(edit->window()->focusWidget(), edit);
    QTest::keyClicks(edit, "LU");
    QTest::keyClick(edit, Qt::Key_Down);
    QTest::keyClick(edit, Qt::Key_Return);
    QCOMPARE(select.currentIndex(), 4);
    QVERIFY(edit->text().isEmpty());
    select.setOpen(true);
    QTest::keyClicks(edit, "missing");
    QTest::keyClick(edit, Qt::Key_Down);
    QTest::keyClick(edit, Qt::Key_Return);
    QCOMPARE(select.currentIndex(), 4);
    QVERIFY(select.isOpen());
    QTest::keyClick(edit, Qt::Key_Escape);
    QVERIFY(!select.isOpen());

    select.setSelectMode(Ant::SelectMode::Tags);
    select.setMaxCount(2);
    select.setOpen(true);
    QTest::keyClicks(edit, "new tag");
    QTest::keyClick(edit, Qt::Key_Return);
    QCOMPARE(select.selectedTexts(), QStringList({QStringLiteral("Bluish"), QStringLiteral("new tag")}));
    QTest::keyClicks(edit, "too many");
    QTest::keyClick(edit, Qt::Key_Return);
    QCOMPARE(select.count(), 6);
}

void TestAntSelect::inlineSearchCompositionAndTab()
{
    QWidget host;
    host.resize(400, 260);
    host.move(64, 64);
    AntSelect select(&host);
    select.setGeometry(12, 12, 220, 32);
    select.setEditable(true);
    select.addItems({QStringLiteral("Beijing"), QStringLiteral("上海"), QStringLiteral("海口")});
    QLineEdit next(&host);
    next.setGeometry(12, 180, 220, 32);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    QApplication::setActiveWindow(&host);
    select.setFocus();
    auto* edit = select.findChild<QLineEdit*>(QStringLiteral("antSelectSearch"));
    QVERIFY(edit);
    QCOMPARE(edit->parentWidget(), &select);
    QCOMPARE(host.focusWidget(), edit);
    QVERIFY(select.rect().contains(edit->geometry()));
    QTest::mouseClick(edit, Qt::LeftButton);
    QVERIFY(select.isOpen());
    auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
    QVERIFY(popup);
    auto* rows = popup->findChild<QVBoxLayout*>(QStringLiteral("AntSelectRows"));
    QVERIFY(rows);
    const int pad = antTheme->tokens().paddingXXS;
    QTRY_COMPARE(rows->itemAt(0)->widget()->mapToGlobal(QPoint()),
                 select.mapToGlobal(QPoint(pad, select.height() + 2 * pad)));

    QVERIFY(!popup->geometry().intersects(QRect(select.mapToGlobal(QPoint()), select.rect().size())));
    QSignalSpy activated(&select, &AntSelect::activated);
    QInputMethodEvent preedit(QStringLiteral("hai"), {});
    QCoreApplication::sendEvent(edit, &preedit);
    QVERIFY(edit->text().isEmpty());
    QVERIFY(rows->itemAt(2)->widget()->isVisible());
    QTest::keyClick(edit, Qt::Key_Return);
    QVERIFY(select.isOpen());
    QCOMPARE(activated.count(), 0);
    QInputMethodEvent commit;
    commit.setCommitString(QStringLiteral("海"));
    QCoreApplication::sendEvent(edit, &commit);
    QCOMPARE(edit->text(), QStringLiteral("海"));
    QVERIFY(!rows->itemAt(2)->widget()->isVisible());
    // The prefix match 海口 is active first. Down wraps to 上海.
    QTest::keyClick(edit, Qt::Key_Down);
    QTest::keyClick(edit, Qt::Key_Return);
    QCOMPARE(select.currentText(), QStringLiteral("上海"));
    QCOMPARE(activated.count(), 1);
    QVERIFY(!select.isOpen());
    QCOMPARE(host.focusWidget(), edit);
    QVERIFY(edit->text().isEmpty());

    QTest::keyClicks(edit, "bee");
    QTest::keyClick(edit, Qt::Key_Left);
    QTest::keyClick(edit, Qt::Key_Delete);
    QCOMPARE(edit->text(), QStringLiteral("be"));
    QTest::keyClick(edit, Qt::Key_Tab);
    QVERIFY(!select.isOpen());
    QCOMPARE(host.focusWidget(), &next);
    QCOMPARE(select.currentText(), QStringLiteral("上海"));
    QCOMPARE(activated.count(), 1);
    QVERIFY(edit->text().isEmpty());

    select.setFocus();
    QTest::keyClicks(edit, "missing");
    QVERIFY(select.isOpen());
    QVERIFY(!rows->itemAt(0)->widget()->isVisible());
    QVERIFY(popup->height() > 64 + 2 * antTheme->tokens().controlHeight);
    QEvent deactivate(QEvent::WindowDeactivate);
    QCoreApplication::sendEvent(&host, &deactivate);
    QVERIFY(!select.isOpen());
    QVERIFY(edit->text().isEmpty());
    QCOMPARE(select.currentText(), QStringLiteral("上海"));
    QCOMPARE(activated.count(), 1);
}

void TestAntSelect::inlineSearchTagsAndOutsideClick()
{
    QWidget host;
    host.resize(300, 260);
    auto* layout = new QVBoxLayout(&host);
    auto* select = new AntSelect(&host);
    layout->addWidget(select);
    layout->addStretch();
    select->setSelectMode(Ant::SelectMode::Tags);
    select->addTag(QStringLiteral("first"));
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    auto* edit = select->findChild<QLineEdit*>();
    QVERIFY(edit);
    QVERIFY(edit->x() > antTheme->tokens().paddingSM);
    const int initial = select->height();
    QTest::keyClicks(edit, "a second tag with a very long name");
    QTRY_VERIFY(select->height() > initial);
    QVERIFY(select->rect().contains(edit->geometry()));
    QTest::keyClick(edit, Qt::Key_Escape);
    QTRY_COMPARE(select->height(), initial);
    QCOMPARE(select->selectedTexts(), QStringList({QStringLiteral("first")}));

    QTest::keyClicks(edit, "x");
    QTest::keyClick(edit, Qt::Key_Backspace);
    QVERIFY(edit->text().isEmpty());
    QCOMPARE(select->selectedIndices().size(), 1);
    QTest::keyClick(edit, Qt::Key_Backspace);
    QVERIFY(select->selectedIndices().isEmpty());
    QTest::keyClicks(edit, "next");
    QVERIFY(select->isOpen());
    QTest::mouseClick(&host, Qt::LeftButton, Qt::NoModifier, QPoint(270, 230));
    QVERIFY(!select->isOpen());
    QVERIFY(edit->text().isEmpty());
    select->setEditable(false);
    QVERIFY(edit->isHidden());
    QCOMPARE(select->focusProxy(), nullptr);
}

void TestAntSelect::keyboardOpeningAndTab()
{
    QWidget host;
    host.resize(360, 260);
    host.move(60, 60);
    AntSelect select(&host);
    select.setGeometry(16, 16, 228, 32);
    select.addOption(QStringLiteral("Apple"), 1);
    select.addOption(QStringLiteral("Cherry"), 2, true);
    select.addOption(QStringLiteral("Pear"), 3);
    QLineEdit next(&host);
    next.setGeometry(16, 180, 228, 32);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    QApplication::setActiveWindow(&host);
    select.setFocus();
    QSignalSpy values(&select, &AntSelect::valueChanged);
    QTest::keyClick(&select, Qt::Key_Up);
    QVERIFY(!select.isOpen());
    QTest::keyClick(&select, Qt::Key_Down);
    QVERIFY(select.isOpen());
    auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
    QVERIFY(popup);
    QTest::keyClick(popup, Qt::Key_Return);
    QCOMPARE(select.currentIndex(), 0);
    QCOMPARE(values.count(), 0);

    // Reopen before the old popup has finished closing.
    QTest::keyClick(&select, Qt::Key_Down);
    QTest::keyClick(popup, Qt::Key_Down);
    QTest::keyClick(popup, Qt::Key_Return);
    QCOMPARE(select.currentIndex(), 2);
    QCOMPARE(values.count(), 1);
    QCOMPARE(values.first().first().toInt(), 3);
    QTest::keyClick(&select, Qt::Key_Down);
    auto* rows = popup->findChild<QVBoxLayout*>(QStringLiteral("AntSelectRows"));
    QVERIFY(rows);
    const int pad = antTheme->tokens().paddingXXS;
    QTRY_COMPARE(rows->itemAt(0)->widget()->mapToGlobal(QPoint()),
                 select.mapToGlobal(QPoint(pad, select.height() + 2 * pad)));
    QTest::keyClick(popup, Qt::Key_Tab);
    QVERIFY(!select.isOpen());
    QTRY_COMPARE(host.focusWidget(), &next);
    // The offscreen plugin can leave all top-level windows inactive on popup close.
    if (!host.isActiveWindow())
        QApplication::setActiveWindow(&host);
    QTRY_VERIFY(next.hasFocus());
    QCOMPARE(values.count(), 1);
}

void TestAntSelect::darkFieldColors()
{
    struct RestoreTheme
    {
        Ant::ThemeMode mode = antTheme->themeMode();
        ~RestoreTheme() { antTheme->setThemeMode(mode); }
    } restore;
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    AntSelect select;
    select.setVariant(Ant::Variant::Filled);
    select.resize(228, 32);
    const auto sample = [&](int y) {
        QImage image(select.QWidget::size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        select.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
        return image.pixelColor(150, y);
    };
    QCOMPARE(antTheme->tokens().colorPrimaryBg, QColor("#15325b"));
    QCOMPARE(sample(4), QColor("#262626"));
    QEnterEvent hover(QPointF(4, 4), QPointF(4, 4), QPointF(4, 4));
    QCoreApplication::sendEvent(&select, &hover);
    QCOMPARE(sample(4), QColor("#313131"));
    select.setStatus(Ant::Status::Warning);
    QCOMPARE(sample(4), QColor("#443111"));
    select.setVariant(Ant::Variant::Underlined);
    select.setStatus(Ant::Status::Error);
    QCOMPARE(sample(31), QColor("#7e2e2f"));
    select.setDisabled(true);
    QCOMPARE(sample(31), QColor("#dc4446"));
    QCOMPARE(sample(4), QColor("#262626"));
}

void TestAntSelect::popupGeometryAndFocus()
{
    QWidget host;
    host.resize(360, 280);
    host.move(60, 60);
    AntSelect select(&host);
    select.addItems({QStringLiteral("Apple"), QStringLiteral("Banana"), QStringLiteral("Cherry"), QStringLiteral("Pear")});
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    const auto& token = antTheme->tokens();
    for (const auto size : {Ant::Size::Small, Ant::Size::Middle, Ant::Size::Large})
    {
        select.setSize(size);
        select.setGeometry(16, 16, 228, select.sizeHint().height());
        select.setOpen(true);
        auto* popup = select.findChild<QFrame*>(QStringLiteral("AntSelectPopup"));
        QVERIFY(popup);
        auto* rows = popup->findChild<QVBoxLayout*>(QStringLiteral("AntSelectRows"));
        QVERIFY(rows);
        QCOMPARE(rows->count(), 4);
        auto* first = rows->itemAt(0)->widget();
        QVERIFY(first);
        QTRY_COMPARE(first->width(), select.width() - 2 * token.paddingXXS);
        QCOMPARE(first->height(), token.controlHeight);
        QCOMPARE(first->x(), first->y());
        QCOMPARE(popup->height() - first->y() * 2, 4 * token.controlHeight);
        QCOMPARE(select.arrowRotation(), 0.0);
        auto* ring = host.findChild<QFocusFrame*>();
        QVERIFY(ring);
        QCOMPARE(ring->widget(), &select);
        const int pad = token.controlOutlineWidth;
        QCOMPARE(ring->geometry(), select.geometry().adjusted(-pad, -pad, pad, pad));
        select.setVariant(Ant::Variant::Underlined);
        QVERIFY(!ring->widget());
        select.setVariant(Ant::Variant::Outlined);
        QTest::keyClick(popup, Qt::Key_Escape);
        QVERIFY(!select.isOpen());
        QTRY_VERIFY(!popup->isVisible());
    }
    select.setDisabled(true);
    select.setOpen(true);
    QVERIFY(!select.isOpen());
}

void TestAntSelect::tagRemovalAndWrapping()
{
    QWidget host;
    auto* layout = new QVBoxLayout(&host);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* select = new AntSelect;
    layout->addWidget(select);
    select->addOption(QStringLiteral("Apple"), 10);
    select->addOption(QStringLiteral("Banana"), 20);
    select->addOption(QStringLiteral("Pear"), 30);
    select->setSelectMode(Ant::SelectMode::Multiple);
    select->setSelectedIndices({0, 1, 2});
    QCOMPARE(select->sizeHint().height(), select->heightForWidth(select->sizeHint().width()));
    host.resize(128, 200);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    const auto& token = antTheme->tokens();
    const int line = token.controlHeight - token.paddingXXS;
    QVERIFY(select->hasHeightForWidth());
    QCOMPARE(select->heightForWidth(128), token.controlHeight + 2 * line);
    QTRY_COMPARE(select->height(), select->heightForWidth(128));
    QSignalSpy removed(select, &AntSelect::tagRemoved);
    QSignalSpy changed(select, &AntSelect::selectionChanged);
    QSignalSpy open(select, &AntSelect::openChanged);
    QFont font = select->font();
    font.setPixelSize(token.fontSize);
    const int center = token.paddingXXS + token.paddingXS + token.lineWidth
        + QFontMetrics(font).horizontalAdvance(QStringLiteral("Banana")) + token.paddingXXS + 5;
    QTest::mouseClick(select, Qt::LeftButton, Qt::NoModifier, QPoint(center, line + token.controlHeight / 2));
    QCOMPARE(removed.count(), 1);
    QCOMPARE(removed.first().first().toInt(), 20);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(open.count(), 0);
    QCOMPARE(select->selectedIndices(), QList<int>({0, 2}));
    QTRY_COMPARE(select->height(), token.controlHeight + line);
    QTest::keyClick(select, Qt::Key_Backspace);
    QCOMPARE(removed.count(), 2);
    QCOMPARE(removed.last().first().toInt(), 30);
    QCOMPARE(select->selectedIndices(), QList<int>({0}));
    QTRY_COMPARE(select->height(), token.controlHeight);
    select->setSelectedIndices({0, 1, 2});
    select->setMaxTagCount(1);
    QCOMPARE(select->heightForWidth(128), token.controlHeight + line);
    host.resize(380, 200);
    QTRY_COMPARE(select->height(), token.controlHeight);
    select->setSelectMode(Ant::SelectMode::Single);
    QVERIFY(!select->hasHeightForWidth());
}

void TestAntSelect::inlineSearchPrefersValuePrefix()
{
    AntSelect select;
    select.setEditable(true);
    select.addOptions({QStringLiteral("Apple"), QStringLiteral("上海"), QStringLiteral("海口")});
    select.show();
    QVERIFY(QTest::qWaitForWindowExposed(&select));
    auto* editor = select.findChild<QLineEdit*>();
    QVERIFY(editor);
    QInputMethodEvent input;
    input.setCommitString(QStringLiteral("海"));
    QCoreApplication::sendEvent(editor, &input);
    QCOMPARE(select.currentText(), QStringLiteral("Apple"));
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(select.currentText(), QStringLiteral("海口"));
}

QTEST_MAIN(TestAntSelect)
#include "TestAntSelect.moc"
