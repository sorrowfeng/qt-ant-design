#include "widgets/AntIcon.h"
#include "widgets/AntTag.h"
#include "widgets/AntBadge.h"
#include <QSignalSpy>
#include <QTest>
#include <QDateTime>
#include <QElapsedTimer>
#include <QEnterEvent>
#include <QFile>
#include <QGridLayout>
#include <QImage>
#include <QLabel>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include "core/AntTheme.h"
#include "private/AntImageDecodeUtils.h"
#include "widgets/AntAvatar.h"
#include "widgets/AntCard.h"
#include "widgets/AntList.h"
#include "widgets/AntTypography.h"
#include "widgets/AntStatistic.h"
#include "widgets/AntCalendar.h"
#include "widgets/AntSpace.h"
#include "widgets/AntSelect.h"
#include "widgets/AntImage.h"
#include "widgets/AntEmpty.h"

class TestAntDataDisplayA : public QObject
{
    Q_OBJECT
private slots:
    void inlineIconTagAndBadge();
    void propertiesAndSignals();
    void avatarCachesScaledImagePixmap();
    void avatarBrushAndCardSpacing();
    void calendarCachesSelectionAndViewMetrics();
    void compactCalendarHeaderChangesDate();
    void emptyAndStatisticLineHeights();
    void cardCachesPaintAndSpinnerUpdates();
    void emptyCachesLayoutAndIllustrationPixmap();
    void imageCachesScaledPixmapAndPreviewOverlay();
    void imageRejectsOversizedSourcesBeforeDecode();
    void imageDecodeBudgetProperties();
    void statisticFormattedValueCache();
    void cardTitlePaletteTracksTheme();
    void cardChromeAlignmentAndCustomization();
    void cardExtraLinkAndBody();
    void listRowsKeyboardAndScroll();
};

void TestAntDataDisplayA::avatarBrushAndCardSpacing()
{
    AntAvatar avatar;
    avatar.setCustomSize(40);
    avatar.resize(avatar.sizeHint());
    QLinearGradient gradient(0, 0, 1, 0);
    gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
    gradient.setColorAt(0, Qt::red);
    gradient.setColorAt(1, Qt::blue);
    QSignalSpy changed(&avatar, &AntAvatar::backgroundBrushChanged);
    avatar.setBackgroundBrush(gradient);
    avatar.setBackgroundBrush(gradient);
    QCOMPARE(changed.count(), 1);
    QVERIFY(!avatar.backgroundColor().isValid());
    QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    avatar.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    QVERIFY(image.pixelColor(8, 20).red() > image.pixelColor(32, 20).red());
    QVERIFY(image.pixelColor(8, 20).blue() < image.pixelColor(32, 20).blue());
    avatar.setBackgroundColor(Qt::green);
    QCOMPARE(avatar.backgroundBrush().style(), Qt::SolidPattern);
    QCOMPARE(avatar.backgroundColor(), QColor(Qt::green));

    AntAvatarGroup group;
    auto* first = new AntAvatar(&group);
    first->setCustomSize(46);
    group.addAvatar(first);
    group.addAvatar(new AntAvatar(&group));
    QCOMPARE(group.sizeHint(), QSize(92 - antTheme->tokens().marginXS, 46));
    delete first;
    QCOMPARE(group.avatars().size(), 1);
    QCOMPARE(group.sizeHint(), group.avatars().first()->sizeHint());

    AntCard card;
    card.setVariant(Ant::Variant::Borderless);
    card.setBodyPadding(6);
    card.setElevated(true);
    QVERIFY(card.graphicsEffect());
    QCOMPARE(card.layout()->contentsMargins(), QMargins(0, 0, 0, 0));
    QCOMPARE(card.bodyLayout()->contentsMargins(), QMargins(6, 6, 6, 6));
    card.setCardSize(Ant::CardSize::Small);
    QCOMPARE(card.bodyLayout()->contentsMargins(), QMargins(6, 6, 6, 6));
    card.setBodyPadding(-1);
    QCOMPARE(card.bodyLayout()->contentsMargins(), QMargins(12, 12, 12, 12));
    card.setElevated(false);
    QVERIFY(!card.graphicsEffect());
}

