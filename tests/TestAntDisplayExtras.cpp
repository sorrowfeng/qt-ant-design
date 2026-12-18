#include <QDateTime>
#include <QElapsedTimer>
#include <QGraphicsOpacityEffect>
#include <QListView>
#include <QPainter>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTest>

#include <limits>

#include "widgets/AntCarousel.h"
#include "widgets/AntListy.h"
#include "widgets/AntStatistic.h"

class TestAntDisplayExtras : public QObject
{
    Q_OBJECT
private slots:
    void timerModesAndUnits();
    void timerFinishesOnceAndRestarts();
    void fadeBlendsAndSurvivesInterruption();
    void listyGroupOffsetsAndLookup();
};

void TestAntDisplayExtras::timerModesAndUnits()
{
    AntStatistic statistic;
    using Timer = AntStatistic::TimerType;
    statistic.setCountdownFormat(QStringLiteral("mm:ss.SSS [ms]"));
    const auto start = QDateTime::currentMSecsSinceEpoch() - 3660000;
    statistic.setTimer(Timer::Countup, start);
    QCOMPARE(statistic.timerTimestampMs(), start);
    QVERIFY(!statistic.isCountdownMode());
    QVERIFY(statistic.formattedValue().startsWith(QStringLiteral("61:00.")));
    QVERIFY(statistic.formattedValue().endsWith(QStringLiteral(" ms")));
    const qint64 before = statistic.timerValueMs();
    QTRY_VERIFY_WITH_TIMEOUT(statistic.timerValueMs() > before, 300);
    statistic.clearTimer();
    QCOMPARE(statistic.timerType(), Timer::Plain);
    QCOMPARE(statistic.timerValueMs(), qint64(0));
    statistic.setValue(QDateTime::currentMSecsSinceEpoch() / 1000.0 + 64.0);
    statistic.setCountdownMode(true);
    QVERIFY(statistic.formattedValue().startsWith(QStringLiteral("01:0")));
    QVERIFY(statistic.timerValueMs() > 62000 && statistic.timerValueMs() <= 64001);
    statistic.setTimer(Timer::Countup, std::numeric_limits<qint64>::min());
    QCOMPARE(statistic.timerValueMs(), std::numeric_limits<qint64>::max());
}

void TestAntDisplayExtras::timerFinishesOnceAndRestarts()
{
    AntStatistic statistic;
    QSignalSpy finished(&statistic, &AntStatistic::countdownFinished);
    statistic.setCountdownFormat(QStringLiteral("ss.SSS"));
    const qint64 deadline = QDateTime::currentMSecsSinceEpoch() + 80;
    statistic.setTimer(AntStatistic::TimerType::Countdown, deadline);
    QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 600);
    QCOMPARE(statistic.formattedValue(), QStringLiteral("00.000"));
    statistic.setTimer(AntStatistic::TimerType::Countdown, deadline);
    QTest::qWait(80);
    QCOMPARE(finished.count(), 1);
    statistic.setValue(QDateTime::currentMSecsSinceEpoch() / 1000.0 + 0.08);
    QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 2, 600);
    statistic.setTimer(AntStatistic::TimerType::Countup, QDateTime::currentMSecsSinceEpoch());
    QTest::qWait(80);
    QCOMPARE(finished.count(), 2);

    QPointer<AntStatistic> transient = new AntStatistic;
    connect(transient.data(), &AntStatistic::timerValueChanged, this, [&]() { delete transient.data(); });
    transient->setTimer(AntStatistic::TimerType::Countup, deadline - 1000);
    QVERIFY(transient.isNull());
}

