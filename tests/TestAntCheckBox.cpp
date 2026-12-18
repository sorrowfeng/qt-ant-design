#include "core/AntTheme.h"
#include "widgets/AntRadio.h"
#include <QFocusFrame>
#include <QImage>
#include <QCoreApplication>
#include <QEnterEvent>
#include <QSignalSpy>
#include <QTest>

#include "widgets/AntCheckBox.h"

class TestAntCheckBox : public QObject
{
    Q_OBJECT
private slots:
    void indicatorGeometryAndKeyboardNavigation();
    void propertiesAndSignals();
    void cachesLayoutAndScopesIndicatorUpdates();
};

void TestAntCheckBox::propertiesAndSignals()
{
    // Heap-allocate to avoid QProxyStyle destructor crash in test environment
    auto* cb = new AntCheckBox;
    QCOMPARE(cb->isChecked(), false);
    QCOMPARE(cb->isIndeterminate(), false);
    QCOMPARE(cb->checkState(), Qt::Unchecked);
    QCOMPARE(cb->isTristate(), false);
    QCOMPARE(cb->text(), QString());

    QSignalSpy checkedSpy(cb, &AntCheckBox::checkedChanged);
    cb->setChecked(true);
    QCOMPARE(cb->isChecked(), true);
    QCOMPARE(checkedSpy.count(), 1);
    QCOMPARE(checkedSpy.at(0).at(0).toBool(), true);

    QSignalSpy indeterminateSpy(cb, &AntCheckBox::indeterminateChanged);
    cb->setTristate(true);
    QCOMPARE(cb->isTristate(), true);
    cb->setCheckState(Qt::PartiallyChecked);
    QCOMPARE(cb->isIndeterminate(), true);
    QCOMPARE(cb->checkState(), Qt::PartiallyChecked);
    QCOMPARE(indeterminateSpy.count(), 1);

    QSignalSpy textSpy(cb, &AntCheckBox::textChanged);
    cb->setText("Option A");
    QCOMPARE(cb->text(), "Option A");
    QCOMPARE(textSpy.count(), 1);

    QSignalSpy checkedSpy2(cb, &AntCheckBox::checkedChanged);
    QSignalSpy legacyToggledSpy(cb, &AntCheckBox::toggled); // Deprecated - kept for compatibility
    cb->setChecked(false);
    QCOMPARE(cb->isChecked(), false);
    QCOMPARE(checkedSpy2.count(), 1);
    QCOMPARE(legacyToggledSpy.count(), 1); // deprecated alias still fires alongside checkedChanged

    cb->setTristate(false);
    QCOMPARE(cb->isTristate(), false);
    cb->toggle();
    QCOMPARE(cb->isChecked(), true);
    cb->click();
    QCOMPARE(cb->isChecked(), false);

    // checkStateChanged is the canonical typed signal; stateChanged(int) is kept as a
    // deprecated compatibility alias and must fire alongside it.
    QSignalSpy checkStateSpy(cb, &AntCheckBox::checkStateChanged);
    QSignalSpy legacyStateSpy(cb, &AntCheckBox::stateChanged); // Deprecated - kept for compatibility
    cb->setCheckState(Qt::Checked);
    QCOMPARE(cb->checkState(), Qt::Checked);
    QCOMPARE(checkStateSpy.count(), 1);
    QCOMPARE(legacyStateSpy.count(), 1); // deprecated alias still fires alongside checkStateChanged

    QSize hint = cb->sizeHint();
    QVERIFY(hint.width() > 0);
    QVERIFY(hint.height() > 0);

    auto* cb2 = new AntCheckBox("My Checkbox");
    QCOMPARE(cb2->text(), "My Checkbox");
}