void TestAntDataDisplayA::propertiesAndSignals()
{
    // AntAvatar
    auto* a = new AntAvatar;
    QCOMPARE(a->text(), QString());
    QCOMPARE(a->iconText(), QString());
    QCOMPARE(a->imagePath(), QString());
    QCOMPARE(a->backgroundColor(), QColor());
    QCOMPARE(a->gap(), 4);
    QCOMPARE(a->customSize(), 0);
    QCOMPARE(a->shape(), Ant::AvatarShape::Circle);
    QCOMPARE(a->avatarSize(), Ant::Size::Middle);

    QSignalSpy textSpy(a, &AntAvatar::textChanged);
    a->setText("AB");
    QCOMPARE(a->text(), "AB");
    QCOMPARE(textSpy.count(), 1);

    QSignalSpy iconSpy(a, &AntAvatar::iconTextChanged);
    a->setIconText("user");
    QCOMPARE(a->iconText(), "user");
    QCOMPARE(iconSpy.count(), 1);

    QSignalSpy shapeSpy(a, &AntAvatar::shapeChanged);
    a->setShape(Ant::AvatarShape::Square);
    QCOMPARE(a->shape(), Ant::AvatarShape::Square);
    QCOMPARE(shapeSpy.count(), 1);

    QSignalSpy bgSpy(a, &AntAvatar::backgroundColorChanged);
    a->setBackgroundColor(QColor("#1677ff"));
    QCOMPARE(a->backgroundColor(), QColor("#1677ff"));
    QCOMPARE(bgSpy.count(), 1);

    QSignalSpy sizeSpy(a, &AntAvatar::avatarSizeChanged);
    a->setAvatarSize(Ant::Size::Large);
    QCOMPARE(a->avatarSize(), Ant::Size::Large);
    QCOMPARE(sizeSpy.count(), 1);

    QSignalSpy gapSpy(a, &AntAvatar::gapChanged);
    a->setGap(8);
    QCOMPARE(a->gap(), 8);
    QCOMPARE(gapSpy.count(), 1);

    QSignalSpy imageSpy(a, &AntAvatar::imagePathChanged);
    a->setImagePath(QStringLiteral(":/qt-ant-design/images/image-basic.png"));
    QCOMPARE(a->imagePath(), QStringLiteral(":/qt-ant-design/images/image-basic.png"));
    QCOMPARE(imageSpy.count(), 1);

    auto* a2 = new AntAvatar("CD");
    QCOMPARE(a2->text(), "CD");

    // AntAvatarGroup
    auto* g = new AntAvatarGroup;
    QCOMPARE(g->maxCount(), 0);
    QCOMPARE(g->avatarSize(), Ant::Size::Middle);

    QSignalSpy gMaxSpy(g, &AntAvatarGroup::maxCountChanged);
    g->setMaxCount(3);
    QCOMPARE(g->maxCount(), 3);
    QCOMPARE(gMaxSpy.count(), 1);

    QSignalSpy gSizeSpy(g, &AntAvatarGroup::avatarSizeChanged);
    g->setAvatarSize(Ant::Size::Small);
    QCOMPARE(g->avatarSize(), Ant::Size::Small);
    QCOMPARE(gSizeSpy.count(), 1);

    auto* av1 = new AntAvatar("A");
    auto* av2 = new AntAvatar("B");
    g->addAvatar(av1);
    g->addAvatar(av2);
    QCOMPARE(g->avatars().size(), 2);
    g->removeAvatar(av1);
    QCOMPARE(g->avatars().size(), 1);

    // AntCard
    auto* c = new AntCard;
    QCOMPARE(c->title(), QString());
    QCOMPARE(c->extra(), QString());
    QCOMPARE(c->isBordered(), true);
    QCOMPARE(c->isHoverable(), false);
    QCOMPARE(c->isLoading(), false);
    QCOMPARE(c->cardSize(), Ant::CardSize::Default);

    QSignalSpy titleSpy(c, &AntCard::titleChanged);
    c->setTitle("Card Title");
    QCOMPARE(c->title(), "Card Title");
    QCOMPARE(titleSpy.count(), 1);

    QSignalSpy extraSpy(c, &AntCard::extraChanged);
    c->setExtra("More");
    QCOMPARE(c->extra(), "More");
    QCOMPARE(extraSpy.count(), 1);

    QSignalSpy borderSpy(c, &AntCard::borderedChanged);
    c->setBordered(false);
    QCOMPARE(c->isBordered(), false);
    QCOMPARE(borderSpy.count(), 1);

    // variant 别名（上游 v6）：Borderless 等价于 bordered=false
    QCOMPARE(c->variant(), Ant::Variant::Borderless);
    QSignalSpy variantSpy(c, &AntCard::variantChanged);
    c->setVariant(Ant::Variant::Outlined);
    QCOMPARE(c->variant(), Ant::Variant::Outlined);
    QCOMPARE(c->isBordered(), true);
    QCOMPARE(variantSpy.count(), 1);
    QCOMPARE(borderSpy.count(), 2);

    QSignalSpy hoverSpy(c, &AntCard::hoverableChanged);
    c->setHoverable(true);
    QCOMPARE(c->isHoverable(), true);
    QCOMPARE(hoverSpy.count(), 1);

    QSignalSpy loadSpy(c, &AntCard::loadingChanged);
    c->setLoading(true);
    QCOMPARE(c->isLoading(), true);
    QCOMPARE(loadSpy.count(), 1);

    QSignalSpy cardSizeSpy(c, &AntCard::cardSizeChanged);
    c->setCardSize(Ant::CardSize::Small);
    QCOMPARE(c->cardSize(), Ant::CardSize::Small);
    QCOMPARE(cardSizeSpy.count(), 1);

    auto* c2 = new AntCard("Title");
    QCOMPARE(c2->title(), "Title");

    // AntStatistic
    auto* s = new AntStatistic;
    QCOMPARE(s->title(), QString());
    QCOMPARE(s->value(), 0.0);
    QCOMPARE(s->precision(), 0);
    QCOMPARE(s->prefix(), QString());
    QCOMPARE(s->suffix(), QString());
    QCOMPARE(s->isCountdownMode(), false);

    QSignalSpy stSpy(s, &AntStatistic::titleChanged);
    s->setTitle("Revenue");
    QCOMPARE(s->title(), "Revenue");
    QCOMPARE(stSpy.count(), 1);

    QSignalSpy valSpy(s, &AntStatistic::valueChanged);
    s->setValue(1234.56);
    QCOMPARE(s->value(), 1234.56);
    QCOMPARE(s->formattedValue(), QStringLiteral("1,234"));
    QCOMPARE(valSpy.count(), 1);

    QSignalSpy precSpy(s, &AntStatistic::precisionChanged);
    s->setPrecision(2);
    QCOMPARE(s->precision(), 2);
    QCOMPARE(s->formattedValue(), QStringLiteral("1,234.56"));
    QCOMPARE(precSpy.count(), 1);

    QSignalSpy prefixSpy(s, &AntStatistic::prefixChanged);
    s->setPrefix("$");
    QCOMPARE(s->prefix(), "$");
    QCOMPARE(prefixSpy.count(), 1);

    QSignalSpy suffixSpy(s, &AntStatistic::suffixChanged);
    s->setSuffix("USD");
    QCOMPARE(s->suffix(), "USD");
    QCOMPARE(suffixSpy.count(), 1);

    QSignalSpy cdSpy(s, &AntStatistic::countdownModeChanged);
    s->setCountdownMode(true);
    QCOMPARE(s->isCountdownMode(), true);
    QCOMPARE(cdSpy.count(), 1);

    QSignalSpy fmtSpy(s, &AntStatistic::countdownFormatChanged);
    s->setCountdownFormat("mm:ss");
    QCOMPARE(s->countdownFormat(), "mm:ss");
    QCOMPARE(fmtSpy.count(), 1);

    auto* s2 = new AntStatistic("Sales");
    QCOMPARE(s2->title(), "Sales");

    // AntCalendar
    auto* cal = new AntCalendar;
    QCOMPARE(cal->calendarMode(), Ant::CalendarMode::Day);
    QCOMPARE(cal->minimumDate(), QDate(1924, 1, 1));
    QCOMPARE(cal->maximumDate(), QDate(2124, 12, 31));

    QSignalSpy dateSpy(cal, &AntCalendar::selectedDateChanged);
    QDate testDate = QDate::currentDate().addDays(10);
    cal->setSelectedDate(testDate);
    QCOMPARE(cal->selectedDate(), testDate);
    QCOMPARE(dateSpy.count(), 1);

    QSignalSpy modeSpy(cal, &AntCalendar::calendarModeChanged);
    cal->setCalendarMode(Ant::CalendarMode::Month);
    QCOMPARE(cal->calendarMode(), Ant::CalendarMode::Month);
    QCOMPARE(modeSpy.count(), 1);

    QSignalSpy minSpy(cal, &AntCalendar::minimumDateChanged);
    cal->setMinimumDate(QDate(2020, 1, 1));
    QCOMPARE(cal->minimumDate(), QDate(2020, 1, 1));
    QCOMPARE(minSpy.count(), 1);

    QSignalSpy calMaxSpy(cal, &AntCalendar::maximumDateChanged);
    cal->setMaximumDate(QDate(2030, 12, 31));
    QCOMPARE(cal->maximumDate(), QDate(2030, 12, 31));
    QCOMPARE(calMaxSpy.count(), 1);

    // AntImage
    auto* img = new AntImage;
    QCOMPARE(img->src(), QString());
    QCOMPARE(img->alt(), QStringLiteral("Image"));
    QCOMPARE(img->preview(), true);
    QCOMPARE(img->imgWidth(), 0);
    QCOMPARE(img->imgHeight(), 0);

    QSignalSpy srcSpy(img, &AntImage::srcChanged);
    img->setSrc("/path/to/image.png");
    QCOMPARE(img->src(), "/path/to/image.png");
    QCOMPARE(srcSpy.count(), 1);

    QSignalSpy altSpy(img, &AntImage::altChanged);
    img->setAlt("Photo");
    QCOMPARE(img->alt(), "Photo");
    QCOMPARE(altSpy.count(), 1);

    QSignalSpy previewSpy(img, &AntImage::previewChanged);
    img->setPreview(false);
    QCOMPARE(img->preview(), false);
    QCOMPARE(previewSpy.count(), 1);

    QSignalSpy imgWSpy(img, &AntImage::imgWidthChanged);
    img->setImgWidth(200);
    QCOMPARE(img->imgWidth(), 200);
    QCOMPARE(imgWSpy.count(), 1);

    QSignalSpy imgHSpy(img, &AntImage::imgHeightChanged);
    img->setImgHeight(150);
    QCOMPARE(img->imgHeight(), 150);
    QCOMPARE(imgHSpy.count(), 1);

    auto* loadedImg = new AntImage;
    loadedImg->setSrc(QStringLiteral(":/qt-ant-design/images/image-basic.png"));
    loadedImg->setImgWidth(100);
    QCOMPARE(loadedImg->sizeHint(), QSize(100, 100));

    // AntEmpty
    auto* e = new AntEmpty;
    QCOMPARE(e->description(), QStringLiteral("No data"));
    QCOMPARE(e->imageVisible(), true);
    QCOMPARE(e->isSimple(), false);

    QSignalSpy descSpy(e, &AntEmpty::descriptionChanged);
    e->setDescription("No results");
    QCOMPARE(e->description(), "No results");
    QCOMPARE(descSpy.count(), 1);

    QSignalSpy visSpy(e, &AntEmpty::imageVisibleChanged);
    e->setImageVisible(false);
    QCOMPARE(e->imageVisible(), false);
    QCOMPARE(visSpy.count(), 1);

    QSignalSpy simpleSpy(e, &AntEmpty::simpleChanged);
    e->setSimple(true);
    QCOMPARE(e->isSimple(), true);
    QCOMPARE(simpleSpy.count(), 1);

    QSignalSpy eSizeSpy(e, &AntEmpty::imageSizeChanged);
    e->setImageSize(QSize(100, 100));
    QCOMPARE(e->imageSize(), QSize(100, 100));
    QCOMPARE(eSizeSpy.count(), 1);
}

