#include <QFocusFrame>
#include <QFontMetrics>
#include <QImage>
#include <QSignalSpy>
#include <QTest>

#include "core/AntTheme.h"
#include "core/AntWave.h"
#include "widgets/AntSwitch.h"

namespace
{
QImage renderSwitch(AntSwitch& sw)
{
    sw.resize(sw.sizeHint());
    QImage image(sw.QWidget::size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    sw.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    return image;
}
}

class TestAntSwitch : public QObject
{
    Q_OBJECT
private slots:
    void propertiesAndSignals();
    void cachesLayoutAndScopesUpdates();
    void loadingTimerPausesWhenHidden();
    void dimensionsAndRendering();
    void directionalKeysAndClickSignals();
    void cancelInterruptedPress();
    void keyboardFocusOutlinesTrack();
};

void TestAntSwitch::keyboardFocusOutlinesTrack()
{
    QWidget host;
    host.resize(180, 90);
    host.setFocusPolicy(Qt::StrongFocus);
    auto* sw = new AntSwitch(&host);
    sw->setGeometry(QRect(QPoint(20, 20), sw->sizeHint()));
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    QApplication::setActiveWindow(&host);
    host.setFocus();
    QTRY_VERIFY(host.hasFocus());
    sw->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(sw->hasFocus());

    QPointer<QFocusFrame> ring;
    for (auto* frame : host.findChildren<QFocusFrame*>())
    {
        if (frame->widget() == sw && frame->testAttribute(Qt::WA_TransparentForMouseEvents))
        {
            ring = frame;
        }
    }
    QVERIFY(ring && ring->isVisible());
    const auto outlinePixel = [&]() {
        QImage image(host.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        host.render(&image);
        const int trackTop = sw->y() + (sw->height() - sw->sizeHint().height()) / 2;
        return image.pixelColor(sw->x() + sw->width() / 2, trackTop - 3);
    };
    QCOMPARE(outlinePixel(), antTheme->tokens().colorPrimaryBorder);
    sw->move(35, 25);
    sw->resize(96, 40);
    sw->setSize(Ant::Size::Small);
    QCOMPARE(outlinePixel(), antTheme->tokens().colorPrimaryBorder);
    const auto theme = antTheme->themeMode();
    antTheme->toggleThemeMode();
    const auto themedPixel = outlinePixel();
    const auto themedBorder = antTheme->tokens().colorPrimaryBorder;
    antTheme->setThemeMode(theme);
    QCOMPARE(themedPixel, themedBorder);

    sw->setLoading(true);
    QVERIFY(!ring->isVisible());
    sw->setLoading(false);
    QVERIFY(ring->isVisible());
    QTest::mousePress(sw, Qt::LeftButton);
    QVERIFY(!ring->isVisible());
    QTest::mouseRelease(sw, Qt::LeftButton);
    QTest::keyClick(sw, Qt::Key_Left);
    QVERIFY(ring->isVisible());
    host.setFocus();
    QVERIFY(!ring->isVisible());
    delete sw;
    QVERIFY(!ring);
}

void TestAntSwitch::dimensionsAndRendering()
{
    AntSwitch sw;
    QCOMPARE(sw.sizeHint(), QSize(44, 22));
    sw.setChecked(true);
    QCOMPARE(sw.handleProgress(), 1.0);
    auto image = renderSwitch(sw);
    QCOMPARE(image.pixelColor(33, 11), QColor(Qt::white));
    sw.setLayoutDirection(Qt::RightToLeft);
    image = renderSwitch(sw);
    QCOMPARE(image.pixelColor(11, 11), QColor(Qt::white));
    QVERIFY(image.pixelColor(33, 11) != QColor(Qt::white));

    sw.setLayoutDirection(Qt::LeftToRight);
    sw.setChecked(false);
    sw.setHandleStretch(1.0);
    image = renderSwitch(sw);
    QCOMPARE(image.pixelColor(24, 11), QColor(Qt::white));
    sw.setHandleStretch(0.0);
    sw.setDisabled(true);
    image = renderSwitch(sw);
    // One layer at 65% opacity, including the knob. Off track starts at 25%.
    QVERIFY(qAbs(image.pixelColor(11, 11).alpha() - 166) <= 2);
    QVERIFY(qAbs(image.pixelColor(33, 11).alpha() - 41) <= 2);

    sw.setEnabled(true);
    sw.setSize(Ant::Size::Small);
    QCOMPARE(sw.sizeHint(), QSize(28, 16));
    sw.setUncheckedText(QStringLiteral("OFF"));
    QFont font = sw.font();
    font.setPixelSize(12);
    QCOMPARE(sw.sizeHint().width(), QFontMetrics(font).horizontalAdvance(QStringLiteral("OFF")) + 24);
    image = renderSwitch(sw);
    int labelPixels = 0;
    for (int x = 18; x < image.width() - 6; ++x)
    {
        for (int y = 1; y < image.height() - 1; ++y)
        {
            if (image.pixelColor(x, y).alpha() > 160)
                ++labelPixels;
        }
    }
    QVERIFY(labelPixels > 4);
}

void TestAntSwitch::directionalKeysAndClickSignals()
{
    AntSwitch sw;
    QSignalSpy changes(&sw, &AntSwitch::checkedChanged);
    QSignalSpy clicks(&sw, &AntSwitch::clicked);
    QTest::keyClick(&sw, Qt::Key_Right);
    QTest::keyClick(&sw, Qt::Key_Right);
    QVERIFY(sw.isChecked());
    QCOMPARE(changes.count(), 1);
    sw.setLayoutDirection(Qt::RightToLeft);
    QTest::keyClick(&sw, Qt::Key_Left);
    QVERIFY(!sw.isChecked());
    QCOMPARE(changes.count(), 2);
    QCOMPARE(clicks.count(), 0);
    QTest::keyClick(&sw, Qt::Key_Space);
    QTest::keyClick(&sw, Qt::Key_Return);
    QCOMPARE(clicks.count(), 2);
    sw.setLoading(true);
    QTest::keyClick(&sw, Qt::Key_Right);
    QTest::keyClick(&sw, Qt::Key_Space);
    QCOMPARE(changes.count(), 4);
    QCOMPARE(clicks.count(), 2);
}

void TestAntSwitch::cancelInterruptedPress()
{
    AntSwitch sw;
    QSignalSpy clicks(&sw, &AntSwitch::clicked);
    QTest::mousePress(&sw, Qt::LeftButton);
    QVERIFY(sw.isPressedState());
    sw.setLoading(true);
    QVERIFY(!sw.isPressedState());
    sw.setLoading(false);
    QTest::mouseRelease(&sw, Qt::LeftButton);
    QTest::mousePress(&sw, Qt::LeftButton);
    sw.setDisabled(true);
    QVERIFY(!sw.isPressedState());
    sw.setEnabled(true);
    QTest::mouseRelease(&sw, Qt::LeftButton);
    QCOMPARE(clicks.count(), 0);
    QVERIFY(!sw.isChecked());
}

void TestAntSwitch::propertiesAndSignals()
{
    auto* sw = new AntSwitch;
    QCOMPARE(sw->isChecked(), false);
    QCOMPARE(sw->switchSize(), Ant::Size::Middle);
    QCOMPARE(sw->isLoading(), false);
    QCOMPARE(sw->checkedText(), QString());
    QCOMPARE(sw->uncheckedText(), QString());

    QSignalSpy checkedSpy(sw, &AntSwitch::checkedChanged);
    QSignalSpy legacyToggledSpy(sw, &AntSwitch::toggled); // Deprecated - kept for compatibility
    sw->setChecked(true);
    QCOMPARE(sw->isChecked(), true);
    QCOMPARE(checkedSpy.count(), 1);
    QCOMPARE(legacyToggledSpy.count(), 1); // deprecated alias still fires alongside checkedChanged

    QSignalSpy sizeSpy(sw, &AntSwitch::switchSizeChanged);
    sw->setSwitchSize(Ant::Size::Small);
    QCOMPARE(sw->switchSize(), Ant::Size::Small);
    QCOMPARE(sizeSpy.count(), 1);

    QSignalSpy loadingSpy(sw, &AntSwitch::loadingChanged);
    sw->setLoading(true);
    QCOMPARE(sw->isLoading(), true);
    QCOMPARE(loadingSpy.count(), 1);

    QSignalSpy checkedTextSpy(sw, &AntSwitch::checkedTextChanged);
    sw->setCheckedText("ON");
    QCOMPARE(sw->checkedText(), "ON");
    QCOMPARE(checkedTextSpy.count(), 1);

    QSignalSpy uncheckedTextSpy(sw, &AntSwitch::uncheckedTextChanged);
    sw->setUncheckedText("OFF");
    QCOMPARE(sw->uncheckedText(), "OFF");
    QCOMPARE(uncheckedTextSpy.count(), 1);

    QSize hint = sw->sizeHint();
    QVERIFY(hint.width() > 0);
    QVERIFY(hint.height() > 0);

    auto* host = new QWidget;
    host->resize(120, 80);
    auto* clickable = new AntSwitch(host);
    clickable->move(24, 24);
    host->show();
    QVERIFY(QTest::qWaitForWindowExposed(host));
    QTest::mouseClick(clickable, Qt::LeftButton, Qt::NoModifier, clickable->rect().center());
    QTRY_VERIFY_WITH_TIMEOUT(!host->findChildren<AntWave*>().isEmpty(), 100);
}

void TestAntSwitch::cachesLayoutAndScopesUpdates()
{
    AntSwitch sw;
    sw.setCheckedText(QStringLiteral("ON"));
    sw.setUncheckedText(QStringLiteral("OFF"));
    sw.resize(sw.sizeHint());
    sw.sizeHint();

    const int sizeHintResolvesBefore = sw.property("antSwitchSizeHintResolveCount").toInt();
    const int layoutBuildsBefore = sw.property("antSwitchLayoutBuildCount").toInt();
    const int metricsResolvesBefore = sw.property("antSwitchMetricsResolveCount").toInt();
    sw.sizeHint();
    sw.minimumSizeHint();
    sw.sizeHint();
    QCOMPARE(sw.property("antSwitchSizeHintResolveCount").toInt(), sizeHintResolvesBefore);
    QCOMPARE(sw.property("antSwitchLayoutBuildCount").toInt(), layoutBuildsBefore);
    QCOMPARE(sw.property("antSwitchMetricsResolveCount").toInt(), metricsResolvesBefore);

    const int handleUpdatesBeforeProgress = sw.property("antSwitchHandleRegionUpdateCount").toInt();
    sw.setHandleProgress(0.5);
    QVERIFY(sw.property("antSwitchHandleRegionUpdateCount").toInt() > handleUpdatesBeforeProgress);
    QCOMPARE(sw.property("antSwitchLastUpdateMode").toString(), QStringLiteral("handle"));

    const int regionUpdatesAfterSameProgress = sw.property("antSwitchRegionUpdateCount").toInt();
    sw.setHandleProgress(0.5);
    QCOMPARE(sw.property("antSwitchRegionUpdateCount").toInt(), regionUpdatesAfterSameProgress);

    const int handleUpdatesBeforeStretch = sw.property("antSwitchHandleRegionUpdateCount").toInt();
    sw.setHandleStretch(1.0);
    QVERIFY(sw.property("antSwitchHandleRegionUpdateCount").toInt() > handleUpdatesBeforeStretch);
    QCOMPARE(sw.property("antSwitchLastUpdateMode").toString(), QStringLiteral("handle"));

    const int regionUpdatesBeforeChecked = sw.property("antSwitchRegionUpdateCount").toInt();
    sw.setChecked(true);
    QVERIFY(sw.property("antSwitchRegionUpdateCount").toInt() > regionUpdatesBeforeChecked);
}

void TestAntSwitch::loadingTimerPausesWhenHidden()
{
    AntSwitch sw;
    sw.resize(sw.sizeHint());

    sw.setLoading(true);
    QVERIFY(sw.isLoading());
    QVERIFY(!sw.property("antSwitchLoadingTimerActive").toBool());

    sw.show();
    QVERIFY(QTest::qWaitForWindowExposed(&sw));
    QTRY_VERIFY_WITH_TIMEOUT(sw.property("antSwitchLoadingTimerActive").toBool(), 100);

    const int loadingUpdatesBefore = sw.property("antSwitchLoadingRegionUpdateCount").toInt();
    QTest::qWait(120);
    QVERIFY(sw.property("antSwitchLoadingRegionUpdateCount").toInt() > loadingUpdatesBefore);
    QCOMPARE(sw.property("antSwitchLastUpdateMode").toString(), QStringLiteral("loading"));

    sw.hide();
    QTRY_VERIFY_WITH_TIMEOUT(!sw.property("antSwitchLoadingTimerActive").toBool(), 100);
}

QTEST_MAIN(TestAntSwitch)
#include "TestAntSwitch.moc"