void TestAntCheckBox::cachesLayoutAndScopesIndicatorUpdates()
{
    AntCheckBox cb(QStringLiteral("Cached option"));
    cb.resize(180, 32);
    cb.show();
    QVERIFY(QTest::qWaitForWindowExposed(&cb));

    const QSize firstHint = cb.sizeHint();
    QVERIFY(firstHint.width() > 0);
    QVERIFY(cb.property("antCheckBoxLayoutBuildCount").toInt() > 0);

    const int cacheHitsBefore = cb.property("antCheckBoxLayoutCacheHitCount").toInt();
    QCOMPARE(cb.sizeHint(), firstHint);
    QVERIFY(cb.property("antCheckBoxLayoutCacheHitCount").toInt() > cacheHitsBefore);

    // The cursor may already be over this window after a preceding mouse test.
    QEvent leaveEvent(QEvent::Leave);
    QCoreApplication::sendEvent(&cb, &leaveEvent);
    const int scopedBeforeHover = cb.property("antCheckBoxIndicatorScopedUpdateCount").toInt();
    QEnterEvent enterEvent(QPointF(4, 4), QPointF(4, 4), QPointF(cb.mapToGlobal(QPoint(4, 4))));
    QCoreApplication::sendEvent(&cb, &enterEvent);
    QVERIFY(cb.property("antCheckBoxIndicatorScopedUpdateCount").toInt() > scopedBeforeHover);

    const int scopedBeforeChecked = cb.property("antCheckBoxIndicatorScopedUpdateCount").toInt();
    cb.setChecked(true);
    QVERIFY(cb.property("antCheckBoxIndicatorScopedUpdateCount").toInt() > scopedBeforeChecked);

    const int scopedBeforeSameChecked = cb.property("antCheckBoxIndicatorScopedUpdateCount").toInt();
    cb.setChecked(true);
    QCOMPARE(cb.property("antCheckBoxIndicatorScopedUpdateCount").toInt(), scopedBeforeSameChecked);

    const int buildsBeforeText = cb.property("antCheckBoxLayoutBuildCount").toInt();
    cb.setText(QStringLiteral("Cached option with longer text"));
    (void)cb.sizeHint();
    QVERIFY(cb.property("antCheckBoxLayoutBuildCount").toInt() > buildsBeforeText);
}

void TestAntCheckBox::indicatorGeometryAndKeyboardNavigation()
{
    QWidget parent;
    parent.resize(420, 100);
    AntCheckBox check(QStringLiteral("Option"), &parent);
    check.setGeometry(QRect(QPoint(12, 10), check.sizeHint()));
    AntRadio first(QStringLiteral("First"), &parent);
    AntRadio disabled(QStringLiteral("Disabled"), &parent);
    AntRadio last(QStringLiteral("Last"), &parent);
    first.move(12, 60);
    disabled.move(140, 60);
    last.move(260, 60);
    for (auto* radio : {&first, &disabled, &last})
        radio->resize(radio->sizeHint());
    disabled.setDisabled(true);
    first.setChecked(true);
    parent.show();
    QVERIFY(QTest::qWaitForWindowExposed(&parent));

    QCOMPARE(check.sizeHint().height(), 22);
    QCOMPARE(first.sizeHint().height(), 22);
    QTest::keyPress(&check, Qt::Key_Space);
    QVERIFY(!check.isChecked());
    QTest::keyRelease(&check, Qt::Key_Space);
    QVERIFY(check.isChecked());
    check.setIndeterminate(true);
    QImage partial(check.size(), QImage::Format_ARGB32_Premultiplied);
    partial.fill(Qt::transparent);
    check.render(&partial);
    QCOMPARE(partial.pixelColor(8, 8), antTheme->tokens().colorPrimary);
    QCOMPARE(partial.pixelColor(8, 14), antTheme->tokens().colorPrimary);

    QSignalSpy clicked(&last, &AntRadio::clicked);
    QTest::keyClick(&first, Qt::Key_Right);
    QCOMPARE(clicked.count(), 1);
    QVERIFY(last.isChecked());
    QVERIFY(!first.isChecked());
    QTest::keyClick(&last, Qt::Key_Down);
    QVERIFY(first.isChecked());
    QVERIFY(!last.isChecked());
    QTest::mouseClick(&check, Qt::LeftButton, Qt::NoModifier, QPoint(check.width() - 2, 11));
    QCOMPARE(check.checkState(), Qt::Checked);
    check.setEnabled(false);
    QTest::mouseClick(&check, Qt::LeftButton);
    QVERIFY(check.isChecked());
}

QTEST_MAIN(TestAntCheckBox)
#include "TestAntCheckBox.moc"