void TestAntDataDisplayA::avatarCachesScaledImagePixmap()
{
    const Ant::ThemeMode previousMode = antTheme->themeMode();

    AntAvatar avatar;
    avatar.setCustomSize(64);
    avatar.resize(64, 64);
    avatar.setImagePath(QStringLiteral(":/qt-ant-design/images/image-basic.png"));
    QCOMPARE(avatar.property("antAvatarLastUpdateMode").toString(), QStringLiteral("image"));
    avatar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&avatar));

    avatar.grab();
    const int imageBuilds = avatar.property("antAvatarImagePixmapBuildCount").toInt();
    const int imageHits = avatar.property("antAvatarImagePixmapCacheHitCount").toInt();
    QVERIFY(imageBuilds > 0);

    avatar.grab();
    QCOMPARE(avatar.property("antAvatarImagePixmapBuildCount").toInt(), imageBuilds);
    QVERIFY(avatar.property("antAvatarImagePixmapCacheHitCount").toInt() > imageHits);

    const int buildsBeforeShape = avatar.property("antAvatarImagePixmapBuildCount").toInt();
    avatar.setShape(Ant::AvatarShape::Square);
    QCOMPARE(avatar.property("antAvatarLastUpdateMode").toString(), QStringLiteral("shape"));
    avatar.grab();
    QVERIFY(avatar.property("antAvatarImagePixmapBuildCount").toInt() > buildsBeforeShape);

    const int buildsBeforeSize = avatar.property("antAvatarImagePixmapBuildCount").toInt();
    avatar.setCustomSize(72);
    avatar.resize(72, 72);
    QCOMPARE(avatar.property("antAvatarLastUpdateMode").toString(), QStringLiteral("size"));
    avatar.grab();
    QVERIFY(avatar.property("antAvatarImagePixmapBuildCount").toInt() > buildsBeforeSize);

    const int buildsBeforeTheme = avatar.property("antAvatarImagePixmapBuildCount").toInt();
    antTheme->setThemeMode(previousMode == Ant::ThemeMode::Dark ? Ant::ThemeMode::Default : Ant::ThemeMode::Dark);
    QCOMPARE(avatar.property("antAvatarLastUpdateMode").toString(), QStringLiteral("theme"));
    avatar.grab();
    QVERIFY(avatar.property("antAvatarImagePixmapBuildCount").toInt() > buildsBeforeTheme);

    antTheme->setThemeMode(previousMode);
}

void TestAntDataDisplayA::compactCalendarHeaderChangesDate()
{
    AntCalendar calendar;
    calendar.setSelectedDate(QDate(2024, 1, 31));
    auto* year = calendar.findChild<AntSelect*>(QStringLiteral("ant-calendar-year"));
    auto* month = calendar.findChild<AntSelect*>(QStringLiteral("ant-calendar-month"));
    QVERIFY(year && month);
    QCOMPARE(year->width(), 80);
    QCOMPARE(month->width(), 70);
    QCOMPARE(year->count(), 20);
    QCOMPARE(year->currentText(), QStringLiteral("2024"));
    QCOMPARE(month->currentText(), QStringLiteral("Jan"));
    auto* modes = calendar.findChild<AntSpace*>();
    QVERIFY(modes && modes->isCompact());
    QCOMPARE(modes->itemCount(), 2);
    calendar.resize(320, 321);
    calendar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&calendar));
    const auto* first = modes->itemAt(0);
    const auto* second = modes->itemAt(1);
    QCOMPARE(second->x(), first->geometry().right() + 1);
    const auto checkSeam = [&] {
        QImage image(modes->rect().size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(antTheme->tokens().colorBgContainer);
        modes->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
        QCOMPARE(image.pixelColor(second->x(), modes->height() / 2), antTheme->tokens().colorPrimary);
    };
    checkSeam();
    QSignalSpy dates(&calendar, &AntCalendar::selectedDateChanged);
    month->setCurrentIndex(1);
    Q_EMIT month->activated(1);
    QCOMPARE(calendar.selectedDate(), QDate(2024, 2, 29));
    const int nextYear = year->currentIndex() + 1;
    year->setCurrentIndex(nextYear);
    Q_EMIT year->activated(nextYear);
    QCOMPARE(calendar.selectedDate(), QDate(2025, 2, 28));
    QCOMPARE(dates.size(), 2);
    calendar.setMinimumDate(QDate(2025, 2, 10));
    calendar.setMaximumDate(QDate(2025, 4, 10));
    QCOMPARE(year->count(), 1);
    QCOMPARE(month->count(), 3);
    QCOMPARE(month->currentText(), QStringLiteral("Feb"));
    calendar.setCalendarMode(Ant::CalendarMode::Month);
    QVERIFY(month->isHidden());
    checkSeam();
    calendar.setCalendarMode(Ant::CalendarMode::Day);
    QVERIFY(!month->isHidden());
}

