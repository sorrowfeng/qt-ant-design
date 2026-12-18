#include <QSignalSpy>
#include <QTest>
#include <QWidget>
#include <QVariantAnimation>

#include <cmath>

#include "core/AntPopupMotion.h"
#include "core/AntWave.h"
#include "widgets/AntRadio.h"

class TestAntMotion : public QObject
{
    Q_OBJECT

private slots:
    void popupMotionShowHideAndClose();
    void popupMotionPlacementMapping();
    void waveFollowsTargetAndStopsOnRemoval();
    void radioButtonStyleClickCreatesWave();
};

namespace
{
bool opacityRestored(const QWidget& widget)
{
    return std::abs(widget.windowOpacity() - 1.0) < 0.05;
}
} // namespace

void TestAntMotion::popupMotionShowHideAndClose()
{
    QWidget popup;
    popup.resize(80, 40);
    popup.move(200, 160);

    AntPopupMotion::show(&popup, AntPopupMotion::Placement::Bottom, 10);
    QVERIFY(popup.isVisible());
    // A QPoint can round to the final coordinate one frame before opacity settles.
    QTRY_VERIFY_WITH_TIMEOUT(popup.pos() == QPoint(200, 160) && opacityRestored(popup), 500);
    QVERIFY(!AntPopupMotion::isClosing(&popup));

    AntPopupMotion::hide(&popup, AntPopupMotion::Placement::Right, 8);
    QVERIFY(AntPopupMotion::isClosing(&popup));
    QTRY_VERIFY_WITH_TIMEOUT(!popup.isVisible(), 500);
    QCOMPARE(popup.pos(), QPoint(200, 160));
    QVERIFY(opacityRestored(popup));
    QVERIFY(!AntPopupMotion::isClosing(&popup));

    popup.move(120, 90);
    AntPopupMotion::show(&popup, AntPopupMotion::Placement::Top, 6);
    QTRY_COMPARE_WITH_TIMEOUT(popup.pos(), QPoint(120, 90), 500);

    AntPopupMotion::close(&popup, AntPopupMotion::Placement::Left, 8);
    QVERIFY(AntPopupMotion::isClosing(&popup));
    QTRY_VERIFY_WITH_TIMEOUT(!popup.isVisible(), 500);
    QCOMPARE(popup.pos(), QPoint(120, 90));
    QVERIFY(opacityRestored(popup));
    QVERIFY(!AntPopupMotion::isClosing(&popup));
}

void TestAntMotion::popupMotionPlacementMapping()
{
    QCOMPARE(AntPopupMotion::fromPlacement(Ant::Placement::TopLeft), AntPopupMotion::Placement::Top);
    QCOMPARE(AntPopupMotion::fromPlacement(Ant::Placement::Top), AntPopupMotion::Placement::Top);
    QCOMPARE(AntPopupMotion::fromPlacement(Ant::Placement::BottomRight), AntPopupMotion::Placement::Bottom);
    QCOMPARE(AntPopupMotion::fromPlacement(Ant::Placement::Left), AntPopupMotion::Placement::Left);
    QCOMPARE(AntPopupMotion::fromPlacement(Ant::Placement::Right), AntPopupMotion::Placement::Right);

    QCOMPARE(AntPopupMotion::fromDropdownPlacement(Ant::Placement::TopRight), AntPopupMotion::Placement::Top);
    QCOMPARE(AntPopupMotion::fromDropdownPlacement(Ant::Placement::BottomLeft), AntPopupMotion::Placement::Bottom);
    QCOMPARE(AntPopupMotion::fromDropdownPlacement(Ant::Placement::Left), AntPopupMotion::Placement::Left);
    QCOMPARE(AntPopupMotion::fromDropdownPlacement(Ant::Placement::Right), AntPopupMotion::Placement::Right);

    QCOMPARE(AntPopupMotion::fromTooltipPlacement(Ant::Placement::Left), AntPopupMotion::Placement::Left);
    QCOMPARE(AntPopupMotion::fromTooltipPlacement(Ant::Placement::Right), AntPopupMotion::Placement::Right);
    QCOMPARE(AntPopupMotion::fromTooltipPlacement(Ant::Placement::Top), AntPopupMotion::Placement::Top);
    QCOMPARE(AntPopupMotion::fromTooltipPlacement(Ant::Placement::Bottom), AntPopupMotion::Placement::Bottom);
}

void TestAntMotion::radioButtonStyleClickCreatesWave()
{
    QWidget host;
    host.resize(180, 80);

    auto* radio = new AntRadio(QStringLiteral("Option"), &host);
    radio->setButtonStyle(true);
    radio->resize(120, radio->sizeHint().height());
    radio->move(24, 24);

    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    QSignalSpy clickedSpy(radio, &AntRadio::clicked);
    QTest::mouseClick(radio, Qt::LeftButton, Qt::NoModifier, radio->rect().center());

    QCOMPARE(clickedSpy.count(), 1);
    QCOMPARE(radio->isChecked(), true);
    QTRY_VERIFY_WITH_TIMEOUT(!host.findChildren<AntWave*>().isEmpty(), 100);
    QTest::qWait(450);
    QVERIFY2(!host.findChildren<AntWave*>().isEmpty(),
             "Radio.ButtonStyle wave should use the same edge-expansion duration as AntButton");
}

void TestAntMotion::waveFollowsTargetAndStopsOnRemoval()
{
    QWidget host;
    auto* target = new QWidget(&host);
    target->setGeometry(32, 32, 90, 32);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    AntWave::trigger(target, QColor(22, 119, 255, 128));
    QPointer<AntWave> wave = host.findChild<AntWave*>();
    QVERIFY(wave && wave->testAttribute(Qt::WA_TransparentForMouseEvents));
    auto* animation = wave->findChild<QVariantAnimation*>();
    QVERIFY(animation);
    animation->pause();
    QCOMPARE(animation->duration(), 2000);
    target->resize(140, 40);
    animation->setCurrentTime(200);
    QCOMPARE(wave->geometry().center(), target->geometry().center());
    QVERIFY(wave->width() > target->width());
    QImage image(wave->size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    wave->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    const auto center = wave->rect().center();
    QCOMPARE(image.pixelColor(center).alpha(), 0);
    const int alpha = image.pixelColor(center.x(), (wave->height() - target->height()) / 2 - 3).alpha();
    QVERIFY(alpha > 0 && alpha < 26);
    delete target;
    QTRY_VERIFY(wave.isNull());
}

QTEST_MAIN(TestAntMotion)
#include "TestAntMotion.moc"
