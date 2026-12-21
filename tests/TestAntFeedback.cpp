#include <QApplication>
#include <QCoreApplication>
#include <QPainter>
#include <QTimer>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QSignalSpy>
#include <QPointer>
#include <QPixmap>
#include <QTest>

#include <limits>

#include "core/AntAnchorWatch.h"
#include "core/AntLocale.h"
#include "core/AntTheme.h"
#include "styles/AntPopupShadow_p.h"
#include "widgets/AntAlert.h"
#include "widgets/AntButton.h"
#include "widgets/AntDrawer.h"
#include "widgets/AntMessage.h"
#include "widgets/AntModal.h"
#include "widgets/AntNotification.h"
#include "widgets/AntPopconfirm.h"
#include "widgets/AntPopover.h"
#include "widgets/AntProgress.h"
#include "widgets/AntPagination.h"
#include "widgets/AntSelect.h"
#include "widgets/AntResult.h"
#include "widgets/AntSkeleton.h"
#include "widgets/AntSpin.h"
#include "widgets/AntToolTip.h"
#include "widgets/AntTour.h"
#include "widgets/AntWindow.h"

namespace
{
class ThemeModeRestorerForFeedbackTest
{
public:
    ThemeModeRestorerForFeedbackTest()
        : m_originalMode(antTheme->themeMode())
    {
    }

    ~ThemeModeRestorerForFeedbackTest()
    {
        antTheme->setThemeMode(m_originalMode);
        QCoreApplication::processEvents();
    }

private:
    Ant::ThemeMode m_originalMode;
};
} // namespace

class TestAntFeedback : public QObject
{
    Q_OBJECT
private slots:
    void feedbackMetricsAndDarkIcon();
    void tourFollowsAndFlips();
    void alert();
    void alertCachesLayoutAndScopesCloseHover();
    void overlayFocusBlurAndDismissal();
    void overlayBlurLifecycle();
    void drawerReversesDuringMotion();
    void messageHoverResumesRemainingTime();
    void notificationDismissalAndGeometry();
    void feedbackShadowsFollowPicker();
    void popoverShadowFadesAtTrigger();
    void embeddedFeedbackPanels();
    void tooltipDelaysAndTargetChanges();
    void drawer();
    void drawerCachesGeometryAndScopesAnimationUpdates();
    void message();
    void messageCachesLayoutShadowAndScopesUpdates();
    void anchorWatchDetachesOnRebind();
    void notification();
    void notificationCachesLayoutShadowAndScopesUpdates();
    void messageAndNotificationFollowAntWindowAnchor();
    void messageAndNotificationStayScopedToTheirAntWindowAnchors();
    void notificationLoadingProgressAutoCloses();
    void notificationManualProgressCanBeControlled();
    void popconfirm();
    void popconfirmReusesActionWidgetAndSkipsRebuilds();
    void popover();
    void popoverCachesLayoutAndSkipsPlacementWork();
    void progress();
    void dashboardGapPlacement();
    void progressExtremeIntegerRangeIsStable();
    void progressCachesGeometryAndScopesUpdates();
    void result();
    void resultCachesLayoutIconAndExtraGeometry();
    void skeleton();
    void skeletonCachesLayoutAndScopesShimmer();
    void spin();
    void spinCachesLayoutAndScopesAnimation();
    void tooltip();
    void tooltipCachesLayoutAndSkipsPlacementWork();
    void tour();
    void tourCachesTargetAndTooltipGeometry();
    void localeBuiltInTextsFollowLanguage();
};

void TestAntFeedback::feedbackMetricsAndDarkIcon()
{
    ThemeModeRestorerForFeedbackTest restore;
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    AntAlert alert(QStringLiteral("New message"));
    alert.setAlertType(Ant::AlertType::Info);
    alert.setShowIcon(true);
    alert.resize(570, 40);
    QCOMPARE(alert.sizeHint().height(), 40);
    alert.setDescription(QStringLiteral("You can close this window."));
    QCOMPARE(alert.sizeHint().height(), 97);
    alert.resize(alert.sizeHint());
    QImage image(alert.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    alert.render(&image);
    // The SVG must leave its transparent corners over the info background.
    QCOMPARE(image.pixelColor(25, 21), QColor(QStringLiteral("#111a2c")));
    QCOMPARE(image.pixelColor(28, 32), antTheme->tokens().colorInfo);

    AntSpin spin;
    QCOMPARE(spin.sizeHint(), QSize(20, 20));
    spin.setSize(Ant::Size::Small);
    QCOMPARE(spin.sizeHint(), QSize(14, 14));
    spin.setSize(Ant::Size::Large);
    QCOMPARE(spin.sizeHint(), QSize(32, 32));
    AntProgress line;
    QCOMPARE(line.sizeHint().height(), 14);
    line.setShowInfo(false);
    QCOMPARE(line.sizeHint().height(), 8);
}

void TestAntFeedback::tourFollowsAndFlips()
{
    QWidget host;
    host.resize(640, 420);
    QWidget target(&host);
    target.setGeometry(265, 90, 110, 32);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    AntTour tour(&host);
    tour.addStep({&target, QStringLiteral("Settings"), QStringLiteral("Choose your preferences."), Qt::AlignTop});
    tour.addStep({&target, QStringLiteral("Confirm"), {}, Qt::AlignRight});
    QSignalSpy finished(&tour, &AntTour::finished);
    tour.start();
    auto* tooltip = host.findChild<QWidget*>(QStringLiteral("AntTourTooltip"));
    QVERIFY(tooltip);
    // The preferred top side has insufficient space, so the card flips.
    QTRY_COMPARE(tooltip->y(), 132);
    target.move(265, 250);
    QTRY_COMPARE(tooltip->geometry().bottom() + 1, 240);
    tour.next();
    QTRY_COMPARE(tooltip->x(), 385);
    target.move(505, 250);
    QTRY_COMPARE(tooltip->geometry().right() + 1, 495);
    QTest::keyClick(tooltip->window(), Qt::Key_Escape);
    QCOMPARE(finished.count(), 1);
    QVERIFY(!tour.property("antTourOverlayVisible").toBool());
}

void TestAntFeedback::alert()
{
    auto* w = new AntAlert;
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->description(), QString());
    QCOMPARE(w->alertType(), Ant::AlertType::Info);
    QCOMPARE(w->showIcon(), false);
    QCOMPARE(w->isClosable(), false);
    QCOMPARE(w->isBanner(), false);

    QSignalSpy titleSpy(w, &AntAlert::titleChanged);
    w->setTitle("Warning");
    QCOMPARE(w->title(), "Warning");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy descSpy(w, &AntAlert::descriptionChanged);
    w->setDescription("Something happened");
    QCOMPARE(w->description(), "Something happened");
    QCOMPARE(descSpy.count(), 1);

    QSignalSpy typeSpy(w, &AntAlert::alertTypeChanged);
    w->setAlertType(Ant::AlertType::Warning);
    QCOMPARE(w->alertType(), Ant::AlertType::Warning);
    QCOMPARE(typeSpy.count(), 1);

    QSignalSpy iconSpy(w, &AntAlert::showIconChanged);
    w->setShowIcon(true);
    QCOMPARE(w->showIcon(), true);
    QCOMPARE(iconSpy.count(), 1);

    QSignalSpy closeSpy(w, &AntAlert::closableChanged);
    w->setClosable(true);
    QCOMPARE(w->isClosable(), true);
    QCOMPARE(closeSpy.count(), 1);

    QSignalSpy bannerSpy(w, &AntAlert::bannerChanged);
    w->setBanner(true);
    QCOMPARE(w->isBanner(), true);
    QCOMPARE(bannerSpy.count(), 1);

    auto* w2 = new AntAlert("Title");
    QCOMPARE(w2->title(), "Title");
}