void TestAntDataDisplayA::emptyAndStatisticLineHeights()
{
    AntStatistic stat;
    QCOMPARE(stat.sizeHint().height(), 38);
    stat.setTitle(QStringLiteral("Revenue"));
    QCOMPARE(stat.sizeHint().height(), 64);
    AntEmpty empty;
    QCOMPARE(empty.sizeHint().height(), 130);
    empty.setSimple(true);
    QCOMPARE(empty.sizeHint().height(), 134);
}

void TestAntDataDisplayA::calendarCachesSelectionAndViewMetrics()
{
    const Ant::ThemeMode previousMode = antTheme->themeMode();
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    AntCalendar calendar;
    calendar.resize(360, 360);
    calendar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&calendar));

    const int initialModelBuilds = calendar.property("antCalendarModelBuildCount").toInt();
    const int initialMetricBuilds = calendar.property("antCalendarViewMetricsBuildCount").toInt();
    QVERIFY(initialModelBuilds > 0);
    QVERIFY(initialMetricBuilds > 0);

    const QDate current = QDate::currentDate();
    const int firstDay = current.day() == 10 ? 11 : 10;
    const int secondDay = firstDay == 10 ? 11 : 10;
    const QDate firstSelection(current.year(), current.month(), firstDay);
    const QDate secondSelection(current.year(), current.month(), secondDay);

    const int selectionUpdatesBefore = calendar.property("antCalendarSelectionRegionUpdateCount").toInt();
    calendar.setSelectedDate(firstSelection);
    QCOMPARE(calendar.property("antCalendarModelBuildCount").toInt(), initialModelBuilds);
    QVERIFY(calendar.property("antCalendarSelectionRegionUpdateCount").toInt() > selectionUpdatesBefore);
    QCOMPARE(calendar.property("antCalendarLastUpdateMode").toString(), QStringLiteral("selection"));

    const int buildsBeforeSameMonth = calendar.property("antCalendarModelBuildCount").toInt();
    calendar.setSelectedDate(secondSelection);
    QCOMPARE(calendar.property("antCalendarModelBuildCount").toInt(), buildsBeforeSameMonth);

    const int metricHitsBeforeResize = calendar.property("antCalendarViewMetricsCacheHitCount").toInt();
    calendar.resize(calendar.width() + 12, calendar.height());
    QCoreApplication::processEvents();
    QVERIFY(calendar.property("antCalendarViewMetricsCacheHitCount").toInt() > metricHitsBeforeResize);

    const int buildsBeforeNextMonth = calendar.property("antCalendarModelBuildCount").toInt();
    const QDate nextMonth = secondSelection.addMonths(1);
    calendar.setSelectedDate(QDate(nextMonth.year(), nextMonth.month(), 1));
    QVERIFY(calendar.property("antCalendarModelBuildCount").toInt() > buildsBeforeNextMonth);
    QCOMPARE(calendar.property("antCalendarLastUpdateMode").toString(), QStringLiteral("model"));

    const int buildsBeforeMode = calendar.property("antCalendarModelBuildCount").toInt();
    calendar.setCalendarMode(Ant::CalendarMode::Month);
    QVERIFY(calendar.property("antCalendarModelBuildCount").toInt() > buildsBeforeMode);
    QCOMPARE(calendar.calendarMode(), Ant::CalendarMode::Month);

    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCOMPARE(calendar.property("antCalendarLastUpdateMode").toString(), QStringLiteral("theme"));
    antTheme->setThemeMode(previousMode);
}

void TestAntDataDisplayA::cardCachesPaintAndSpinnerUpdates()
{
    AntCard card(QStringLiteral("Cache Card"));
    card.setExtra(QStringLiteral("More"));
    card.addActionWidget(new QLabel(QStringLiteral("Edit")));
    card.addActionWidget(new QLabel(QStringLiteral("Share")));
    card.resize(320, 180);
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));

    card.grab();
    const int paintBuilds = card.property("antCardPaintCacheBuildCount").toInt();
    const int paintHits = card.property("antCardPaintCacheHitCount").toInt();
    QVERIFY(paintBuilds > 0);

    card.grab();
    QCOMPARE(card.property("antCardPaintCacheBuildCount").toInt(), paintBuilds);
    QVERIFY(card.property("antCardPaintCacheHitCount").toInt() > paintHits);

    card.setLoading(true);
    QVERIFY(card.property("antCardSpinnerTimerActive").toBool());
    const int spinnerUpdates = card.property("antCardSpinnerRegionUpdateCount").toInt();
    QTRY_VERIFY(card.property("antCardSpinnerRegionUpdateCount").toInt() > spinnerUpdates);
    QCOMPARE(card.property("antCardLastUpdateMode").toString(), QStringLiteral("spinner"));

    card.hide();
    QCoreApplication::processEvents();
    QVERIFY(!card.property("antCardSpinnerTimerActive").toBool());
    const int stoppedUpdates = card.property("antCardSpinnerRegionUpdateCount").toInt();
    QTest::qWait(120);
    QCOMPARE(card.property("antCardSpinnerRegionUpdateCount").toInt(), stoppedUpdates);

    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    QTRY_VERIFY(card.property("antCardSpinnerTimerActive").toBool());
    card.setLoading(false);
    QVERIFY(!card.property("antCardSpinnerTimerActive").toBool());
    QCOMPARE(card.property("antCardLastUpdateMode").toString(), QStringLiteral("loading"));

    const int buildsBeforeSize = card.property("antCardPaintCacheBuildCount").toInt();
    card.setCardSize(Ant::CardSize::Small);
    card.grab();
    QVERIFY(card.property("antCardPaintCacheBuildCount").toInt() > buildsBeforeSize);
}