void TestAntDisplayExtras::fadeBlendsAndSurvivesInterruption()
{
    AntCarousel carousel;
    carousel.setAutoPlay(false);
    carousel.setShowArrows(false);
    carousel.setShowDots(false);
    carousel.setFade(true);
    carousel.resize(300, 180);
    auto addSlide = [&](QColor color) {
        auto* slide = new QWidget;
        QPalette palette = slide->palette();
        palette.setColor(QPalette::Window, color);
        slide->setPalette(palette);
        slide->setAutoFillBackground(true);
        carousel.addSlide(slide);
        return slide;
    };
    auto* red = addSlide(Qt::red);
    auto* blue = addSlide(Qt::blue);
    auto* green = addSlide(Qt::green);
    auto* effect = new QGraphicsOpacityEffect(green);
    green->setGraphicsEffect(effect);
    effect->setOpacity(1);
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));
    carousel.next();
    carousel.setTransitionProgress(0.5);
    QCOMPARE(blue->geometry(), carousel.rect());
    auto sample = [&]() {
        QImage image(carousel.size(), QImage::Format_RGB32);
        image.fill(Qt::white);
        carousel.render(&image);
        return image.pixelColor(carousel.rect().center());
    };
    const auto blend = sample();
    QVERIFY(qAbs(blend.red() - 128) < 4 && qAbs(blend.blue() - 128) < 4);
    carousel.next();
    QCOMPARE(green->graphicsEffect(), effect);
    QCOMPARE(sample(), blend);
    carousel.hide();
    QVERIFY(!carousel.property("antCarouselTransitionRunning").toBool());
    carousel.show();
    QVERIFY(green->isVisible());
    QVERIFY(!red->isVisible() && !blue->isVisible());
    carousel.previous();
    carousel.setFade(false);
    QCOMPARE(blue->geometry(), carousel.rect());
    QVERIFY(blue->isVisible());
    carousel.setFade(true);
    carousel.next();
    delete green;
    QCOMPARE(carousel.count(), 2);
    QVERIFY(!carousel.property("antCarouselTransitionRunning").toBool());
}

void TestAntDisplayExtras::listyGroupOffsetsAndLookup()
{
    AntListy list;
    list.resize(320, 220);
    list.setGroupingEnabled(true);
    QList<AntListyItem> items;
    for (int row = 0; row < 20000; ++row)
    {
        const auto key = QString::number(row);
        items.append({key, key, {}, QString::number(row / 100)});
    }
    list.setItems(items);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));
    auto* view = list.findChild<QListView*>();
    QVERIFY(view);
    const auto rowRect = [view](int row) { return view->visualRect(view->model()->index(row, 0)); };
    list.setCurrentRow(2);
    list.scrollToGroup(QStringLiteral("100"), QAbstractItemView::PositionAtTop, 9);
    QCOMPARE(rowRect(10100).top(), 9);
    list.setStickyGroupHeader(true);
    list.scrollToKey(QStringLiteral("10001"), QAbstractItemView::PositionAtTop, 6);
    QCOMPARE(rowRect(10102).top(), 6 + rowRect(10100).height());
    list.scrollToRow(10002, QAbstractItemView::PositionAtBottom, 7);
    QCOMPARE(rowRect(10103).bottom(), view->viewport()->height() - 8);
    const int before = view->verticalScrollBar()->value();
    list.scrollToGroup(QStringLiteral("missing"));
    list.scrollToRow(10002, QAbstractItemView::EnsureVisible);
    QCOMPARE(view->verticalScrollBar()->value(), before);
    list.scrollToRow(10002, QAbstractItemView::PositionAtBottom, std::numeric_limits<int>::max());
    QCOMPARE(view->verticalScrollBar()->value(), view->verticalScrollBar()->maximum());
    QCOMPARE(list.currentRow(), 2);

    QElapsedTimer elapsed;
    elapsed.start();
    for (int group = 0; group < 200; ++group)
    {
        list.scrollToGroup(QString::number(group));
        list.scrollToKey(QString::number(group * 100 + 42), QAbstractItemView::PositionAtTop);
    }
    qInfo() << "Listy 20000 rows, 400 positioning calls (excluding deferred paints), ms:" << elapsed.elapsed();
    QCOMPARE(rowRect(19942 + 200).top(), rowRect(199 * 101).height());
    list.setGroupingEnabled(false);
    list.scrollToKey(QStringLiteral("10001"), QAbstractItemView::PositionAtTop, 6);
    QCOMPARE(rowRect(10001).top(), 6);
    list.clear();
    list.addItems(items.mid(1, 200));
    list.setGroupingEnabled(true);
    list.scrollToGroup(QStringLiteral("1"));
    QCOMPARE(rowRect(100).top(), 0);
}

QTEST_MAIN(TestAntDisplayExtras)
#include "TestAntDisplayExtras.moc"