void TestAntFeedback::alertCachesLayoutAndScopesCloseHover()
{
    AntAlert alert;
    alert.setTitle(QStringLiteral("Cached alert"));
    alert.setDescription(QStringLiteral("Repeated paints should reuse layout and icon pixmaps."));
    alert.setShowIcon(true);
    alert.setClosable(true);
    alert.resize(420, 96);
    alert.show();
    QVERIFY(QTest::qWaitForWindowExposed(&alert));

    alert.grab();
    const int layoutBuilds = alert.property("antAlertLayoutBuildCount").toInt();
    const int layoutHits = alert.property("antAlertLayoutCacheHitCount").toInt();
    const int iconBuilds = alert.property("antAlertIconPixmapBuildCount").toInt();
    const int iconHits = alert.property("antAlertIconPixmapCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);
    QVERIFY(iconBuilds > 0);

    alert.grab();
    QCOMPARE(alert.property("antAlertLayoutBuildCount").toInt(), layoutBuilds);
    QCOMPARE(alert.property("antAlertIconPixmapBuildCount").toInt(), iconBuilds);
    QVERIFY(alert.property("antAlertLayoutCacheHitCount").toInt() > layoutHits);
    QVERIFY(alert.property("antAlertIconPixmapCacheHitCount").toInt() > iconHits);

    auto sendMove = [&alert](const QPoint& point) {
        QMouseEvent event(QEvent::MouseMove, QPointF(point), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&alert, &event);
    };

    const int closeUpdates = alert.property("antAlertCloseRegionUpdateCount").toInt();
    sendMove(QPoint(alert.width() - 26, 22));
    QCOMPARE(alert.property("antAlertLastUpdateMode").toString(), QStringLiteral("closeHover"));
    QVERIFY(alert.property("antAlertCloseRegionUpdateCount").toInt() > closeUpdates);

    const int closeUpdatesAfterEnter = alert.property("antAlertCloseRegionUpdateCount").toInt();
    sendMove(QPoint(16, alert.height() - 12));
    QCOMPARE(alert.property("antAlertLastUpdateMode").toString(), QStringLiteral("closeHover"));
    QVERIFY(alert.property("antAlertCloseRegionUpdateCount").toInt() > closeUpdatesAfterEnter);

    const int layoutBuildsBeforeChange = alert.property("antAlertLayoutBuildCount").toInt();
    alert.setDescription(QStringLiteral("Changing content invalidates layout once and repaints the alert body."));
    QCOMPARE(alert.property("antAlertLastUpdateMode").toString(), QStringLiteral("description"));
    alert.grab();
    QVERIFY(alert.property("antAlertLayoutBuildCount").toInt() > layoutBuildsBeforeChange);
}

void TestAntFeedback::overlayFocusBlurAndDismissal()
{
    class Pattern : public QWidget
    {
    public:
        int edge = 40;

        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.fillRect(rect(), Qt::white);
            p.fillRect(0, 0, edge, height(), Qt::black);
        }
    } host;
    host.resize(720, 420);
    QLineEdit trigger(&host);
    trigger.move(120, 20);
    host.show();
    QApplication::setActiveWindow(&host);
    trigger.setFocus();
    QTRY_VERIFY(trigger.hasFocus());

    AntModal modal(&host);
    modal.setTitle(QStringLiteral("Save changes"));
    modal.setContent(QStringLiteral("Continue?"));
    modal.setMask({true, true});
    modal.setClosable(false);
    modal.setOpen(true);
    QTRY_VERIFY_WITH_TIMEOUT(modal.animationProgress() >= 1.0, 600);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    QVERIFY(modal.isAncestorOf(QApplication::focusWidget()));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Backtab);
    QVERIFY(modal.isAncestorOf(QApplication::focusWidget()));

    const auto sample = [&host](int x = 38) {
        QImage image(host.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        host.render(&image);
        return image.pixelColor(x, 80).red();
    };
    QTRY_VERIFY_WITH_TIMEOUT(sample() > 10, 1000);
    // Pixel centres are 0.5, 4.5 and 8.5 logical pixels from the edge.
    // Compare the CSS blur(4px) Gaussian step response before changing it.
    const int white = sample(80);
    QVERIFY(qAbs(sample(39) - white * 0.45) < 5);
    QVERIFY(qAbs(sample(35) - white * 0.13) < 5);
    QVERIFY(qAbs(sample(31) - white * 0.017) < 4);
    host.edge = 72;
    host.update();
    QTRY_COMPARE_WITH_TIMEOUT(sample(), 0, 1000);
    QVERIFY(qAbs(sample(71) - white * 0.45) < 5);
    modal.setMask({true, false});
    host.edge = 40;
    QCOMPARE(sample(), 0);
    QTest::mouseClick(&modal, Qt::RightButton, Qt::NoModifier, QPoint(20, 20));
    QTest::mousePress(&modal, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
    QTest::mouseRelease(&modal, Qt::LeftButton, Qt::NoModifier, modal.rect().center());
    QVERIFY(modal.isOpen());
    modal.setKeyboard(false);
    QTest::keyClick(&modal, Qt::Key_Escape);
    QVERIFY(modal.isOpen());
    modal.setKeyboard(true);
    QSignalSpy canceled(&modal, &AntModal::canceled);
    QTest::keyClick(&modal, Qt::Key_Escape);
    QCOMPARE(canceled.count(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(!modal.isVisible(), 600);
    QVERIFY(trigger.hasFocus());

    AntDrawer drawer(&host);
    drawer.setMask({false, true});
    drawer.setClosable(false);
    drawer.setBodyWidget(new QLineEdit);
    drawer.open();
    QTRY_VERIFY_WITH_TIMEOUT(drawer.maskProgress() >= 1.0, 700);
    QTRY_VERIFY_WITH_TIMEOUT(sample() > 10, 1000);
    host.edge = 72;
    host.update();
    QTRY_COMPARE_WITH_TIMEOUT(sample(), 0, 1000);
    QVERIFY(qAbs(sample(71) - white * 0.45) < 5);
    QTest::keyClick(&drawer, Qt::Key_Tab);
    QVERIFY(drawer.isAncestorOf(QApplication::focusWidget()));
    QTest::mouseClick(&drawer, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
    QVERIFY(drawer.isOpen());
    QTest::keyClick(&drawer, Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(!drawer.isVisible(), 700);
    QVERIFY(trigger.hasFocus());
}

void TestAntFeedback::overlayBlurLifecycle()
{
    struct Pattern : public QWidget
    {
        bool drawing = false;
        bool recursive = false;
        void paintEvent(QPaintEvent*) override
        {
            recursive |= drawing;
            drawing = true;
            QPainter p(this);
            p.fillRect(rect(), Qt::white);
            p.fillRect(0, 0, 40, height(), Qt::black);
            drawing = false;
        }
    } host;
    host.resize(1000, 640);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    for (int i = 0; i < 4; ++i)
    {
        auto* modal = new AntModal(&host);
        modal->setMask({true, true});
        modal->setOpen(true);
        QCoreApplication::processEvents();
        host.resize(940 + 10 * i, 600);
        QCoreApplication::processEvents();
        modal->hide();
        delete modal;

        auto* drawer = new AntDrawer(&host);
        drawer->setMask({true, true});
        drawer->open();
        QCoreApplication::processEvents();
        delete drawer;
    }
    AntDrawer last(&host);
    last.setMask({true, true});
    last.open();
    QTRY_VERIFY_WITH_TIMEOUT(last.maskProgress() == 1.0, 1000);
    auto edge = [&]() {
        QImage image(host.size(), QImage::Format_RGB32);
        host.render(&image);
        return image.pixelColor(38, 80).red();
    };
    QTRY_VERIFY_WITH_TIMEOUT(edge() > 10, 1500);
    last.setMask({true, false});
    QCOMPARE(edge(), 0);
    QVERIFY(!host.recursive);
}

void TestAntFeedback::drawerReversesDuringMotion()
{
    QWidget host;
    host.resize(540, 320);
    host.show();
    AntDrawer drawer(&host);
    QSignalSpy opened(&drawer, &AntDrawer::opened);
    QSignalSpy closed(&drawer, &AntDrawer::closed);
    drawer.open();
    drawer.close();
    QVERIFY(!drawer.isOpen());
    drawer.open();
    drawer.setDrawerWidth(240);
    host.resize(560, 330);
    QTRY_COMPARE_WITH_TIMEOUT(opened.count(), 1, 800);
    QCOMPARE(closed.count(), 0);
    QCOMPARE(drawer.currentPanelGeometry(), QRect(320, 0, 240, 330));
    QTest::mouseClick(&drawer, Qt::LeftButton, Qt::NoModifier, QPoint(12, 30));
    QTRY_COMPARE_WITH_TIMEOUT(closed.count(), 1, 800);
}

void TestAntFeedback::messageHoverResumesRemainingTime()
{
    AntMessage message;
    message.setAttribute(Qt::WA_DeleteOnClose, false);
    message.setDuration(1500);
    message.setPauseOnHover(false);
    message.setText(QStringLiteral("Saved"));
    message.show();
    QTimer* timer = message.findChild<QTimer*>(QString(), Qt::FindDirectChildrenOnly);
    QVERIFY(timer && timer->isActive());
    QTest::qWait(150);
    QEnterEvent enter(QPointF(10, 10), QPointF(10, 10), QPointF(10, 10));
    QCoreApplication::sendEvent(&message, &enter);
    message.setPauseOnHover(true);
    QVERIFY(!timer->isActive());
    message.setPauseOnHover(false);
    QVERIFY(timer->isActive());
    QVERIFY(timer->remainingTime() < 1450);
    message.setDuration(0);
    QVERIFY(!timer->isActive());
    message.hide();
}

void TestAntFeedback::notificationDismissalAndGeometry()
{
    QWidget host;
    host.resize(700, 420);
    host.show();
    QPointer<AntNotification> n = AntNotification::success(QStringLiteral("Saved"), QStringLiteral("Ready"), &host, 0);
    QTRY_VERIFY_WITH_TIMEOUT(n && n->isVisible(), 300);
    QCOMPARE(n->sizeHint(), QSize(420, 130));
    QSignalSpy clicked(n, &AntNotification::clicked);
    const QPoint close(n->width() - 53, 49);
    QTest::mousePress(n, Qt::LeftButton, Qt::NoModifier, close);
    QTest::mouseRelease(n, Qt::LeftButton, Qt::NoModifier, n->rect().center());
    QCOMPARE(clicked.count(), 0);
    QTest::mouseClick(n, Qt::LeftButton, Qt::NoModifier, n->rect().center());
    QCOMPARE(clicked.count(), 1);
    host.resize(340, 360);
    QTRY_COMPARE_WITH_TIMEOUT(n->width(), 328, 500);
    QTest::mouseClick(n, Qt::LeftButton, Qt::NoModifier, QPoint(n->width() - 53, 49));
    QTRY_VERIFY_WITH_TIMEOUT(!n, 500);
}

void TestAntFeedback::tooltipDelaysAndTargetChanges()
{
    QWidget host;
    host.resize(400, 300);
    QWidget first(&host), second(&host);
    first.setGeometry(100, 120, 60, 32);
    second.setGeometry(220, 120, 60, 32);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    AntToolTip tip;
    tip.setTitle(QStringLiteral("Save changes"));
    tip.setTarget(&first);
    tip.setOpenDelay(0);
    tip.setCloseDelay(180);
    QEnterEvent enter(QPointF(4, 4), QPointF(4, 4), QPointF(4, 4));
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(&first, &enter);
    QTRY_VERIFY_WITH_TIMEOUT(tip.isVisible(), 300);
    QCoreApplication::sendEvent(&first, &leave);
    QCoreApplication::sendEvent(&first, &enter);
    QTest::qWait(340);
    QVERIFY(tip.isVisible());
    tip.setTarget(&second);
    QVERIFY(!tip.isVisible());
    tip.showTooltip();
    QVERIFY(tip.isVisible());
    QTest::keyClick(&second, Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(!tip.isVisible(), 500);
    tip.showTooltip();
    tip.setTitle(QString());
    QTRY_VERIFY_WITH_TIMEOUT(!tip.isVisible(), 500);
}

void TestAntFeedback::drawer()
{
    auto* w = new AntDrawer;
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->placement(), Ant::Placement::Right);
    QCOMPARE(w->drawerWidth(), 378);
    QCOMPARE(w->drawerHeight(), 378);
    QCOMPARE(w->isClosable(), true);
    QCOMPARE(w->isMaskClosable(), true);
    QCOMPARE(w->isOpen(), false);

    QSignalSpy titleSpy(w, &AntDrawer::titleChanged);
    w->setTitle("Settings");
    QCOMPARE(w->title(), "Settings");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy placeSpy(w, &AntDrawer::placementChanged);
    w->setPlacement(Ant::Placement::Left);
    QCOMPARE(w->placement(), Ant::Placement::Left);
    QCOMPARE(placeSpy.count(), 1);

    QSignalSpy wSpy(w, &AntDrawer::drawerWidthChanged);
    w->setDrawerWidth(400);
    QCOMPARE(w->drawerWidth(), 400);
    QCOMPARE(wSpy.count(), 1);

    QSignalSpy hSpy(w, &AntDrawer::drawerHeightChanged);
    w->setDrawerHeight(500);
    QCOMPARE(w->drawerHeight(), 500);
    QCOMPARE(hSpy.count(), 1);

    QSignalSpy closeSpy(w, &AntDrawer::closableChanged);
    w->setClosable(false);
    QCOMPARE(w->isClosable(), false);
    QCOMPARE(closeSpy.count(), 1);

    QSignalSpy maskSpy(w, &AntDrawer::maskClosableChanged);
    w->setMaskClosable(false);
    QCOMPARE(w->isMaskClosable(), false);
    QCOMPARE(maskSpy.count(), 1);

    QSignalSpy openSpy(w, &AntDrawer::openChanged);
    w->setOpen(true);
    QCOMPARE(w->isOpen(), true);
    QCOMPARE(openSpy.count(), 1);
}

void TestAntFeedback::drawerCachesGeometryAndScopesAnimationUpdates()
{
    QWidget host;
    host.resize(480, 320);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    AntDrawer drawer(&host);
    drawer.setTitle(QStringLiteral("Drawer"));
    drawer.setDrawerWidth(220);
    drawer.setBodyWidget(new QLabel(QStringLiteral("Drawer body")));

    QSignalSpy openedSpy(&drawer, &AntDrawer::opened);
    drawer.setOpen(true);
    QTRY_COMPARE_WITH_TIMEOUT(openedSpy.count(), 1, 700);
    QVERIFY(drawer.isOpen());
    QVERIFY(drawer.property("antDrawerAnimationRegionUpdateCount").toInt() > 0);
    QVERIFY(drawer.property("antDrawerMaskRegionUpdateCount").toInt() > 0);
    QVERIFY(drawer.property("antDrawerPanelRegionUpdateCount").toInt() > 0);
    QVERIFY(drawer.property("antDrawerGeometryBuildCount").toInt() > 0);

    const int geometryHits = drawer.property("antDrawerGeometryCacheHitCount").toInt();
    (void)drawer.maskProgress();
    QVERIFY(drawer.property("antDrawerGeometryCacheHitCount").toInt() > geometryHits);

    const int panelApplies = drawer.property("antDrawerPanelGeometryApplyCount").toInt();
    const int themeSkips = drawer.property("antDrawerThemeSkipCount").toInt();
    drawer.setDrawerWidth(260);
    QVERIFY(drawer.property("antDrawerPanelGeometryApplyCount").toInt() > panelApplies);
    QVERIFY(drawer.property("antDrawerThemeSkipCount").toInt() > themeSkips);

    QSignalSpy closedSpy(&drawer, &AntDrawer::closed);
    drawer.setOpen(false);
    QTRY_COMPARE_WITH_TIMEOUT(closedSpy.count(), 1, 700);
    QVERIFY(!drawer.isOpen());
}

void TestAntFeedback::message()
{
    auto* w = new AntMessage;
    QCOMPARE(w->text(), QString());
    QCOMPARE(w->messageType(), Ant::MessageType::Info);
    QCOMPARE(w->duration(), 3000);
    QCOMPARE(w->pauseOnHover(), true);
    QCOMPARE(w->loadingAngle(), 0);

    QSignalSpy textSpy(w, &AntMessage::textChanged);
    w->setText("Saved!");
    QCOMPARE(w->text(), "Saved!");
    QCOMPARE(textSpy.count(), 1);

    QSignalSpy typeSpy(w, &AntMessage::messageTypeChanged);
    w->setMessageType(Ant::MessageType::Success);
    QCOMPARE(w->messageType(), Ant::MessageType::Success);
    QCOMPARE(typeSpy.count(), 1);

    QSignalSpy durSpy(w, &AntMessage::durationChanged);
    w->setDuration(5000);
    QCOMPARE(w->duration(), 5000);
    QCOMPARE(durSpy.count(), 1);

    QSignalSpy pauseSpy(w, &AntMessage::pauseOnHoverChanged);
    w->setPauseOnHover(false);
    QCOMPARE(w->pauseOnHover(), false);
    QCOMPARE(pauseSpy.count(), 1);
}

void TestAntFeedback::messageCachesLayoutShadowAndScopesUpdates()
{
    AntMessage message;
    message.setText(QStringLiteral("Saved"));
    message.setMessageType(Ant::MessageType::Success);

    message.grab();
    const int layoutBuilds = message.property("antMessageLayoutBuildCount").toInt();
    const int layoutHits = message.property("antMessageLayoutCacheHitCount").toInt();
    const int shadowBuilds = message.property("antMessageShadowBuildCount").toInt();
    const int shadowHits = message.property("antMessageShadowCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);
    QVERIFY(shadowBuilds > 0);

    message.grab();
    QCOMPARE(message.property("antMessageLayoutBuildCount").toInt(), layoutBuilds);
    QCOMPARE(message.property("antMessageShadowBuildCount").toInt(), shadowBuilds);
    QVERIFY(message.property("antMessageLayoutCacheHitCount").toInt() > layoutHits);
    QVERIFY(message.property("antMessageShadowCacheHitCount").toInt() > shadowHits);

    message.setMessageType(Ant::MessageType::Loading);
    QCOMPARE(message.property("antMessageLastUpdateMode").toString(), QStringLiteral("type"));
    message.show();
    QVERIFY(QTest::qWaitForWindowExposed(&message));
    const int spinnerUpdates = message.property("antMessageSpinnerRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(message.property("antMessageSpinnerRegionUpdateCount").toInt() > spinnerUpdates, 300);
    QCOMPARE(message.property("antMessageLastUpdateMode").toString(), QStringLiteral("loading"));
    message.hide();

    QWidget anchor;
    anchor.resize(480, 240);
    anchor.show();
    QVERIFY(QTest::qWaitForWindowExposed(&anchor));

    QPointer<AntMessage> first = AntMessage::success(QStringLiteral("First"), &anchor, 0, Ant::Placement::Top);
    QVERIFY(first);
    QTRY_VERIFY_WITH_TIMEOUT(first->isVisible(), 300);
    QTest::qWait(260);
    const int firstRelayoutSkips = first->property("antMessageRelayoutSkipCount").toInt();

    QPointer<AntMessage> second = AntMessage::info(QStringLiteral("Second"), &anchor, 0, Ant::Placement::Top);
    QVERIFY(second);
    QTRY_VERIFY_WITH_TIMEOUT(second->isVisible(), 300);
    QVERIFY(first->property("antMessageRelayoutSkipCount").toInt() > firstRelayoutSkips);

    first->setText(QStringLiteral("Saved changes. ").repeated(8));
    const QSize wide = first->sizeHint();
    anchor.resize(240, 240);
    QTRY_VERIFY_WITH_TIMEOUT(first->width() < wide.width(), 500);
    QVERIFY(first->height() > wide.height());
    anchor.resize(480, 240);
    QTRY_COMPARE_WITH_TIMEOUT(first->size(), wide, 500);

    if (second)
    {
        second->close();
    }
    if (first)
    {
        first->close();
    }
}

void TestAntFeedback::anchorWatchDetachesOnRebind()
{
    QWidget window;
    auto* oldAnchor = new QWidget(&window);
    auto* currentAnchor = new QWidget(&window);
    QObject filter;
    int calls = 0;
    AntAnchorWatch watch;
    watch.set(oldAnchor, &filter, [&]() { ++calls; });
    watch.set(currentAnchor, &filter, [&]() { ++calls; });
    delete oldAnchor;
    QCOMPARE(calls, 0);
    QCOMPARE(watch.anchor(), currentAnchor);
    delete currentAnchor;
    QCOMPARE(calls, 1);
    QVERIFY(!watch.isValid());
    auto* detached = new QWidget(&window);
    watch.set(detached, &filter, [&]() { ++calls; });
    watch.clear();
    delete detached;
    QCOMPARE(calls, 1);
}

void TestAntFeedback::notification()
{
    auto* w = new AntNotification;
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->description(), QString());
    QCOMPARE(w->notificationType(), Ant::MessageType::Info);
    QCOMPARE(w->placement(), Ant::Placement::TopRight);
    QCOMPARE(w->duration(), 4500);
    QCOMPARE(w->pauseOnHover(), true);
    QCOMPARE(w->showProgress(), false);
    QCOMPARE(w->progressMode(), AntNotification::ProgressMode::Countdown);
    QCOMPARE(w->progress(), 0);
    QCOMPARE(w->isClosable(), true);
    QCOMPARE(w->iconVisible(), true);
    QCOMPARE(w->spinnerAngle(), 0);
    QVERIFY(qFuzzyCompare(w->progressRatio(), 1.0));

    QSignalSpy titleSpy(w, &AntNotification::titleChanged);
    w->setTitle("Update");
    QCOMPARE(w->title(), "Update");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy descSpy(w, &AntNotification::descriptionChanged);
    w->setDescription("New version available");
    QCOMPARE(w->description(), "New version available");
    QCOMPARE(descSpy.count(), 1);

    QSignalSpy typeSpy(w, &AntNotification::notificationTypeChanged);
    w->setNotificationType(Ant::MessageType::Warning);
    QCOMPARE(w->notificationType(), Ant::MessageType::Warning);
    QCOMPARE(typeSpy.count(), 1);

    QSignalSpy iconSpy(w, &AntNotification::iconVisibleChanged);
    w->setIconVisible(false);
    QCOMPARE(w->iconVisible(), false);
    QCOMPARE(iconSpy.count(), 1);

    QSignalSpy placeSpy(w, &AntNotification::placementChanged);
    w->setPlacement(Ant::Placement::BottomLeft);
    QCOMPARE(w->placement(), Ant::Placement::BottomLeft);
    QCOMPARE(placeSpy.count(), 1);

    // M2: notification does not support the left/right slide-in values.
    w->setPlacement(Ant::Placement::Left);
    QCOMPARE(w->placement(), Ant::Placement::BottomLeft);
    w->setPlacement(Ant::Placement::Right);
    QCOMPARE(w->placement(), Ant::Placement::BottomLeft);
    QCOMPARE(placeSpy.count(), 1);

    QSignalSpy durSpy(w, &AntNotification::durationChanged);
    w->setDuration(6000);
    QCOMPARE(w->duration(), 6000);
    QCOMPARE(durSpy.count(), 1);

    QSignalSpy progressSpy(w, &AntNotification::showProgressChanged);
    w->setShowProgress(true);
    QCOMPARE(w->showProgress(), true);
    QCOMPARE(progressSpy.count(), 1);

    QSignalSpy progressModeSpy(w, &AntNotification::progressModeChanged);
    w->setProgressMode(AntNotification::ProgressMode::Manual);
    QCOMPARE(w->progressMode(), AntNotification::ProgressMode::Manual);
    QCOMPARE(progressModeSpy.count(), 1);

    QSignalSpy manualProgressSpy(w, &AntNotification::progressChanged);
    w->setProgress(42);
    QCOMPARE(w->progress(), 42);
    QCOMPARE(qRound(w->progressRatio() * 100.0), 42);
    QCOMPARE(manualProgressSpy.count(), 1);

    QSignalSpy closeSpy(w, &AntNotification::closableChanged);
    w->setClosable(false);
    QCOMPARE(w->isClosable(), false);
    QCOMPARE(closeSpy.count(), 1);
}

void TestAntFeedback::notificationCachesLayoutShadowAndScopesUpdates()
{
    AntNotification notification;
    notification.setTitle(QStringLiteral("Cached notice"));
    notification.setDescription(QStringLiteral("Repeated paints should reuse notification layout and soft shadow."));
    notification.setNotificationType(Ant::MessageType::Success);
    notification.setDuration(1200);
    // Countdown painting must run even if the platform places the cursor over the window.
    notification.setPauseOnHover(false);
    notification.setShowProgress(true);
    notification.resize(notification.sizeHint());

    notification.grab();
    const int layoutBuilds = notification.property("antNotificationLayoutBuildCount").toInt();
    const int layoutHits = notification.property("antNotificationLayoutCacheHitCount").toInt();
    const int shadowBuilds = notification.property("antNotificationShadowBuildCount").toInt();
    const int shadowHits = notification.property("antNotificationShadowCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);
    QVERIFY(shadowBuilds > 0);

    notification.grab();
    QCOMPARE(notification.property("antNotificationShadowBuildCount").toInt(), shadowBuilds);
    QVERIFY(notification.property("antNotificationLayoutCacheHitCount").toInt() > layoutHits);
    QVERIFY(notification.property("antNotificationShadowCacheHitCount").toInt() > shadowHits);

    notification.show();
    QVERIFY(QTest::qWaitForWindowExposed(&notification));

    const int progressUpdates = notification.property("antNotificationProgressRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(notification.property("antNotificationProgressRegionUpdateCount").toInt() > progressUpdates,
                             250);
    QCOMPARE(notification.property("antNotificationLastUpdateMode").toString(), QStringLiteral("progress"));

    QEnterEvent enter(QPointF(10, 10), QPointF(10, 10), QPointF(10, 10));
    QCoreApplication::sendEvent(&notification, &enter);
    notification.setPauseOnHover(true);
    const qreal paused = notification.progressRatio();
    QTest::qWait(70);
    QCOMPARE(notification.progressRatio(), paused);
    notification.setPauseOnHover(false);
    QTRY_VERIFY_WITH_TIMEOUT(notification.progressRatio() < paused, 250);

    notification.setNotificationType(Ant::MessageType::Loading);
    const int spinnerUpdates = notification.property("antNotificationSpinnerRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(notification.property("antNotificationSpinnerRegionUpdateCount").toInt() > spinnerUpdates,
                             300);

    auto sendMove = [&notification](const QPoint& point) {
        QMouseEvent event(QEvent::MouseMove, QPointF(point), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&notification, &event);
    };

    const int closeUpdates = notification.property("antNotificationCloseRegionUpdateCount").toInt();
    sendMove(QPoint(notification.width() - 52, 42));
    QCOMPARE(notification.property("antNotificationLastUpdateMode").toString(), QStringLiteral("closeHover"));
    QVERIFY(notification.property("antNotificationCloseRegionUpdateCount").toInt() > closeUpdates);

    const int closeUpdatesAfterEnter = notification.property("antNotificationCloseRegionUpdateCount").toInt();
    sendMove(QPoint(24, notification.height() - 20));
    QCOMPARE(notification.property("antNotificationLastUpdateMode").toString(), QStringLiteral("closeHover"));
    QVERIFY(notification.property("antNotificationCloseRegionUpdateCount").toInt() > closeUpdatesAfterEnter);
    notification.hide();

    QWidget anchor;
    anchor.resize(520, 360);
    anchor.show();
    QVERIFY(QTest::qWaitForWindowExposed(&anchor));

    QPointer<AntNotification> first =
        AntNotification::info(QStringLiteral("First"), QStringLiteral("Cached stack"), &anchor, 0);
    QVERIFY(first);
    QTRY_VERIFY_WITH_TIMEOUT(first->isVisible(), 300);
    QTest::qWait(260);
    const int relayoutSkips = first->property("antNotificationRelayoutSkipCount").toInt();

    QPointer<AntNotification> second =
        AntNotification::info(QStringLiteral("Second"), QStringLiteral("Cached stack"), &anchor, 0);
    QVERIFY(second);
    QTRY_VERIFY_WITH_TIMEOUT(second->isVisible(), 300);
    QVERIFY(first->property("antNotificationRelayoutSkipCount").toInt() > relayoutSkips);

    if (second)
    {
        second->close();
    }
    if (first)
    {
        first->close();
    }
}

void TestAntFeedback::messageAndNotificationFollowAntWindowAnchor()
{
    AntWindow hiddenHost;
    hiddenHost.resize(520, 340);

    QPointer<AntMessage> hiddenMessage =
        AntMessage::success(QStringLiteral("Hidden"), &hiddenHost, 0, Ant::Placement::Top);
    QVERIFY(hiddenMessage);
    QCOMPARE(hiddenMessage->property("antMessageSuppressedForHiddenAnchor").toBool(), true);
    QVERIFY(!hiddenMessage->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(hiddenMessage.isNull(), 300);

    QPointer<AntNotification> hiddenNotification =
        AntNotification::success(QStringLiteral("Hidden"),
                                 QStringLiteral("Host is not visible"),
                                 &hiddenHost,
                                 0,
                                 Ant::Placement::TopRight);
    QVERIFY(hiddenNotification);
    QCOMPARE(hiddenNotification->property("antNotificationSuppressedForHiddenAnchor").toBool(), true);
    QVERIFY(!hiddenNotification->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(hiddenNotification.isNull(), 300);

    AntWindow host;
    host.resize(520, 340);
    host.move(160, 160);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    QPointer<AntMessage> message =
        AntMessage::success(QStringLiteral("Saved"), &host, 0, Ant::Placement::Top);
    QPointer<AntNotification> notification =
        AntNotification::success(QStringLiteral("Saved"),
                                 QStringLiteral("Moved with host"),
                                 &host,
                                 0,
                                 Ant::Placement::TopRight);
    QVERIFY(message);
    QVERIFY(notification);
    QTRY_VERIFY_WITH_TIMEOUT(message->isVisible(), 300);
    QTRY_VERIFY_WITH_TIMEOUT(notification->isVisible(), 300);
    QTest::qWait(260);

    const QPoint hostGlobalBefore = host.mapToGlobal(QPoint(0, 0));
    const QPoint messagePosBefore = message->pos();
    const QPoint notificationPosBefore = notification->pos();

    host.move(host.pos() + QPoint(48, 32));
    QTRY_VERIFY_WITH_TIMEOUT(host.mapToGlobal(QPoint(0, 0)) != hostGlobalBefore, 300);
    const QPoint delta = host.mapToGlobal(QPoint(0, 0)) - hostGlobalBefore;

    QTRY_COMPARE_WITH_TIMEOUT(message->pos(), messagePosBefore + delta, 500);
    QTRY_COMPARE_WITH_TIMEOUT(notification->pos(), notificationPosBefore + delta, 500);

    if (notification)
    {
        notification->close();
    }
    if (message)
    {
        message->close();
    }
}

void TestAntFeedback::messageAndNotificationStayScopedToTheirAntWindowAnchors()
{
    AntWindow firstHost;
    AntWindow secondHost;
    firstHost.resize(460, 320);
    secondHost.resize(460, 320);
    firstHost.move(120, 120);
    secondHost.move(640, 180);
    firstHost.show();
    secondHost.show();
    QVERIFY(QTest::qWaitForWindowExposed(&firstHost));
    QVERIFY(QTest::qWaitForWindowExposed(&secondHost));

    QPointer<AntMessage> firstMessage =
        AntMessage::success(QStringLiteral("First saved"), &firstHost, 0, Ant::Placement::Top);
    QPointer<AntNotification> firstNotification =
        AntNotification::success(QStringLiteral("First"),
                                 QStringLiteral("First host notice"),
                                 &firstHost,
                                 0,
                                 Ant::Placement::TopRight);
    QPointer<AntMessage> secondMessage =
        AntMessage::success(QStringLiteral("Second saved"), &secondHost, 0, Ant::Placement::Top);
    QPointer<AntNotification> secondNotification =
        AntNotification::success(QStringLiteral("Second"),
                                 QStringLiteral("Second host notice"),
                                 &secondHost,
                                 0,
                                 Ant::Placement::TopRight);

    QVERIFY(firstMessage);
    QVERIFY(firstNotification);
    QVERIFY(secondMessage);
    QVERIFY(secondNotification);
    QTRY_VERIFY_WITH_TIMEOUT(firstMessage->isVisible(), 300);
    QTRY_VERIFY_WITH_TIMEOUT(firstNotification->isVisible(), 300);
    QTRY_VERIFY_WITH_TIMEOUT(secondMessage->isVisible(), 300);
    QTRY_VERIFY_WITH_TIMEOUT(secondNotification->isVisible(), 300);
    QTest::qWait(260);

    const QPoint firstGlobalBefore = firstHost.mapToGlobal(QPoint(0, 0));
    const QPoint secondGlobalBefore = secondHost.mapToGlobal(QPoint(0, 0));
    const QPoint firstMessageBefore = firstMessage->pos();
    const QPoint firstNotificationBefore = firstNotification->pos();
    const QPoint secondMessageBefore = secondMessage->pos();
    const QPoint secondNotificationBefore = secondNotification->pos();

    firstHost.move(firstHost.pos() + QPoint(42, 28));
    QTRY_VERIFY_WITH_TIMEOUT(firstHost.mapToGlobal(QPoint(0, 0)) != firstGlobalBefore, 300);
    const QPoint delta = firstHost.mapToGlobal(QPoint(0, 0)) - firstGlobalBefore;

    QTRY_COMPARE_WITH_TIMEOUT(firstMessage->pos(), firstMessageBefore + delta, 500);
    QTRY_COMPARE_WITH_TIMEOUT(firstNotification->pos(), firstNotificationBefore + delta, 500);
    QCOMPARE(secondHost.mapToGlobal(QPoint(0, 0)), secondGlobalBefore);
    QCOMPARE(secondMessage->pos(), secondMessageBefore);
    QCOMPARE(secondNotification->pos(), secondNotificationBefore);

    if (secondNotification)
    {
        secondNotification->close();
    }
    if (secondMessage)
    {
        secondMessage->close();
    }
    if (firstNotification)
    {
        firstNotification->close();
    }
    if (firstMessage)
    {
        firstMessage->close();
    }
}

void TestAntFeedback::notificationLoadingProgressAutoCloses()
{
    QWidget anchor;
    anchor.resize(480, 320);
    anchor.show();
    QVERIFY(QTest::qWaitForWindowExposed(&anchor));

    QPointer<AntNotification> notification = AntNotification::open(QStringLiteral("Loading"),
                                                                    QStringLiteral("Processing request"),
                                                                    Ant::MessageType::Loading,
                                                                    &anchor,
                                                                    600,
                                                                    Ant::Placement::TopRight);
    QVERIFY(notification);
    notification->setPauseOnHover(false);
    notification->setShowProgress(true);

    QTRY_VERIFY_WITH_TIMEOUT(notification && notification->isVisible(), 300);
    QCOMPARE(notification->notificationType(), Ant::MessageType::Loading);
    QCOMPARE(notification->showProgress(), true);
    QVERIFY(notification->progressRatio() <= 1.0);
    QTRY_VERIFY_WITH_TIMEOUT(notification && notification->progressRatio() < 0.98, 350);
    QTRY_VERIFY_WITH_TIMEOUT(notification.isNull(), 1600);
}

void TestAntFeedback::notificationManualProgressCanBeControlled()
{
    AntNotification notification;
    notification.setTitle(QStringLiteral("Download"));
    notification.setDescription(QStringLiteral("Preparing file"));
    notification.setDuration(0);
    notification.setProgress(25);
    QCOMPARE(notification.progressMode(), AntNotification::ProgressMode::Manual);
    QCOMPARE(notification.showProgress(), true);
    QCOMPARE(notification.progress(), 25);
    QCOMPARE(qRound(notification.progressRatio() * 100.0), 25);

    notification.resize(notification.sizeHint());
    notification.grab();
    const int layoutBuilds = notification.property("antNotificationLayoutBuildCount").toInt();
    const int progressUpdates = notification.property("antNotificationProgressRegionUpdateCount").toInt();

    QSignalSpy progressSpy(&notification, &AntNotification::progressChanged);
    notification.setProgress(160);
    QCOMPARE(notification.progress(), 100);
    QCOMPARE(qRound(notification.progressRatio() * 100.0), 100);
    QCOMPARE(progressSpy.count(), 1);
    QCOMPARE(notification.property("antNotificationLastUpdateMode").toString(), QStringLiteral("manualProgress"));
    QVERIFY(notification.property("antNotificationProgressRegionUpdateCount").toInt() > progressUpdates);

    notification.grab();
    QCOMPARE(notification.property("antNotificationLayoutBuildCount").toInt(), layoutBuilds);

    notification.setProgress(-8);
    QCOMPARE(notification.progress(), 0);
    QCOMPARE(qRound(notification.progressRatio() * 100.0), 0);

    QWidget anchor;
    anchor.resize(480, 320);
    anchor.show();
    QVERIFY(QTest::qWaitForWindowExposed(&anchor));

    QPointer<AntNotification> download =
        AntNotification::progress(QStringLiteral("Downloading"),
                                  QStringLiteral("Downloaded 32 / 100 MB"),
                                  32,
                                  &anchor,
                                  Ant::Placement::TopRight);
    QVERIFY(download);
    QTRY_VERIFY_WITH_TIMEOUT(download && download->isVisible(), 300);
    QCOMPARE(download->notificationType(), Ant::MessageType::Loading);
    QCOMPARE(download->duration(), 0);
    QCOMPARE(download->progressMode(), AntNotification::ProgressMode::Manual);
    QCOMPARE(download->showProgress(), true);
    QCOMPARE(download->progress(), 32);
    QCOMPARE(qRound(download->progressRatio() * 100.0), 32);

    download->setProgress(78);
    QCOMPARE(download->progress(), 78);
    QCOMPARE(download->property("antNotificationLastUpdateMode").toString(), QStringLiteral("manualProgress"));
    download->close();
}

void TestAntFeedback::popconfirm()
{
    auto* w = new AntPopconfirm;
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->description(), QString());
    QCOMPARE(w->okText(), QStringLiteral("OK"));
    QCOMPARE(w->cancelText(), QStringLiteral("Cancel"));
    QCOMPARE(w->showCancel(), true);
    QCOMPARE(w->isDisabled(), false);
    QCOMPARE(w->isOpen(), false);

    QSignalSpy titleSpy(w, &AntPopconfirm::titleChanged);
    w->setTitle("Are you sure?");
    QCOMPARE(w->title(), "Are you sure?");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy descSpy(w, &AntPopconfirm::descriptionChanged);
    w->setDescription("This cannot be undone");
    QCOMPARE(w->description(), "This cannot be undone");
    QCOMPARE(descSpy.count(), 1);

    QSignalSpy okSpy(w, &AntPopconfirm::okTextChanged);
    w->setOkText("Yes");
    QCOMPARE(w->okText(), "Yes");
    QCOMPARE(okSpy.count(), 1);

    QSignalSpy cancelSpy(w, &AntPopconfirm::cancelTextChanged);
    w->setCancelText("No");
    QCOMPARE(w->cancelText(), "No");
    QCOMPARE(cancelSpy.count(), 1);

    QSignalSpy showSpy(w, &AntPopconfirm::showCancelChanged);
    w->setShowCancel(false);
    QCOMPARE(w->showCancel(), false);
    QCOMPARE(showSpy.count(), 1);

    auto* target = new QWidget;
    target->resize(80, 32);
    w->setTarget(target);
    QCOMPARE(w->target(), target);

    QSignalSpy disSpy(w, &AntPopconfirm::disabledChanged);
    w->setDisabled(true);
    QCOMPARE(w->isDisabled(), true);
    QCOMPARE(disSpy.count(), 1);
    w->setOpen(true);
    QCOMPARE(w->isOpen(), false);
    QTest::mouseClick(target, Qt::LeftButton);
    QCOMPARE(w->isOpen(), false);
}

void TestAntFeedback::popconfirmReusesActionWidgetAndSkipsRebuilds()
{
    AntPopconfirm popconfirm;
    auto* popover = popconfirm.findChild<AntPopover*>();
    QVERIFY(popover != nullptr);
    QWidget* actionWidget = popover->actionWidget();
    QVERIFY(actionWidget != nullptr);
    auto* cancelButton = actionWidget->findChild<AntButton*>(QStringLiteral("AntPopconfirmCancelButton"));
    auto* okButton = actionWidget->findChild<AntButton*>(QStringLiteral("AntPopconfirmOkButton"));
    QVERIFY(cancelButton != nullptr);
    QVERIFY(okButton != nullptr);

    const int initialBuilds = popconfirm.property("antPopconfirmActionBuildCount").toInt();
    const int initialAttaches = popconfirm.property("antPopconfirmActionAttachCount").toInt();
    QVERIFY(initialBuilds > 0);
    QCOMPARE(initialAttaches, 1);

    popconfirm.setOkText(QStringLiteral("Proceed"));
    QCOMPARE(popover->actionWidget(), actionWidget);
    QCOMPARE(actionWidget->findChild<AntButton*>(QStringLiteral("AntPopconfirmOkButton")), okButton);
    QCOMPARE(okButton->text(), QStringLiteral("Proceed"));
    QCOMPARE(popconfirm.property("antPopconfirmActionBuildCount").toInt(), initialBuilds);
    QCOMPARE(popconfirm.property("antPopconfirmActionAttachCount").toInt(), initialAttaches);
    QVERIFY(popconfirm.property("antPopconfirmActionSyncApplyCount").toInt() > 1);

    popconfirm.setCancelText(QStringLiteral("Back"));
    QCOMPARE(popover->actionWidget(), actionWidget);
    QCOMPARE(actionWidget->findChild<AntButton*>(QStringLiteral("AntPopconfirmCancelButton")), cancelButton);
    QCOMPARE(cancelButton->text(), QStringLiteral("Back"));
    QCOMPARE(popconfirm.property("antPopconfirmActionBuildCount").toInt(), initialBuilds);

    popconfirm.setShowCancel(false);
    QCOMPARE(popover->actionWidget(), actionWidget);
    QCOMPARE(actionWidget->findChild<AntButton*>(QStringLiteral("AntPopconfirmCancelButton")), cancelButton);
    QVERIFY(!cancelButton->isVisibleTo(actionWidget));
    QCOMPARE(popconfirm.property("antPopconfirmActionBuildCount").toInt(), initialBuilds);

    popconfirm.setShowCancel(true);
    QCOMPARE(popover->actionWidget(), actionWidget);
    QCOMPARE(actionWidget->findChild<AntButton*>(QStringLiteral("AntPopconfirmCancelButton")), cancelButton);
    QVERIFY(cancelButton->isVisibleTo(actionWidget));
    QCOMPARE(popconfirm.property("antPopconfirmActionBuildCount").toInt(), initialBuilds);

    popconfirm.setTitle(QStringLiteral("Delete?"));
    popconfirm.setDescription(QStringLiteral("This operation cannot be undone."));
    QVERIFY(popconfirm.property("antPopconfirmContentSyncApplyCount").toInt() >= 2);
    QCOMPARE(popconfirm.property("antPopconfirmLastSyncMode").toString(), QStringLiteral("content"));
}

void TestAntFeedback::popover()
{
    auto* w = new AntPopover;
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->titleIconType(), Ant::IconType::None);
    QCOMPARE(w->content(), QString());
    QCOMPARE(w->placement(), Ant::Placement::Top);
    QCOMPARE(w->renderPlacement(), Ant::Placement::Top);
    QCOMPARE(w->trigger(), Ant::PopoverTrigger::Hover);
    QCOMPARE(w->arrowVisible(), true);
    QCOMPARE(w->isOpen(), false);

    QSignalSpy titleSpy(w, &AntPopover::titleChanged);
    w->setTitle("Popover Title");
    QCOMPARE(w->title(), "Popover Title");
    QCOMPARE(titleSpy.count(), 1);

    w->setTitleIconType(Ant::IconType::ExclamationCircle);
    QCOMPARE(w->titleIconType(), Ant::IconType::ExclamationCircle);

    QSignalSpy contentSpy(w, &AntPopover::contentChanged);
    w->setContent("Popover content");
    QCOMPARE(w->content(), "Popover content");
    QCOMPARE(contentSpy.count(), 1);

    QSignalSpy placeSpy(w, &AntPopover::placementChanged);
    w->setPlacement(Ant::Placement::Bottom);
    QCOMPARE(w->placement(), Ant::Placement::Bottom);
    QCOMPARE(w->renderPlacement(), Ant::Placement::Bottom);
    QCOMPARE(placeSpy.count(), 1);

    QSignalSpy trigSpy(w, &AntPopover::triggerChanged);
    w->setTrigger(Ant::PopoverTrigger::Click);
    QCOMPARE(w->trigger(), Ant::PopoverTrigger::Click);
    QCOMPARE(trigSpy.count(), 1);

    QSignalSpy arrowSpy(w, &AntPopover::arrowVisibleChanged);
    w->setArrowVisible(false);
    QCOMPARE(w->arrowVisible(), false);
    QCOMPARE(arrowSpy.count(), 1);

    QSignalSpy openSpy(w, &AntPopover::openChanged);
    w->setOpen(true);
    QCOMPARE(w->isOpen(), true);
    QCOMPARE(openSpy.count(), 1);
}

void TestAntFeedback::popoverCachesLayoutAndSkipsPlacementWork()
{
    QWidget host;
    host.resize(520, 320);

    QWidget target(&host);
    target.resize(120, 32);
    target.move(180, 92);

    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    AntPopover popover;
    popover.setTarget(&target);
    popover.setTrigger(Ant::PopoverTrigger::Click);
    popover.setPlacement(Ant::Placement::Bottom);
    popover.setTitle(QStringLiteral("Cached popover"));
    popover.setTitleIconType(Ant::IconType::InfoCircle);
    popover.setContent(QStringLiteral("Repeated paints and target events should reuse popup geometry."));

    auto* action = new QWidget;
    action->setFixedSize(92, 28);
    popover.setActionWidget(action);
    popover.setOpen(true);
    QTRY_VERIFY_WITH_TIMEOUT(popover.isVisible(), 300);

    popover.grab();
    const int layoutBuilds = popover.property("antPopoverLayoutBuildCount").toInt();
    const int layoutHits = popover.property("antPopoverLayoutCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);

    popover.grab();
    QCOMPARE(popover.property("antPopoverLayoutBuildCount").toInt(), layoutBuilds);
    QVERIFY(popover.property("antPopoverLayoutCacheHitCount").toInt() > layoutHits);

    const int resolveSkips = popover.property("antPopoverPositionResolveSkipCount").toInt();
    const int sizeSkips = popover.property("antPopoverSizeSkipCount").toInt();
    QMoveEvent moveEvent(target.pos(), target.pos());
    QCoreApplication::sendEvent(&target, &moveEvent);
    QVERIFY(popover.property("antPopoverPositionResolveSkipCount").toInt() > resolveSkips);
    QVERIFY(popover.property("antPopoverSizeSkipCount").toInt() > sizeSkips);
    const int positionSkips = popover.property("antPopoverPositionSkipCount").toInt();
    QMoveEvent repeatedMoveEvent(target.pos(), target.pos());
    QCoreApplication::sendEvent(&target, &repeatedMoveEvent);
    QVERIFY(popover.property("antPopoverPositionSkipCount").toInt() > positionSkips);

    const int buildsBeforeContentChange = popover.property("antPopoverLayoutBuildCount").toInt();
    popover.setContent(QStringLiteral("Changing content invalidates the cached layout exactly through the content path."));
    QCOMPARE(popover.property("antPopoverLastUpdateMode").toString(), QStringLiteral("content"));
    popover.grab();
    QVERIFY(popover.property("antPopoverLayoutBuildCount").toInt() > buildsBeforeContentChange);

    popover.setOpen(false);
}

void TestAntFeedback::progress()
{
    auto* w = new AntProgress;
    QCOMPARE(w->percent(), 0);
    QCOMPARE(w->minimum(), 0);
    QCOMPARE(w->maximum(), 100);
    QCOMPARE(w->value(), 0);
    QCOMPARE(w->textVisible(), true);
    QCOMPARE(w->progressType(), Ant::ProgressType::Line);
    QCOMPARE(w->status(), Ant::ProgressStatus::Normal);
    QCOMPARE(w->showInfo(), true);
    QCOMPARE(w->strokeWidth(), 8);
    QCOMPARE(w->circleSize(), 120);

    QSignalSpy pctSpy(w, &AntProgress::percentChanged);
    w->setPercent(50);
    QCOMPARE(w->percent(), 50);
    QCOMPARE(w->value(), 50);
    QCOMPARE(pctSpy.count(), 1);

    w->setRange(10, 110);
    QCOMPARE(w->minimum(), 10);
    QCOMPARE(w->maximum(), 110);

    QSignalSpy valueSpy(w, &AntProgress::valueChanged);
    w->setValue(60);
    QCOMPARE(w->value(), 60);
    QCOMPARE(w->percent(), 50);
    QCOMPARE(valueSpy.count(), 1);

    QSignalSpy typeSpy(w, &AntProgress::progressTypeChanged);
    w->setProgressType(Ant::ProgressType::Circle);
    QCOMPARE(w->progressType(), Ant::ProgressType::Circle);
    QCOMPARE(typeSpy.count(), 1);

    QSignalSpy statusSpy(w, &AntProgress::statusChanged);
    w->setStatus(Ant::ProgressStatus::Success);
    QCOMPARE(w->status(), Ant::ProgressStatus::Success);
    QCOMPARE(statusSpy.count(), 1);

    QSignalSpy infoSpy(w, &AntProgress::showInfoChanged);
    w->setTextVisible(false);
    QCOMPARE(w->showInfo(), false);
    QCOMPARE(w->textVisible(), false);
    QCOMPARE(infoSpy.count(), 1);

    w->reset();
    QCOMPARE(w->value(), 10);
    QCOMPARE(w->percent(), 0);

    QSignalSpy strokeSpy(w, &AntProgress::strokeWidthChanged);
    w->setStrokeWidth(12);
    QCOMPARE(w->strokeWidth(), 12);
    QCOMPARE(strokeSpy.count(), 1);

    QSignalSpy circleSpy(w, &AntProgress::circleSizeChanged);
    w->setCircleSize(160);
    QCOMPARE(w->circleSize(), 160);
    QCOMPARE(circleSpy.count(), 1);
}

void TestAntFeedback::dashboardGapPlacement()
{
    AntProgress gauge;
    gauge.setProgressType(Ant::ProgressType::Dashboard);
    gauge.setLayoutDirection(Qt::LeftToRight);
    gauge.setShowInfo(false);
    gauge.setPercent(100);
    gauge.resize(120, 120);
    QCOMPARE(gauge.gapDegree(), 75);
    QCOMPARE(gauge.gapPlacement(), Ant::EdgePlacement::Bottom);
    QSignalSpy placement(&gauge, &AntProgress::gapPlacementChanged);
    QSignalSpy degree(&gauge, &AntProgress::gapDegreeChanged);
    const auto render = [&]() {
        QImage image(gauge.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        gauge.render(&image);
        return image;
    };
    const auto bottom = render();
    // Sample the center of the default 6% circular stroke.
    const auto gap = bottom.pixel(60, 116);
    const auto stroke = bottom.pixel(60, 4);
    QVERIFY(gap != stroke);
    gauge.setGapPlacement(Ant::EdgePlacement::Top);
    QCOMPARE(render().pixel(60, 4), gap);
    gauge.setGapPlacement(Ant::EdgePlacement::Start);
    QCOMPARE(render().pixel(4, 60), gap);
    gauge.setLayoutDirection(Qt::RightToLeft);
    QCOMPARE(render().pixel(116, 60), gap);
    gauge.setGapPlacement(Ant::EdgePlacement::End);
    gauge.setGapPlacement(Ant::EdgePlacement::End);
    QCOMPARE(render().pixel(4, 60), gap);
    QCOMPARE(placement.count(), 3);
    gauge.setGapDegree(360);
    QCOMPARE(gauge.gapDegree(), 295);
    gauge.setGapDegree(-1);
    QCOMPARE(gauge.gapDegree(), 0);
    QCOMPARE(render().pixel(4, 60), stroke);
    QCOMPARE(degree.count(), 2);
    gauge.setProgressType(Ant::ProgressType::Circle);
    gauge.setGapDegree(90);
    QCOMPARE(render().pixel(4, 60), stroke);
}

void TestAntFeedback::progressExtremeIntegerRangeIsStable()
{
    const int minimum = std::numeric_limits<int>::min();
    const int maximum = std::numeric_limits<int>::max();

    AntProgress progress;
    QSignalSpy rangeSpy(&progress, &AntProgress::rangeChanged);
    progress.setRange(minimum, maximum);
    QCOMPARE(rangeSpy.count(), 1);
    QCOMPARE(progress.minimum(), minimum);
    QCOMPARE(progress.maximum(), maximum);
    QCOMPARE(progress.value(), 0);
    QCOMPARE(progress.percent(), 50);

    QSignalSpy valueSpy(&progress, &AntProgress::valueChanged);
    QSignalSpy percentSpy(&progress, &AntProgress::percentChanged);
    progress.setValue(maximum);
    QCOMPARE(progress.value(), maximum);
    QCOMPARE(progress.percent(), 100);

    progress.setPercent(50);
    QCOMPARE(progress.value(), 0);
    QCOMPARE(progress.percent(), 50);

    progress.setPercent(maximum);
    QCOMPARE(progress.value(), maximum);
    QCOMPARE(progress.percent(), 100);

    progress.setPercent(minimum);
    QCOMPARE(progress.value(), minimum);
    QCOMPARE(progress.percent(), 0);
    QCOMPARE(valueSpy.count(), 4);
    QCOMPARE(percentSpy.count(), 4);

    progress.setPercent(50);
    progress.resize(260, progress.sizeHint().height());
    QPixmap lineImage(progress.size());
    lineImage.fill(Qt::transparent);
    progress.render(&lineImage);
    QVERIFY(!lineImage.isNull());

    progress.setProgressType(Ant::ProgressType::Circle);
    progress.resize(progress.sizeHint());
    QPixmap circleImage(progress.size());
    circleImage.fill(Qt::transparent);
    progress.render(&circleImage);
    QVERIFY(!circleImage.isNull());
}

void TestAntFeedback::progressCachesGeometryAndScopesUpdates()
{
    AntProgress progress;
    progress.resize(320, 40);
    progress.show();
    QVERIFY(QTest::qWaitForWindowExposed(&progress));

    progress.grab();
    const int layoutBuilds = progress.property("antProgressLayoutBuildCount").toInt();
    const int layoutHits = progress.property("antProgressLayoutCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);

    progress.grab();
    QCOMPARE(progress.property("antProgressLayoutBuildCount").toInt(), layoutBuilds);
    QVERIFY(progress.property("antProgressLayoutCacheHitCount").toInt() > layoutHits);

    const int valueUpdates = progress.property("antProgressValueRegionUpdateCount").toInt();
    progress.setPercent(42);
    QCOMPARE(progress.property("antProgressLastUpdateMode").toString(), QStringLiteral("value"));
    QVERIFY(progress.property("antProgressValueRegionUpdateCount").toInt() > valueUpdates);

    progress.setStatus(Ant::ProgressStatus::Active);
    const int activeUpdates = progress.property("antProgressActiveRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(progress.property("antProgressActiveRegionUpdateCount").toInt() > activeUpdates, 220);
    QCOMPARE(progress.property("antProgressLastUpdateMode").toString(), QStringLiteral("active"));

    progress.hide();
    const int hiddenActiveUpdates = progress.property("antProgressActiveRegionUpdateCount").toInt();
    QTest::qWait(120);
    QCOMPARE(progress.property("antProgressActiveRegionUpdateCount").toInt(), hiddenActiveUpdates);

    progress.setStatus(Ant::ProgressStatus::Normal);
    progress.setProgressType(Ant::ProgressType::Circle);
    progress.resize(progress.sizeHint());
    progress.show();
    QVERIFY(QTest::qWaitForWindowExposed(&progress));
    progress.grab();
    const int circleValueUpdates = progress.property("antProgressValueRegionUpdateCount").toInt();
    progress.setPercent(68);
    QCOMPARE(progress.property("antProgressLastUpdateMode").toString(), QStringLiteral("value"));
    QVERIFY(progress.property("antProgressValueRegionUpdateCount").toInt() > circleValueUpdates);
}

void TestAntFeedback::result()
{
    auto* w = new AntResult;
    QCOMPARE(w->status(), Ant::ResultStatus::Info);
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->subTitle(), QString());
    QCOMPARE(w->isIconVisible(), true);

    QSignalSpy statusSpy(w, &AntResult::statusChanged);
    w->setStatus(Ant::ResultStatus::Success);
    QCOMPARE(w->status(), Ant::ResultStatus::Success);
    QCOMPARE(statusSpy.count(), 1);

    QSignalSpy titleSpy(w, &AntResult::titleChanged);
    w->setTitle("Success");
    QCOMPARE(w->title(), "Success");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy subSpy(w, &AntResult::subTitleChanged);
    w->setSubTitle("Operation completed");
    QCOMPARE(w->subTitle(), "Operation completed");
    QCOMPARE(subSpy.count(), 1);

    QSignalSpy iconSpy(w, &AntResult::iconVisibleChanged);
    w->setIconVisible(false);
    QCOMPARE(w->isIconVisible(), false);
    QCOMPARE(iconSpy.count(), 1);

    auto* w2 = new AntResult("Title");
    QCOMPARE(w2->title(), "Title");
}

void TestAntFeedback::resultCachesLayoutIconAndExtraGeometry()
{
    AntResult result;
    result.setStatus(Ant::ResultStatus::Success);
    result.setTitle(QStringLiteral("Cached result"));
    result.setSubTitle(QStringLiteral("Repeated paints should reuse result text layout and the status icon pixmap."));
    result.resize(360, 220);
    result.show();
    QVERIFY(QTest::qWaitForWindowExposed(&result));

    result.grab();
    const int layoutBuilds = result.property("antResultLayoutBuildCount").toInt();
    const int layoutHits = result.property("antResultLayoutCacheHitCount").toInt();
    const int iconBuilds = result.property("antResultIconPixmapBuildCount").toInt();
    const int iconHits = result.property("antResultIconPixmapCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);
    QVERIFY(iconBuilds > 0);

    result.grab();
    QCOMPARE(result.property("antResultLayoutBuildCount").toInt(), layoutBuilds);
    QCOMPARE(result.property("antResultIconPixmapBuildCount").toInt(), iconBuilds);
    QVERIFY(result.property("antResultLayoutCacheHitCount").toInt() > layoutHits);
    QVERIFY(result.property("antResultIconPixmapCacheHitCount").toInt() > iconHits);

    const int iconBuildsBeforeStatus = result.property("antResultIconPixmapBuildCount").toInt();
    result.setStatus(Ant::ResultStatus::Error);
    QCOMPARE(result.property("antResultLastUpdateMode").toString(), QStringLiteral("status"));
    result.grab();
    QVERIFY(result.property("antResultIconPixmapBuildCount").toInt() > iconBuildsBeforeStatus);

    const int layoutBuildsBeforeTitle = result.property("antResultLayoutBuildCount").toInt();
    result.setTitle(QStringLiteral("Updated cached result title"));
    QCOMPARE(result.property("antResultLastUpdateMode").toString(), QStringLiteral("title"));
    result.grab();
    QVERIFY(result.property("antResultLayoutBuildCount").toInt() > layoutBuildsBeforeTitle);

    auto* extra = new QWidget;
    extra->setFixedSize(96, 32);
    const int geometryApplies = result.property("antResultExtraGeometryApplyCount").toInt();
    result.setExtraWidget(extra);
    QVERIFY(result.property("antResultExtraGeometryApplyCount").toInt() > geometryApplies);

    QVERIFY(!extra->geometry().isEmpty());
}

void TestAntFeedback::skeleton()
{
    auto* w = new AntSkeleton;
    QCOMPARE(w->isActive(), false);
    QCOMPARE(w->isLoading(), true);
    QCOMPARE(w->isRound(), false);
    QCOMPARE(w->avatarVisible(), false);
    QCOMPARE(w->titleVisible(), true);
    QCOMPARE(w->paragraphVisible(), true);
    QCOMPARE(w->paragraphRows(), 3);
    QCOMPARE(w->titleWidthRatio(), 0.38);
    QCOMPARE(w->sizeHint().height(), 120);

    QSignalSpy activeSpy(w, &AntSkeleton::activeChanged);
    w->setActive(true);
    QCOMPARE(w->isActive(), true);
    QCOMPARE(activeSpy.count(), 1);

    QSignalSpy loadSpy(w, &AntSkeleton::loadingChanged);
    w->setLoading(false);
    QCOMPARE(w->isLoading(), false);
    QCOMPARE(loadSpy.count(), 1);

    QSignalSpy roundSpy(w, &AntSkeleton::roundChanged);
    w->setRound(true);
    QCOMPARE(w->isRound(), true);
    QCOMPARE(roundSpy.count(), 1);

    QSignalSpy avatarSpy(w, &AntSkeleton::avatarVisibleChanged);
    w->setAvatarVisible(true);
    QCOMPARE(w->avatarVisible(), true);
    QCOMPARE(avatarSpy.count(), 1);
    QCOMPARE(w->paragraphRows(), 2);
    QCOMPARE(w->titleWidthRatio(), 0.50);

    QSignalSpy titleSpy(w, &AntSkeleton::titleVisibleChanged);
    w->setTitleVisible(false);
    QCOMPARE(w->titleVisible(), false);
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy paraSpy(w, &AntSkeleton::paragraphVisibleChanged);
    w->setParagraphVisible(false);
    QCOMPARE(w->paragraphVisible(), false);
    QCOMPARE(paraSpy.count(), 1);

    QSignalSpy rowsSpy(w, &AntSkeleton::paragraphRowsChanged);
    w->setParagraphRows(5);
    QCOMPARE(w->paragraphRows(), 5);
    QCOMPARE(rowsSpy.count(), 1);

    auto* moving = new AntSkeleton;
    moving->setActive(true);
    moving->resize(320, 80);
    moving->show();
    QVERIFY(QTest::qWaitForWindowExposed(moving));
    QTRY_VERIFY_WITH_TIMEOUT(moving->property("antSkeletonTimerRunning").toBool(), 120);
    const int firstOffset = moving->shimmerOffset();
    QTRY_VERIFY_WITH_TIMEOUT(moving->shimmerOffset() != firstOffset, 160);
    moving->setActive(false);
    const int pausedOffset = moving->shimmerOffset();
    QTest::qWait(90);
    QCOMPARE(moving->shimmerOffset(), pausedOffset);
    moving->hide();
    QTRY_VERIFY_WITH_TIMEOUT(!moving->property("antSkeletonTimerRunning").toBool(), 120);
}

void TestAntFeedback::skeletonCachesLayoutAndScopesShimmer()
{
    AntSkeleton skeleton;
    skeleton.setActive(true);
    skeleton.resize(320, 96);
    skeleton.setAvatarVisible(true);
    skeleton.setParagraphRows(4);
    skeleton.show();
    QVERIFY(QTest::qWaitForWindowExposed(&skeleton));

    skeleton.grab();
    const int layoutBuilds = skeleton.property("antSkeletonLayoutBuildCount").toInt();
    const int layoutHits = skeleton.property("antSkeletonLayoutCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);

    skeleton.grab();
    QCOMPARE(skeleton.property("antSkeletonLayoutBuildCount").toInt(), layoutBuilds);
    QVERIFY(skeleton.property("antSkeletonLayoutCacheHitCount").toInt() > layoutHits);

    const int shimmerUpdates = skeleton.property("antSkeletonShimmerRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(skeleton.property("antSkeletonShimmerRegionUpdateCount").toInt() > shimmerUpdates, 180);
    QCOMPARE(skeleton.property("antSkeletonLastUpdateMode").toString(), QStringLiteral("shimmer"));

    skeleton.setActive(false);
    QTRY_VERIFY_WITH_TIMEOUT(!skeleton.property("antSkeletonTimerRunning").toBool(), 120);

    const int visualUpdates = skeleton.property("antSkeletonVisualRegionUpdateCount").toInt();
    const int buildsBeforeRound = skeleton.property("antSkeletonLayoutBuildCount").toInt();
    skeleton.setRound(true);
    QCOMPARE(skeleton.property("antSkeletonLastUpdateMode").toString(), QStringLiteral("round"));
    QVERIFY(skeleton.property("antSkeletonVisualRegionUpdateCount").toInt() > visualUpdates);
    skeleton.grab();
    QVERIFY(skeleton.property("antSkeletonLayoutBuildCount").toInt() > buildsBeforeRound);

    ThemeModeRestorerForFeedbackTest restoreTheme;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    QCoreApplication::processEvents();
    const int themeGeometryUpdates = skeleton.property("antThemeRefreshUpdateGeometryCount").toInt();
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCoreApplication::processEvents();
    QCOMPARE(skeleton.property("antThemeRefreshSizeHintChanged").toBool(), false);
    QCOMPARE(skeleton.property("antThemeRefreshUpdateGeometryCount").toInt(), themeGeometryUpdates);
    QCOMPARE(skeleton.property("antSkeletonLastUpdateMode").toString(), QStringLiteral("theme"));

    skeleton.hide();
    const int pausedOffset = skeleton.shimmerOffset();
    QTest::qWait(90);
    QCOMPARE(skeleton.shimmerOffset(), pausedOffset);
}

void TestAntFeedback::spin()
{
    auto* w = new AntSpin;
    QCOMPARE(w->isSpinning(), true);
    QCOMPARE(w->spinSize(), Ant::Size::Middle);
    QCOMPARE(w->description(), QString());
    QCOMPARE(w->delay(), 0);

    QSignalSpy spinSpy(w, &AntSpin::spinningChanged);
    w->setSpinning(false);
    QCOMPARE(w->isSpinning(), false);
    QCOMPARE(spinSpy.count(), 1);

    QSignalSpy sizeSpy(w, &AntSpin::spinSizeChanged);
    w->setSpinSize(Ant::Size::Large);
    QCOMPARE(w->spinSize(), Ant::Size::Large);
    QCOMPARE(sizeSpy.count(), 1);

    QSignalSpy descSpy(w, &AntSpin::descriptionChanged);
    w->setDescription("Loading...");
    QCOMPARE(w->description(), "Loading...");
    QCOMPARE(descSpy.count(), 1);

    QSignalSpy delaySpy(w, &AntSpin::delayChanged);
    w->setDelay(500);
    QCOMPARE(w->delay(), 500);
    QCOMPARE(delaySpy.count(), 1);

    auto* animated = new AntSpin;
    animated->show();
    QVERIFY(QTest::qWaitForWindowExposed(animated));
    QTRY_VERIFY_WITH_TIMEOUT(animated->property("antSpinAnimationTimerActive").toBool(), 120);
    const int startAngle = animated->angle();
    QTRY_VERIFY_WITH_TIMEOUT(animated->angle() != startAngle, 120);
    const int angleDelta = (animated->angle() - startAngle + 360) % 360;
    QVERIFY(angleDelta > 0);
    QVERIFY(angleDelta <= 40);
    animated->hide();
    QTRY_VERIFY_WITH_TIMEOUT(!animated->property("antSpinAnimationTimerActive").toBool(), 120);
}

void TestAntFeedback::spinCachesLayoutAndScopesAnimation()
{
    AntSpin spin;
    spin.resize(160, 84);
    spin.setDescription(QStringLiteral("Loading cached"));
    spin.show();
    QVERIFY(QTest::qWaitForWindowExposed(&spin));

    spin.grab();
    const int layoutBuilds = spin.property("antSpinLayoutBuildCount").toInt();
    const int layoutHits = spin.property("antSpinLayoutCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);

    spin.grab();
    QCOMPARE(spin.property("antSpinLayoutBuildCount").toInt(), layoutBuilds);
    QVERIFY(spin.property("antSpinLayoutCacheHitCount").toInt() > layoutHits);

    QTRY_VERIFY_WITH_TIMEOUT(spin.property("antSpinAnimationTimerActive").toBool(), 120);
    const int animationUpdates = spin.property("antSpinSpinnerRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(spin.property("antSpinSpinnerRegionUpdateCount").toInt() > animationUpdates, 160);
    QCOMPARE(spin.property("antSpinLastUpdateMode").toString(), QStringLiteral("animation"));

    const int buildsBeforePercent = spin.property("antSpinLayoutBuildCount").toInt();
    spin.setPercent(42);
    QCOMPARE(spin.property("antSpinLastUpdateMode").toString(), QStringLiteral("percent"));
    QTRY_VERIFY_WITH_TIMEOUT(!spin.property("antSpinAnimationTimerActive").toBool(), 120);
    spin.grab();
    QVERIFY(spin.property("antSpinLayoutBuildCount").toInt() > buildsBeforePercent);

    ThemeModeRestorerForFeedbackTest restoreTheme;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    QCoreApplication::processEvents();
    const int themeGeometryUpdates = spin.property("antThemeRefreshUpdateGeometryCount").toInt();
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCoreApplication::processEvents();
    QCOMPARE(spin.property("antThemeRefreshSizeHintChanged").toBool(), false);
    QCOMPARE(spin.property("antThemeRefreshUpdateGeometryCount").toInt(), themeGeometryUpdates);
    QCOMPARE(spin.property("antSpinLastUpdateMode").toString(), QStringLiteral("theme"));

    spin.setPercent(-1);
    QTRY_VERIFY_WITH_TIMEOUT(spin.property("antSpinAnimationTimerActive").toBool(), 120);
    spin.hide();
    const int pausedAngle = spin.angle();
    QTest::qWait(60);
    QCOMPARE(spin.angle(), pausedAngle);
}

void TestAntFeedback::tooltip()
{
    auto* w = new AntToolTip;
    QCOMPARE(w->title(), QString());
    QCOMPARE(w->placement(), Ant::Placement::Top);
    QCOMPARE(w->renderPlacement(), Ant::Placement::Top);
    QCOMPARE(w->arrowVisible(), true);
    QCOMPARE(w->openDelay(), 100);
    QCOMPARE(w->closeDelay(), 100);

    QSignalSpy titleSpy(w, &AntToolTip::titleChanged);
    w->setTitle("Tooltip text");
    QCOMPARE(w->title(), "Tooltip text");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy placeSpy(w, &AntToolTip::placementChanged);
    w->setPlacement(Ant::Placement::Bottom);
    QCOMPARE(w->placement(), Ant::Placement::Bottom);
    QCOMPARE(w->renderPlacement(), Ant::Placement::Bottom);
    QCOMPARE(placeSpy.count(), 1);

    QSignalSpy colorSpy(w, &AntToolTip::colorChanged);
    w->setColor(Qt::red);
    QCOMPARE(w->color(), QColor(Qt::red));
    QCOMPARE(colorSpy.count(), 1);

    QSignalSpy arrowSpy(w, &AntToolTip::arrowVisibleChanged);
    w->setArrowVisible(false);
    QCOMPARE(w->arrowVisible(), false);
    QCOMPARE(arrowSpy.count(), 1);

    QSignalSpy delaySpy(w, &AntToolTip::openDelayChanged);
    w->setOpenDelay(200);
    QCOMPARE(w->openDelay(), 200);
    QCOMPARE(delaySpy.count(), 1);
}

void TestAntFeedback::tooltipCachesLayoutAndSkipsPlacementWork()
{
    QWidget target;
    target.resize(120, 36);
    target.show();
    QVERIFY(QTest::qWaitForWindowExposed(&target));

    AntToolTip tooltip;
    tooltip.setTarget(&target);
    tooltip.setTitle(QStringLiteral("Cached tooltip body"));
    tooltip.setOpenDelay(100);

    QEvent enterEvent(QEvent::Enter);
    QCoreApplication::sendEvent(&target, &enterEvent);
    QCOMPARE(tooltip.property("antToolTipOpenTimerStartCount").toInt(), 1);
    QVERIFY(tooltip.property("antToolTipOpenTimerActive").toBool());

    QCoreApplication::sendEvent(&target, &enterEvent);
    QVERIFY(tooltip.property("antToolTipOpenTimerSkipCount").toInt() > 0);

    tooltip.showTooltip();
    QTRY_VERIFY_WITH_TIMEOUT(tooltip.isVisible(), 300);
    QVERIFY(tooltip.property("antToolTipPositionApplyCount").toInt() > 0);

    tooltip.grab();
    const int layoutBuilds = tooltip.property("antToolTipLayoutBuildCount").toInt();
    const int layoutHits = tooltip.property("antToolTipLayoutCacheHitCount").toInt();
    QVERIFY(layoutBuilds > 0);

    tooltip.grab();
    QCOMPARE(tooltip.property("antToolTipLayoutBuildCount").toInt(), layoutBuilds);
    QVERIFY(tooltip.property("antToolTipLayoutCacheHitCount").toInt() > layoutHits);

    const int positionSkips = tooltip.property("antToolTipPositionSkipCount").toInt();
    QMoveEvent unchangedMove(target.pos(), target.pos());
    QCoreApplication::sendEvent(&target, &unchangedMove);
    QVERIFY(tooltip.property("antToolTipPositionSkipCount").toInt() > positionSkips);

    const int buildsBeforeColor = tooltip.property("antToolTipLayoutBuildCount").toInt();
    tooltip.setColor(QColor("#1677ff"));
    QCOMPARE(tooltip.property("antToolTipLastUpdateMode").toString(), QStringLiteral("color"));
    tooltip.grab();
    QVERIFY(tooltip.property("antToolTipLayoutBuildCount").toInt() > buildsBeforeColor);

    tooltip.hideTooltip();
    QTRY_VERIFY_WITH_TIMEOUT(!tooltip.isVisible(), 500);
}

void TestAntFeedback::tour()
{
    QWidget host;
    host.resize(360, 180);
    AntButton step1(QStringLiteral("Step 1"), &host);
    AntButton step2(QStringLiteral("Step 2"), &host);
    AntButton step3(QStringLiteral("Step 3"), &host);
    step1.move(24, 48);
    step2.move(124, 48);
    step3.move(224, 48);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    auto* w = new AntTour(&host);
    w->addStep({&step1, QStringLiteral("Step 1"), QStringLiteral("First step")});
    w->addStep({&step2, QStringLiteral("Step 2"), QStringLiteral("Second step")});
    w->addStep({&step3, QStringLiteral("Step 3"), QStringLiteral("Third step")});

    QSignalSpy finishedSpy(w, &AntTour::finished);
    QSignalSpy stepSpy(w, &AntTour::stepChanged);

    w->start(1);
    QCOMPARE(stepSpy.count(), 1);
    QCOMPARE(stepSpy.takeFirst().at(0).toInt(), 1);

    w->next();
    QCOMPARE(stepSpy.count(), 1);
    QCOMPARE(stepSpy.takeFirst().at(0).toInt(), 2);

    w->prev();
    QCOMPARE(stepSpy.count(), 1);
    QCOMPARE(stepSpy.takeFirst().at(0).toInt(), 1);

    w->close();
    QCOMPARE(finishedSpy.count(), 1);
}

void TestAntFeedback::tourCachesTargetAndTooltipGeometry()
{
    QWidget host;
    host.resize(360, 180);
    AntButton step1(QStringLiteral("Step 1"), &host);
    AntButton step2(QStringLiteral("Step 2"), &host);
    step1.move(24, 48);
    step2.move(224, 48);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    auto* tour = new AntTour(&host);
    tour->addStep({&step1, QStringLiteral("Step 1"), QStringLiteral("First step")});
    tour->addStep({&step2, QStringLiteral("Step 2"), QStringLiteral("Second step")});

    QSignalSpy stepSpy(tour, &AntTour::stepChanged);
    tour->start(0);
    QCOMPARE(stepSpy.count(), 1);
    QVERIFY(tour->property("antTourTargetGeometryApplyCount").toInt() > 0);
    QVERIFY(tour->property("antTourTooltipGeometryApplyCount").toInt() > 0);
    QVERIFY(tour->property("antTourContentApplyCount").toInt() > 0);

    const int targetSkips = tour->property("antTourTargetGeometrySkipCount").toInt();
    const int tooltipSkips = tour->property("antTourTooltipGeometrySkipCount").toInt();
    const int contentSkips = tour->property("antTourContentSkipCount").toInt();
    tour->start(0);
    QVERIFY(tour->property("antTourTargetGeometrySkipCount").toInt() > targetSkips);
    QVERIFY(tour->property("antTourTooltipGeometrySkipCount").toInt() > tooltipSkips);
    QVERIFY(tour->property("antTourContentSkipCount").toInt() > contentSkips);

    const int targetApplies = tour->property("antTourTargetGeometryApplyCount").toInt();
    const int dirtyUpdates = tour->property("antTourDirtyUpdateCount").toInt();
    tour->next();
    QVERIFY(tour->property("antTourTargetGeometryApplyCount").toInt() > targetApplies);
    QVERIFY(tour->property("antTourDirtyUpdateCount").toInt() > dirtyUpdates);
    QCOMPARE(tour->property("antTourCurrentIndex").toInt(), 1);

    tour->close();
}

void TestAntFeedback::localeBuiltInTextsFollowLanguage()
{
    const Ant::LocaleLanguage original = antLocale->language();
    antLocale->setLanguage(Ant::LocaleLanguage::English);

    QCOMPARE(antLocale->text(QStringLiteral("Modal.okText")), QStringLiteral("OK"));
    QCOMPARE(antLocale->text(QStringLiteral("Popconfirm.cancelText")), QStringLiteral("Cancel"));
    QVERIFY(!antLocale->keys().isEmpty());

    AntSelect select;
    select.setEditable(true);
    auto* search = select.findChild<QLineEdit*>();
    QVERIFY(search);
    QCOMPARE(search->placeholderText(), QStringLiteral("Search"));
    AntPagination pagination;
    pagination.setShowQuickJumper(true);
    pagination.sizeHint();
    const int builds = pagination.property("antPaginationPageItemsBuildCount").toInt();

    QSignalSpy languageSpy(antLocale, &AntLocale::languageChanged);
    antLocale->setLanguage(Ant::LocaleLanguage::ChineseSimplified);
    QCOMPARE(antLocale->language(), Ant::LocaleLanguage::ChineseSimplified);
    QCOMPARE(languageSpy.count(), 1);
    QCOMPARE(search->placeholderText(), QStringLiteral("搜索"));
    QCOMPARE(antLocale->text(QStringLiteral("Table.summary")).arg(1).arg(10).arg(20),
             QStringLiteral("第 1–10 条，共 20 条"));
    pagination.sizeHint();
    QVERIFY(pagination.property("antPaginationPageItemsBuildCount").toInt() > builds);
    QCOMPARE(antLocale->text(QStringLiteral("Modal.okText")), QStringLiteral("确定"));
    QCOMPARE(antLocale->text(QStringLiteral("Modal.cancelText")), QStringLiteral("取消"));

    // 新实例的默认文案跟随当前语言
    AntModal modal;
    QCOMPARE(modal.okText(), QStringLiteral("确定"));
    QCOMPARE(modal.cancelText(), QStringLiteral("取消"));
    AntPopconfirm popconfirm;
    QCOMPARE(popconfirm.okText(), QStringLiteral("确定"));

    // 已存在且未被用户覆盖的实例跟随语言切换
    antLocale->setLanguage(Ant::LocaleLanguage::English);
    QCOMPARE(modal.okText(), QStringLiteral("OK"));
    QCOMPARE(search->placeholderText(), QStringLiteral("Search"));
    QCOMPARE(popconfirm.cancelText(), QStringLiteral("Cancel"));

    // 用户显式覆盖后不跟随
    modal.setOkText(QStringLiteral("Custom"));
    antLocale->setLanguage(Ant::LocaleLanguage::ChineseSimplified);
    QCOMPARE(modal.okText(), QStringLiteral("Custom"));
    QCOMPARE(modal.cancelText(), QStringLiteral("取消"));

    antLocale->setLanguage(original);
}

void TestAntFeedback::feedbackShadowsFollowPicker()
{
    ThemeModeRestorerForFeedbackTest restoreTheme;
    AntMessage message;
    message.setText(QStringLiteral("Saved"));
    message.resize(message.sizeHint());
    AntNotification notice;
    notice.setTitle(QStringLiteral("Saved"));
    notice.resize(notice.sizeHint());
    QWidget host(nullptr, Qt::FramelessWindowHint);
    host.setAttribute(Qt::WA_TranslucentBackground);
    host.resize(480, 220);
    AntModal modal(AntModal::DisplayMode::Embedded, &host);
    modal.setGeometry(40, 40, 400, 140);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    const auto checkShadow = [](QWidget& widget, const QRectF& panel) {
        const qreal ratio = widget.devicePixelRatioF();
        QImage actual(widget.size() * ratio, QImage::Format_ARGB32_Premultiplied);
        actual.setDevicePixelRatio(ratio);
        actual.fill(Qt::transparent);
        QImage expected = actual;
        QPainter painter(&expected);
        AntPopupShadow::drawForPanel(painter, panel);
        painter.end();
        widget.render(&actual, QPoint(), QRegion(), QWidget::DrawChildren);
        const int x = actual.width() / 2;
        for (int distance : {2, 6, 10})
        {
            const int y = qRound((panel.bottom() + distance) * ratio);
            QCOMPARE(qAlpha(actual.pixel(x, y)), qAlpha(expected.pixel(x, y)));
        }
        QVERIFY(qAlpha(actual.pixel(x, actual.height() - 1)) <= 2);
    };
    for (auto mode : {Ant::ThemeMode::Default, Ant::ThemeMode::Dark})
    {
        antTheme->setThemeMode(mode);
        checkShadow(message, message.rect().adjusted(20, 8, -20, -24));
        checkShadow(notice, notice.rect().adjusted(18, 18, -18, -18));
        checkShadow(host, modal.geometry());
    }
}

void TestAntFeedback::popoverShadowFadesAtTrigger()
{
    ThemeModeRestorerForFeedbackTest restoreTheme;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    QWidget host;
    host.resize(450, 320);
    QWidget target(&host);
    target.setGeometry(150, 150, 140, 32);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    AntPopover popover;
    popover.setTarget(&target);
    popover.setTrigger(Ant::PopoverTrigger::Click);
    popover.setTitle(QStringLiteral("Confirm"));
    popover.setPlacement(Ant::Placement::Top);
    popover.setArrowVisible(false);
    popover.setOpen(true);
    QTRY_VERIFY(popover.isVisible());
    QCOMPARE(popover.renderPlacement(), Ant::Placement::Top);
    QImage image(popover.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    popover.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    const int x = image.width() / 2;
    const int bottom = image.height() - 1;
    QVERIFY(qAlpha(image.pixel(x, bottom)) <= 3);
    // The non-arrow gap is 4 px. Only the edge facing the trigger has a
    // shorter gutter. Its fade must still use the shared DatePicker shadow.
    QImage reference(image.size(), image.format());
    reference.fill(Qt::transparent);
    QPainter painter(&reference);
    const int margin = AntPopupShadow::Margin;
    const QRect panel = image.rect().adjusted(margin, margin, -margin, -4);
    AntPopupShadow::drawForPanel(painter, panel, image.rect());
    painter.end();
    QCOMPARE(image.pixel(x, bottom - 3), reference.pixel(x, bottom - 3));
    QVERIFY(qAlpha(image.pixel(x, bottom - 3)) > 10);
    QCOMPARE(qAlpha(image.pixel(x, bottom - 4)), 255);
}

void TestAntFeedback::embeddedFeedbackPanels()
{
    QWidget host;
    host.resize(500, 400);
    AntNotification notice(AntNotification::DisplayMode::Embedded, &host);
    notice.setGeometry(16, 16, 450, 116);
    notice.setTitle(QStringLiteral("Saved"));
    notice.setDescription(QStringLiteral("The document was saved. You can now return to the list of documents."));
    QCOMPARE(notice.duration(), 0);
    QVERIFY(notice.hasHeightForWidth());
    QVERIFY(notice.heightForWidth(180) > notice.heightForWidth(450));
    QVERIFY(!notice.isWindow());
    AntModal modal(AntModal::DisplayMode::Embedded, &host);
    modal.setGeometry(16, 160, 320, 160);
    modal.setTitle(QStringLiteral("Saved"));
    modal.setContent(QStringLiteral("Continue?"));
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    QCOMPARE(notice.width(), 450);
    QCOMPARE(modal.geometry(), QRect(16, 160, 320, 160));
    QVERIFY(modal.isOpen());
    QVERIFY(modal.isVisible());
    QVERIFY(notice.isVisible());
    QSignalSpy canceled(&modal, &AntModal::canceled);
    QTest::keyClick(&modal, Qt::Key_Escape);
    QCOMPARE(canceled.size(), 1);
    QVERIFY(!modal.isOpen());
    QVERIFY(!modal.isVisible());
    modal.setOpen(true);
    QVERIFY(modal.isVisible());
    QCOMPARE(modal.parentWidget(), &host);
    QSignalSpy closed(&notice, &AntNotification::closed);
    QTest::mouseClick(&notice, Qt::LeftButton, Qt::NoModifier, QPoint(notice.width() - 35, 31));
    QCOMPARE(closed.size(), 1);
    QVERIFY(!notice.isVisible());
    notice.show();
    QVERIFY(notice.isVisible());
    // The preceding click may leave the native pointer over the reopened notice.
    notice.setPauseOnHover(false);
    notice.setDuration(20);
    QTRY_VERIFY(!notice.isVisible());
    QCOMPARE(closed.size(), 2);
    QVERIFY(modal.isVisible());
}

QTEST_MAIN(TestAntFeedback)
#include "TestAntFeedback.moc"