void TestAntDataDisplayA::emptyCachesLayoutAndIllustrationPixmap()
{
    const Ant::ThemeMode previousMode = antTheme->themeMode();
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    AntEmpty empty;
    empty.resize(280, 190);
    empty.setImageSize(QSize(137, 91));

    const QSize firstHint = empty.sizeHint();
    const int hintBuilds = empty.property("antEmptySizeHintBuildCount").toInt();
    const int hintHits = empty.property("antEmptySizeHintHitCount").toInt();
    QVERIFY(hintBuilds > 0);
    QCOMPARE(empty.sizeHint(), firstHint);
    QCOMPARE(empty.property("antEmptySizeHintBuildCount").toInt(), hintBuilds);
    QVERIFY(empty.property("antEmptySizeHintHitCount").toInt() > hintHits);

    empty.show();
    QVERIFY(QTest::qWaitForWindowExposed(&empty));
    empty.grab();
    const int layoutBuilds = empty.property("antEmptyLayoutCacheBuildCount").toInt();
    const int layoutHits = empty.property("antEmptyLayoutCacheHitCount").toInt();
    const int pixmapBuilds = empty.property("antEmptyIllustrationPixmapBuildCount").toInt();
    const int pixmapHits = empty.property("antEmptyIllustrationPixmapHitCount").toInt();
    QVERIFY(layoutBuilds > 0);
    QVERIFY(pixmapBuilds > 0);

    empty.grab();
    QCOMPARE(empty.property("antEmptyLayoutCacheBuildCount").toInt(), layoutBuilds);
    QVERIFY(empty.property("antEmptyLayoutCacheHitCount").toInt() > layoutHits);
    QCOMPARE(empty.property("antEmptyIllustrationPixmapBuildCount").toInt(), pixmapBuilds);
    QVERIFY(empty.property("antEmptyIllustrationPixmapHitCount").toInt() > pixmapHits);

    const int hintBuildsBeforeDescription = empty.property("antEmptySizeHintBuildCount").toInt();
    const int pixmapBuildsBeforeDescription = empty.property("antEmptyIllustrationPixmapBuildCount").toInt();
    empty.setDescription(QStringLiteral("Nothing matched the current filters"));
    QCOMPARE(empty.property("antEmptyLastUpdateMode").toString(), QStringLiteral("description"));
    empty.sizeHint();
    QVERIFY(empty.property("antEmptySizeHintBuildCount").toInt() > hintBuildsBeforeDescription);
    empty.grab();
    QCOMPARE(empty.property("antEmptyIllustrationPixmapBuildCount").toInt(), pixmapBuildsBeforeDescription);

    const int pixmapBuildsBeforeSize = empty.property("antEmptyIllustrationPixmapBuildCount").toInt();
    empty.setImageSize(QSize(143, 97));
    QCOMPARE(empty.property("antEmptyLastUpdateMode").toString(), QStringLiteral("imageSize"));
    empty.grab();
    QVERIFY(empty.property("antEmptyIllustrationPixmapBuildCount").toInt() > pixmapBuildsBeforeSize);

    auto* extra = new QLabel(QStringLiteral("Extra action"));
    empty.setExtraWidget(extra);
    const int extraGeometryBeforeResize = empty.property("antEmptyExtraGeometryUpdateCount").toInt();
    empty.resize(320, 220);
    QCoreApplication::processEvents();
    QVERIFY(empty.property("antEmptyExtraGeometryUpdateCount").toInt() > extraGeometryBeforeResize);

    const int pixmapBuildsBeforeTheme = empty.property("antEmptyIllustrationPixmapBuildCount").toInt();
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCOMPARE(empty.property("antEmptyLastUpdateMode").toString(), QStringLiteral("theme"));
    empty.grab();
    QVERIFY(empty.property("antEmptyIllustrationPixmapBuildCount").toInt() > pixmapBuildsBeforeTheme);

    antTheme->setThemeMode(previousMode);
}

void TestAntDataDisplayA::imageCachesScaledPixmapAndPreviewOverlay()
{
    const Ant::ThemeMode previousMode = antTheme->themeMode();
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    AntImage image;
    image.setSrc(QStringLiteral(":/qt-ant-design/images/image-basic.png"));
    image.setImgWidth(140);
    image.setImgHeight(96);
    image.resize(140, 96);
    image.show();
    QVERIFY(QTest::qWaitForWindowExposed(&image));

    image.grab();
    const int scaledBuilds = image.property("antImageScaledPixmapBuildCount").toInt();
    const int scaledHits = image.property("antImageScaledPixmapCacheHitCount").toInt();
    QVERIFY(scaledBuilds > 0);

    image.grab();
    QCOMPARE(image.property("antImageScaledPixmapBuildCount").toInt(), scaledBuilds);
    QVERIFY(image.property("antImageScaledPixmapCacheHitCount").toInt() > scaledHits);

    QEnterEvent enterEvent(QPointF(8, 8), QPointF(8, 8), QPointF(image.mapToGlobal(QPoint(8, 8))));
    QCoreApplication::sendEvent(&image, &enterEvent);
    QCOMPARE(image.property("antImageLastUpdateMode").toString(), QStringLiteral("hover"));
    image.grab();
    const int overlayBuilds = image.property("antImagePreviewOverlayPixmapBuildCount").toInt();
    const int overlayHits = image.property("antImagePreviewOverlayPixmapCacheHitCount").toInt();
    QVERIFY(overlayBuilds > 0);

    image.grab();
    QCOMPARE(image.property("antImagePreviewOverlayPixmapBuildCount").toInt(), overlayBuilds);
    QVERIFY(image.property("antImagePreviewOverlayPixmapCacheHitCount").toInt() > overlayHits);

    const int scaledBeforeAlt = image.property("antImageScaledPixmapBuildCount").toInt();
    image.setAlt(QStringLiteral("Fallback text only"));
    QCOMPARE(image.property("antImageLastUpdateMode").toString(), QStringLiteral("alt"));
    image.grab();
    QCOMPARE(image.property("antImageScaledPixmapBuildCount").toInt(), scaledBeforeAlt);

    const int scaledBeforeResize = image.property("antImageScaledPixmapBuildCount").toInt();
    image.setImgWidth(156);
    image.resize(156, 96);
    QCOMPARE(image.property("antImageLastUpdateMode").toString(), QStringLiteral("width"));
    image.grab();
    QVERIFY(image.property("antImageScaledPixmapBuildCount").toInt() > scaledBeforeResize);

    const int overlayBeforePreviewToggle = image.property("antImagePreviewOverlayPixmapBuildCount").toInt();
    image.setPreview(false);
    QCOMPARE(image.property("antImageLastUpdateMode").toString(), QStringLiteral("preview"));
    image.grab();
    QCOMPARE(image.property("antImagePreviewOverlayPixmapBuildCount").toInt(), overlayBeforePreviewToggle);

    image.setPreview(true);
    image.grab();
    QVERIFY(image.property("antImagePreviewOverlayPixmapBuildCount").toInt() > overlayBeforePreviewToggle);

    const int scaledBeforeTheme = image.property("antImageScaledPixmapBuildCount").toInt();
    const int overlayBeforeTheme = image.property("antImagePreviewOverlayPixmapBuildCount").toInt();
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCOMPARE(image.property("antImageLastUpdateMode").toString(), QStringLiteral("theme"));
    image.grab();
    QCOMPARE(image.property("antImageScaledPixmapBuildCount").toInt(), scaledBeforeTheme);
    QVERIFY(image.property("antImagePreviewOverlayPixmapBuildCount").toInt() > overlayBeforeTheme);

    antTheme->setThemeMode(previousMode);
}

void TestAntDataDisplayA::imageRejectsOversizedSourcesBeforeDecode()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString ordinaryPath = directory.filePath(QStringLiteral("ordinary.png"));
    QImage ordinary(24, 18, QImage::Format_ARGB32_Premultiplied);
    ordinary.fill(QColor(QStringLiteral("#1677ff")));
    QVERIFY(ordinary.save(ordinaryPath));

    AntImage image;
    QSignalSpy loadedSpy(&image, &AntImage::loadedChanged);
    QSignalSpy errorSpy(&image, &AntImage::loadErrorChanged);
    QSignalSpy failureSpy(&image, &AntImage::loadFailed);

    image.setSrc(ordinaryPath);
    QVERIFY(image.isLoaded());
    QVERIFY(image.loadError().isEmpty());
    QCOMPARE(image.property("antImageSourceFormat").toString(), QStringLiteral("png"));
    QCOMPARE(image.property("antImageSourceWidth").toInt(), 24);
    QCOMPARE(image.property("antImageSourceHeight").toInt(), 18);
    QCOMPARE(loadedSpy.count(), 1);
    QCOMPARE(failureSpy.count(), 0);

    QImage replacement(12, 10, QImage::Format_ARGB32_Premultiplied);
    replacement.fill(QColor(QStringLiteral("#52c41a")));
    QVERIFY(replacement.save(ordinaryPath));
    QVERIFY(image.reload());
    QVERIFY(image.isLoaded());
    QCOMPARE(image.property("antImageSourceWidth").toInt(), 12);
    QCOMPARE(image.property("antImageSourceHeight").toInt(), 10);

    const QString oversizedFilePath = directory.filePath(QStringLiteral("encoded-too-large.bin"));
    QFile oversizedFile(oversizedFilePath);
    QVERIFY(oversizedFile.open(QIODevice::WriteOnly));
    QVERIFY(oversizedFile.resize(32LL * 1024 * 1024 + 1));
    oversizedFile.close();

    QElapsedTimer timer;
    timer.start();
    image.setSrc(oversizedFilePath);
    QVERIFY2(timer.elapsed() < 1000, "encoded byte limit must reject before format parsing or decoding");
    QVERIFY(!image.isLoaded());
    QVERIFY(image.loadError().contains(QStringLiteral("encoded byte budget")));
    QCOMPARE(loadedSpy.count(), 2);
    QCOMPARE(failureSpy.count(), 1);

    const QString oversizedDimensionsPath = directory.filePath(QStringLiteral("dimensions-too-large.ppm"));
    QFile oversizedDimensions(oversizedDimensionsPath);
    QVERIFY(oversizedDimensions.open(QIODevice::WriteOnly));
    QCOMPARE(oversizedDimensions.write("P6\n40000 40000\n255\n"), qint64(19));
    oversizedDimensions.close();

    timer.restart();
    image.setSrc(oversizedDimensionsPath);
    QVERIFY2(timer.elapsed() < 1000, "dimension limit must reject from metadata before pixel decoding");
    QVERIFY(!image.isLoaded());
    QVERIFY2(image.loadError().contains(QStringLiteral("dimensions")), qPrintable(image.loadError()));
    QCOMPARE(failureSpy.count(), 2);
    QVERIFY(errorSpy.count() >= 2);

    const QString highDepthPath = directory.filePath(QStringLiteral("rgba64.png"));
    QImage highDepth(64, 48, QImage::Format_RGBA64);
    highDepth.fill(QColor(QStringLiteral("#1677ff")));
    QVERIFY(highDepth.save(highDepthPath, "PNG"));

    QImage decodedHighDepth;
    AntImageDecode::DecodeMetadata highDepthMetadata;
    QString highDepthError;
    QVERIFY2(AntImageDecode::read(highDepthPath, {}, &decodedHighDepth,
                                  &highDepthMetadata, &highDepthError),
             qPrintable(highDepthError));
    const qint64 highDepthPixels = static_cast<qint64>(highDepth.width()) * highDepth.height();
    QCOMPARE(highDepthMetadata.estimatedDecodedBytes,
             highDepthPixels * AntImageDecode::WorstCaseDecodedBytesPerPixel);
    QVERIFY(decodedHighDepth.sizeInBytes() > highDepthPixels * 4);
    QVERIFY(decodedHighDepth.sizeInBytes() <= highDepthMetadata.estimatedDecodedBytes);
    QCOMPARE(highDepthMetadata.stamp.encodedBytes, QFileInfo(highDepthPath).size());
}

void TestAntDataDisplayA::imageDecodeBudgetProperties()
{
    const auto expectedAllowed = [](int width, int height) {
        if (width <= 0 || height <= 0
            || width > AntImageDecode::MaxDimension
            || height > AntImageDecode::MaxDimension)
        {
            return false;
        }
        const qint64 pixels = static_cast<qint64>(width) * static_cast<qint64>(height);
        return pixels <= AntImageDecode::MaxPixelCount
            && pixels <= AntImageDecode::MaxDecodedBytes
                / AntImageDecode::WorstCaseDecodedBytesPerPixel;
    };

    const QVector<QSize> boundaries{
        QSize(),
        QSize(-1, 1),
        QSize(1, -1),
        QSize(1, 1),
        QSize(AntImageDecode::MaxDimension, 1),
        QSize(AntImageDecode::MaxDimension + 1, 1),
        QSize(4096, 4096),
        QSize(4096, 4097),
        QSize(8192, 8192),
        QSize(8192, 8193),
        QSize(AntImageDecode::MaxDimension, AntImageDecode::MaxDimension)
    };
    for (const QSize& size : boundaries)
    {
        qint64 pixels = -1;
        qint64 bytes = -1;
        const bool allowed = AntImageDecode::checkedDecodedBytes(size, &pixels, &bytes);
        QCOMPARE(allowed, expectedAllowed(size.width(), size.height()));
        if (allowed)
        {
            QCOMPARE(pixels, static_cast<qint64>(size.width()) * size.height());
            QCOMPARE(bytes, pixels * AntImageDecode::WorstCaseDecodedBytesPerPixel);
            QVERIFY(bytes <= AntImageDecode::MaxDecodedBytes);
        }
    }

    QRandomGenerator random(0x51A6E123u);
    for (int iteration = 0; iteration < 4096; ++iteration)
    {
        const int width = static_cast<int>(random.generate() % 100000u) - 25000;
        const int height = static_cast<int>(random.generate() % 100000u) - 25000;
        qint64 pixels = 0;
        qint64 bytes = 0;
        const bool allowed = AntImageDecode::checkedDecodedBytes(QSize(width, height), &pixels, &bytes);
        QCOMPARE(allowed, expectedAllowed(width, height));
        if (allowed)
        {
            QVERIFY(pixels > 0);
            QCOMPARE(bytes, pixels * AntImageDecode::WorstCaseDecodedBytesPerPixel);
            QVERIFY(pixels <= AntImageDecode::MaxPixelCount);
            QVERIFY(bytes <= AntImageDecode::MaxDecodedBytes);
        }
    }
}

void TestAntDataDisplayA::statisticFormattedValueCache()
{
    AntStatistic statistic;
    QCOMPARE(statistic.formattedValue(), QStringLiteral("0"));

    statistic.setValue(1234567.89);
    QCOMPARE(statistic.formattedValue(), QStringLiteral("1,234,567"));
    const QString roundedValue = statistic.formattedValue();
    QCOMPARE(statistic.formattedValue(), roundedValue);

    statistic.setPrecision(2);
    QCOMPARE(statistic.formattedValue(), QStringLiteral("1,234,567.89"));

    statistic.setGroupSeparator(QString());
    QCOMPARE(statistic.formattedValue(), QStringLiteral("1234567.89"));

    statistic.setGroupSeparator(QStringLiteral(" "));
    QCOMPARE(statistic.formattedValue(), QStringLiteral("1 234 567.89"));

    statistic.setValue(QDateTime::currentMSecsSinceEpoch() / 1000.0 + 65.0);
    statistic.setCountdownMode(true);
    statistic.setCountdownFormat(QStringLiteral("mm:ss"));
    const QRegularExpression countdownPattern(QStringLiteral("^01:0[0-5]$"));
    QVERIFY2(countdownPattern.match(statistic.formattedValue()).hasMatch(),
             qPrintable(QStringLiteral("unexpected countdown value: %1").arg(statistic.formattedValue())));

    statistic.setCountdownMode(false);
    QVERIFY(!statistic.formattedValue().contains(QLatin1Char(':')));
}

void TestAntDataDisplayA::cardTitlePaletteTracksTheme()
{
    const Ant::ThemeMode previousMode = antTheme->themeMode();
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    AntCard card(QStringLiteral("Card Title"));
    card.setMetaTitle(QStringLiteral("Meta Title"));

    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCoreApplication::processEvents();

    const auto labels = card.findChildren<QLabel*>();
    QLabel* titleLabel = nullptr;
    QLabel* metaTitleLabel = nullptr;
    for (QLabel* label : labels)
    {
        if (label->text() == QStringLiteral("Card Title"))
        {
            titleLabel = label;
        }
        else if (label->text() == QStringLiteral("Meta Title"))
        {
            metaTitleLabel = label;
        }
    }

    QVERIFY(titleLabel != nullptr);
    QVERIFY(metaTitleLabel != nullptr);
    QCOMPARE(titleLabel->palette().color(QPalette::WindowText), antTheme->tokens().colorText);
    QCOMPARE(metaTitleLabel->palette().color(QPalette::WindowText), antTheme->tokens().colorText);

    antTheme->setThemeMode(previousMode);
}

void TestAntDataDisplayA::cardExtraLinkAndBody()
{
    AntCard card(QStringLiteral("Overview"));
    card.setExtra(QStringLiteral("More"));
    card.setExtraClickable(true);
    card.setBodyWidget(new AntTypography(QStringLiteral("Project activity")));
    card.resize(261, card.sizeHint().height());
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    QCOMPARE(card.sizeHint().height(), 127);
    auto* link = card.findChild<AntTypography*>(QStringLiteral("ant-card-extra-link"));
    QVERIFY(link && link->isVisible());
    QCOMPARE(link->type(), Ant::TypographyType::Link);
    QCOMPARE(link->focusPolicy(), Qt::StrongFocus);
    QSignalSpy clicked(&card, &AntCard::extraClicked);
    QSignalSpy blocked(link, &AntTypography::linkOpenBlocked);
    QTest::mouseClick(link, Qt::LeftButton);
    QTest::keyClick(link, Qt::Key_Return);
    QCOMPARE(clicked.count(), 2);
    QCOMPARE(blocked.count(), 0);
    card.setExtraClickable(false);
    QVERIFY(link->isHidden());
    card.setExtraClickable(true);
    card.setExtra(QString());
    QVERIFY(link->isHidden());
}

void TestAntDataDisplayA::listRowsKeyboardAndScroll()
{
    AntList list;
    list.setBordered(true);
    list.addItems({QStringLiteral("Alpha"), QStringLiteral("Beta"), QStringLiteral("Gamma")});
    list.resize(261, list.sizeHint().height());
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));
    QCOMPARE(list.sizeHint().height(), 142);
    QCOMPARE(list.item(0)->geometry(), QRect(1, 1, 259, 47));
    QCOMPARE(list.item(1)->geometry(), QRect(1, 48, 259, 47));
    QCOMPARE(list.item(2)->geometry(), QRect(1, 95, 259, 46));
    QCOMPARE(list.maximumScrollOffset(), 0);
    list.setSplit(false);
    QCOMPARE(list.sizeHint().height(), 140);
    QCOMPARE(list.item(1)->y(), 47);
    list.setSplit(true);
    list.setBordered(false);
    QCOMPARE(list.item(0)->x(), 0);
    list.setBordered(true);

    list.addItems({QStringLiteral("Delta"), QStringLiteral("Epsilon"), QStringLiteral("Zeta")});
    list.item(1)->setFlags(Qt::ItemIsSelectable);
    list.item(2)->setFlags(list.item(2)->flags() | Qt::ItemIsUserCheckable);
    QSignalSpy activated(&list, &AntList::itemActivated);
    QTest::keyClick(&list, Qt::Key_Home);
    QCOMPARE(list.currentRow(), 0);
    QTest::keyClick(&list, Qt::Key_Down);
    QCOMPARE(list.currentRow(), 2);
    QTest::keyClick(&list, Qt::Key_Space);
    QCOMPARE(list.item(2)->checkState(), Qt::Checked);
    QTest::keyClick(&list, Qt::Key_Return);
    QCOMPARE(activated.count(), 1);
    QTest::keyClick(&list, Qt::Key_End);
    QCOMPARE(list.currentRow(), 5);
    QCOMPARE(list.verticalScrollOffset(), list.maximumScrollOffset());
    QTest::keyClick(&list, Qt::Key_PageUp);
    QVERIFY(list.currentRow() < 5);
    QTest::keyClick(&list, Qt::Key_Home);
    QCOMPARE(list.verticalScrollOffset(), 0);
}

void TestAntDataDisplayA::cardChromeAlignmentAndCustomization()
{
    // 上游 v6 对齐：extra 文本使用 colorText（extraColor 默认），不再是主色。
    AntCard chrome(QStringLiteral("Card Title"));
    chrome.setExtra(QStringLiteral("More"));
    QWidget* header = chrome.findChild<QWidget*>(QStringLiteral("ant-card-header"));
    QVERIFY(header != nullptr);
    // 头部高度按 Card.headerHeight 组件 token 推导，默认 56（fontSizeLG*1.5 + padding*2）。
    const QWidget* defaultHeader = chrome.findChild<QWidget*>(QStringLiteral("ant-card-header"));
    QCOMPARE(defaultHeader->minimumHeight(), 56);
    QCOMPARE(defaultHeader->maximumHeight(), 56);

    {
        auto labels = chrome.findChildren<QLabel*>();
        QLabel* extraLabel = nullptr;
        for (QLabel* label : labels)
        {
            if (label->text() == QStringLiteral("More"))
            {
                extraLabel = label;
                break;
            }
        }
        QVERIFY(extraLabel != nullptr);
        QCOMPARE(extraLabel->palette().color(QPalette::WindowText), antTheme->tokens().colorText);
    }

    // Card.headerHeight 组件 token 覆盖 → 主题生命周期触发 chrome 重建。
    antTheme->setComponentToken(QStringLiteral("Card"), QStringLiteral("headerHeight"), 48);
    QCoreApplication::processEvents();
    QCOMPARE(defaultHeader->minimumHeight(), 48);

    // small 尺寸缺省 38（fontSize*lineHeight + paddingXS*2）。
    chrome.setCardSize(Ant::CardSize::Small);
    QCOMPARE(defaultHeader->minimumHeight(), 38);
    chrome.setCardSize(Ant::CardSize::Default);
    QCOMPARE(defaultHeader->minimumHeight(), 48);

    antTheme->clearComponentTokens(QStringLiteral("Card"));
    QCoreApplication::processEvents();
    QCOMPARE(defaultHeader->minimumHeight(), 56);

    // Card.Grid（上游 contain-grid）：cell 包裹容器自带 cardPaddingBase 内边距、
    // body 网格零间距，1px 分隔线进入渲染路径。
    AntCard gridCard(QStringLiteral("Grid"));
    auto* body = gridCard.findChild<QWidget*>(QStringLiteral("ant-card-body"));
    QVERIFY(body != nullptr);
    auto* first = new QLabel(QStringLiteral("Cell A"), &gridCard);
    auto* second = new QLabel(QStringLiteral("Cell B"), &gridCard);
    gridCard.addGridItem(first);
    gridCard.addGridItem(second);
    auto* gridLayout = body->findChild<QGridLayout*>();
    QVERIFY(gridLayout != nullptr);
    QCOMPARE(gridLayout->spacing(), 0);
    QVERIFY2(gridLayout->contentsMargins() == QMargins(0, 0, 0, 0),
             "contain-grid body should have zero margins");
    const auto cells = body->findChildren<QWidget*>(QStringLiteral("ant-card-grid-cell"));
    QCOMPARE(cells.size(), 2);
    QCOMPARE(first->parent(), cells.at(0));
    QCOMPARE(second->parent(), cells.at(1));
    for (QWidget* cell : cells)
    {
        QVERIFY(cell->layout() != nullptr);
        const QMargins cellMargins = cell->layout()->contentsMargins();
        QVERIFY2(cellMargins == QMargins(antTheme->tokens().paddingLG,
                                         antTheme->tokens().paddingLG,
                                         antTheme->tokens().paddingLG,
                                         antTheme->tokens().paddingLG),
                 "grid cell should carry cardPaddingBase (paddingLG) padding");
    }
    gridCard.resize(360, 220);
    gridCard.show();
    QVERIFY(QTest::qWaitForWindowExposed(&gridCard));
    const QPixmap gridImage = gridCard.grab();
    QVERIFY(!gridImage.isNull());
    gridCard.hide();

    // 清空网格后 cell 容器随布局移除（deleteLater 需要事件循环派发）。
    gridCard.clearGridItems();
    QTRY_COMPARE_WITH_TIMEOUT(body->findChildren<QWidget*>(QStringLiteral("ant-card-grid-cell")).size(), 0, 3000);
}

void TestAntDataDisplayA::inlineIconTagAndBadge()
{
    AntTag tag(QStringLiteral("Close"));
    QCOMPARE(tag.sizeHint().height(), 22);
    const int width = tag.sizeHint().width();
    tag.setClosable(true);
    QCOMPARE(tag.sizeHint().width(), width + 13);
    tag.resize(tag.sizeHint());
    QSignalSpy closed(&tag, &AntTag::closeRequested);
    QTest::mousePress(&tag, Qt::LeftButton, Qt::NoModifier, QPoint(8, 11));
    QTest::mouseRelease(&tag, Qt::LeftButton, Qt::NoModifier, QPoint(tag.width() - 12, 11));
    QCOMPARE(closed.count(), 0);
    QTest::keyClick(&tag, Qt::Key_Return);
    QCOMPARE(closed.count(), 1);
    tag.setClosable(false);
    tag.setCheckable(true);
    QTest::keyClick(&tag, Qt::Key_Space);
    QVERIFY(tag.isChecked());
    tag.setEnabled(false);
    QTest::keyClick(&tag, Qt::Key_Space);
    QVERIFY(tag.isChecked());

    AntBadge badge(8);
    QCOMPARE(badge.sizeHint(), QSize(20, 20));
    badge.setSize(Ant::Size::Small);
    QCOMPARE(badge.sizeHint(), QSize(14, 14));
    badge.setBadgeMode(Ant::BadgeMode::Dot);
    QCOMPARE(badge.sizeHint(), QSize(6, 6));
    badge.setBadgeMode(Ant::BadgeMode::Default);
    badge.setCount(128);
    QVERIFY(badge.sizeHint().width() > badge.sizeHint().height());
    badge.resize(badge.sizeHint());
    QSignalSpy badgeClicks(&badge, &AntBadge::clicked);
    QTest::mousePress(&badge, Qt::LeftButton);
    QCOMPARE(badgeClicks.count(), 0);
    QTest::mouseRelease(&badge, Qt::LeftButton);
    QCOMPARE(badgeClicks.count(), 1);

    QWidget host;
    AntIcon loading(QStringLiteral("LoadingOutlined"), &host);
    loading.resize(24, 24);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    QTRY_VERIFY(loading.spinAngle() != 0);
    loading.setIconName(QStringLiteral("HeartTwoTone"));
    QCOMPARE(loading.spinAngle(), 0);
    loading.setDisabled(true);
    QImage image(loading.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    loading.render(&image);
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            QVERIFY(image.pixelColor(x, y) != antTheme->tokens().colorPrimary);
}

QTEST_MAIN(TestAntDataDisplayA)
#include "TestAntDataDisplayA.moc"
