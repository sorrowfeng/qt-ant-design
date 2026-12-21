#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QSizePolicy>
#include <QTest>
#include <QVBoxLayout>
#include <QWidget>

#include <cmath>
#include <memory>

#include "core/AntTheme.h"
#include "styles/AntPopupShadow_p.h"
#include "widgets/AntAlert.h"
#include "widgets/AntBadge.h"
#include "widgets/AntButton.h"
#include "widgets/AntCalendar.h"
#include "widgets/AntCard.h"
#include "widgets/AntCheckBox.h"
#include "widgets/AntColorPicker.h"
#include "widgets/AntDatePicker.h"
#include "widgets/AntDescriptions.h"
#include "widgets/AntDialog.h"
#include "widgets/AntDrawer.h"
#include "widgets/AntDropdown.h"
#include "widgets/AntInputNumber.h"
#include "widgets/AntLayout.h"
#include "widgets/AntList.h"
#include "widgets/AntMessage.h"
#include "widgets/AntMenu.h"
#include "widgets/AntModal.h"
#include "widgets/AntNavItem.h"
#include "widgets/AntNotification.h"
#include "widgets/AntPagination.h"
#include "widgets/AntPopover.h"
#include "widgets/AntProgress.h"
#include "widgets/AntRadio.h"
#include "widgets/AntResult.h"
#include "widgets/AntSteps.h"
#include "widgets/AntSwitch.h"
#include "widgets/AntTabs.h"
#include "widgets/AntTable.h"
#include "widgets/AntTag.h"
#include "widgets/AntTypography.h"

class TestAntVisualRegression : public QObject
{
    Q_OBJECT

private slots:
    void primaryButtonKeepsTokenFill();
    void iconOnlyTextButtonKeepsIconCentered();
    void alertSemanticBackgroundsStayVisible();
    void progressStatusColorsStayVisible();
    void navigationActiveIndicatorsStayPrimary();
    void inputNumberHandlersStayVisible();
    void colorPickerTriggerBordersStayInsideFrame();
    void selectionControlsKeepPrimaryStateFills();
    void tagAndBadgeStatusColorsStayVisible();
    void feedbackSurfacesKeepElevatedTokenFill();
    void resultStatusIconKeepsTransparentBackground();
    void feedbackPopupShadowsStaySubtle();
    void modalShadowFadesBeforeDialogEdge();
    void popconfirmArrowSurfaceHasNoInternalSeam();
    void popupEffectShadowPaintsOutsidePanel();
    void dropdownShadowMatchesDatePicker();
    void largePopupShadowKeepsEdgeProfile();
    void darkPopupEdges();
    void dataDisplayBordersAndSeparatorsStayVisible();
    void showcaseModalPreviewKeepsContentReadable();
    void navigationAndLayoutStructureStayVisible();
    void stepsFirstIconKeepsLeftBorderVisible();
    void complexPopupSurfacesStayElevated();
    void lightAndDarkThemesRenderDifferentSurfaces();
};

namespace
{
class ThemeModeGuard
{
public:
    ThemeModeGuard()
        : m_original(antTheme->themeMode())
    {
    }

    ~ThemeModeGuard()
    {
        antTheme->setThemeMode(m_original);
        QCoreApplication::processEvents();
    }

private:
    Ant::ThemeMode m_original;
};

QImage renderWidget(QWidget* widget, const QSize& size)
{
    widget->resize(size);
    widget->ensurePolished();
    QCoreApplication::sendPostedEvents(widget, QEvent::Polish);
    widget->show();
    QCoreApplication::processEvents();
    // These snapshots exercise the resting state. On offscreen platforms
    // the virtual cursor can start inside a newly shown top-level widget.
    if (widget->underMouse())
    {
        widget->setAttribute(Qt::WA_UnderMouse, false);
        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(widget, &leave);
    }

    QImage image(size, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        widget->render(&painter, QPoint(), QRegion(), QWidget::DrawChildren);
    }
    widget->hide();
    return image;
}

QImage renderCurrentWidget(QWidget* widget)
{
    widget->ensurePolished();
    QCoreApplication::sendPostedEvents(widget, QEvent::Polish);
    QCoreApplication::processEvents();

    QImage image(widget->size(), QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        widget->render(&painter, QPoint(), QRegion(), QWidget::DrawChildren);
    }
    return image;
}

AntTypography* makeShowcaseModalText(const QString& text, QWidget* parent, bool paragraph = false, bool strong = false)
{
    auto* typography = new AntTypography(text, parent);
    typography->setParagraph(paragraph);
    typography->setStrong(strong);
    if (paragraph)
    {
        typography->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        typography->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    }
    return typography;
}

void applyShowcaseModalPreviewLayout(AntCard* modal)
{
    modal->bodyLayout()->setContentsMargins(24, 20, 24, 16);
    modal->bodyLayout()->setSpacing(10);
}

AntCard* makeShowcaseModalPreviewProbe()
{
    auto* modal = new AntCard;
    modal->setFixedSize(484, 196);
    modal->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    modal->setBordered(true);
    applyShowcaseModalPreviewLayout(modal);

    auto* header = new QWidget(modal->bodyWidget());
    header->setObjectName(QStringLiteral("showcaseModalHeaderProbe"));
    header->setFixedHeight(28);
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(8);
    headerLayout->addWidget(makeShowcaseModalText(QStringLiteral("Ant Design"), header, false, true));
    headerLayout->addStretch();

    auto* close = new AntButton(header);
    close->setButtonType(Ant::ButtonType::Text);
    close->setButtonIconType(Ant::IconType::Close);
    close->setFixedSize(28, 28);
    headerLayout->addWidget(close);
    modal->bodyLayout()->addWidget(header);

    auto* body = makeShowcaseModalText(
        QStringLiteral("Ant Design 使用 CSS-in-JS 技术以提供动态与混合主题的能力。与此同时，我们使用组件级别的 CSS-in-JS 解决方案，让你的应用获得更好的性能。"),
        modal->bodyWidget(),
        true);
    body->setObjectName(QStringLiteral("showcaseModalBodyProbe"));
    modal->bodyLayout()->addWidget(body, 1);

    auto* footer = new QWidget(modal->bodyWidget());
    footer->setObjectName(QStringLiteral("showcaseModalFooterProbe"));
    footer->setFixedHeight(32);
    auto* footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(0, 0, 0, 0);
    footerLayout->setSpacing(8);
    footerLayout->addStretch();

    auto* cancel = new AntButton(QStringLiteral("取消"), footer);
    cancel->setButtonSize(Ant::Size::Middle);
    cancel->setFixedWidth(64);
    footerLayout->addWidget(cancel);

    auto* ok = new AntButton(QStringLiteral("确定"), footer);
    ok->setButtonType(Ant::ButtonType::Primary);
    ok->setFixedWidth(64);
    footerLayout->addWidget(ok);
    modal->bodyLayout()->addWidget(footer);

    return modal;
}

void prepareHost(QWidget& host, const QSize& size, const QColor& background)
{
    QPalette palette = host.palette();
    palette.setColor(QPalette::Window, background);
    host.setPalette(palette);
    host.setAutoFillBackground(true);
    host.resize(size);
    host.show();
    QCoreApplication::processEvents();
}

bool nearColor(const QColor& actual, const QColor& expected, int tolerance)
{
    if (actual.alpha() < 24)
    {
        return false;
    }
    return std::abs(actual.red() - expected.red()) <= tolerance &&
           std::abs(actual.green() - expected.green()) <= tolerance &&
           std::abs(actual.blue() - expected.blue()) <= tolerance;
}

int countNearColor(const QImage& image, const QColor& target, int tolerance = 28)
{
    int count = 0;
    for (int y = 0; y < image.height(); ++y)
    {
        for (int x = 0; x < image.width(); ++x)
        {
            if (nearColor(image.pixelColor(x, y), target, tolerance))
            {
                ++count;
            }
        }
    }
    return count;
}

int countNearColor(const QImage& image, const QRect& rect, const QColor& target, int tolerance = 28)
{
    int count = 0;
    const QRect clipped = rect.intersected(image.rect());
    for (int y = clipped.top(); y <= clipped.bottom(); ++y)
    {
        for (int x = clipped.left(); x <= clipped.right(); ++x)
        {
            if (nearColor(image.pixelColor(x, y), target, tolerance))
            {
                ++count;
            }
        }
    }
    return count;
}

int countNearColorOnOuterEdge(const QImage& image, const QColor& target, int tolerance = 28)
{
    return countNearColor(image, QRect(0, 0, image.width(), 1), target, tolerance) +
           countNearColor(image, QRect(0, image.height() - 1, image.width(), 1), target, tolerance) +
           countNearColor(image, QRect(0, 0, 1, image.height()), target, tolerance) +
           countNearColor(image, QRect(image.width() - 1, 0, 1, image.height()), target, tolerance);
}

QRect nearColorBounds(const QImage& image, const QColor& target, int tolerance = 28)
{
    int left = image.width();
    int top = image.height();
    int right = -1;
    int bottom = -1;
    for (int y = 0; y < image.height(); ++y)
    {
        for (int x = 0; x < image.width(); ++x)
        {
            if (!nearColor(image.pixelColor(x, y), target, tolerance))
            {
                continue;
            }
            left = qMin(left, x);
            top = qMin(top, y);
            right = qMax(right, x);
            bottom = qMax(bottom, y);
        }
    }
    if (right < left || bottom < top)
    {
        return {};
    }
    return QRect(QPoint(left, top), QPoint(right, bottom));
}

qreal averageLuminance(const QImage& image)
{
    qreal total = 0;
    int count = 0;
    for (int y = 0; y < image.height(); ++y)
    {
        for (int x = 0; x < image.width(); ++x)
        {
            const QColor color = image.pixelColor(x, y);
            if (color.alpha() < 24)
            {
                continue;
            }
            total += 0.2126 * color.red() + 0.7152 * color.green() + 0.0722 * color.blue();
            ++count;
        }
    }
    return count > 0 ? total / count : 0;
}

QString countMessage(const char* name, int count, int expected)
{
    return QStringLiteral("%1 near-color pixels: %2, expected > %3")
        .arg(QString::fromLatin1(name))
        .arg(count)
        .arg(expected);
}

void assertNearColorPixels(const QImage& image, const QColor& color, int expected, const char* name, int tolerance = 28)
{
    const int pixels = countNearColor(image, color, tolerance);
    QVERIFY2(pixels > expected, qPrintable(countMessage(name, pixels, expected)));
}

int maxAlphaOutsideSurface(const QImage& image, const QRect& surface)
{
    int maxAlpha = 0;
    for (int y = 0; y < image.height(); ++y)
    {
        for (int x = 0; x < image.width(); ++x)
        {
            if (surface.contains(x, y))
            {
                continue;
            }
            maxAlpha = qMax(maxAlpha, image.pixelColor(x, y).alpha());
        }
    }
    return maxAlpha;
}
} // namespace

void TestAntVisualRegression::primaryButtonKeepsTokenFill()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    AntButton primary(QStringLiteral("Submit"));
    primary.setButtonType(Ant::ButtonType::Primary);
    const QImage primaryImage = renderWidget(&primary, QSize(140, 40));
    const int primaryPixels = countNearColor(primaryImage, antTheme->tokens().colorPrimary);
    QVERIFY2(primaryPixels > 900, qPrintable(countMessage("primary button", primaryPixels, 900)));

    AntButton defaultButton(QStringLiteral("Submit"));
    const QImage defaultImage = renderWidget(&defaultButton, QSize(140, 40));
    const int defaultPrimaryPixels = countNearColor(defaultImage, antTheme->tokens().colorPrimary);
    QVERIFY2(defaultPrimaryPixels < primaryPixels / 4,
             qPrintable(QStringLiteral("default button primary pixels: %1, primary button pixels: %2")
                            .arg(defaultPrimaryPixels)
                            .arg(primaryPixels)));
}

void TestAntVisualRegression::iconOnlyTextButtonKeepsIconCentered()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    AntButton closeButton;
    closeButton.setButtonType(Ant::ButtonType::Text);
    closeButton.setButtonIconType(Ant::IconType::Close);
    closeButton.setFixedSize(28, 28);
    const QImage image = renderWidget(&closeButton, QSize(28, 28));

    const QRect iconBounds = nearColorBounds(image, antTheme->tokens().colorText, 36);
    QVERIFY2(!iconBounds.isNull(), "close icon should render visible pixels");
    const int centerX = iconBounds.center().x();
    QVERIFY2(centerX >= 11 && centerX <= 17,
             qPrintable(QStringLiteral("icon-only close button center x: %1").arg(centerX)));
}

void TestAntVisualRegression::alertSemanticBackgroundsStayVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    auto assertAlertBackground = [](Ant::AlertType type, const QColor& color, const char* name) {
        AntAlert alert;
        alert.setTitle(QStringLiteral("Status"));
        alert.setDescription(QStringLiteral("Semantic background"));
        alert.setShowIcon(true);
        alert.setAlertType(type);
        const int pixels = countNearColor(renderWidget(&alert, QSize(280, 88)), color, 18);
        QVERIFY2(pixels > 3500, qPrintable(countMessage(name, pixels, 3500)));
    };

    assertAlertBackground(Ant::AlertType::Success, token.colorSuccessBg, "success alert");
    assertAlertBackground(Ant::AlertType::Warning, token.colorWarningBg, "warning alert");
    assertAlertBackground(Ant::AlertType::Error, token.colorErrorBg, "error alert");
}

void TestAntVisualRegression::progressStatusColorsStayVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntProgress successProgress;
    successProgress.setShowInfo(false);
    successProgress.setPercent(72);
    successProgress.setStatus(Ant::ProgressStatus::Success);
    const int successPixels = countNearColor(renderWidget(&successProgress, QSize(240, 32)), token.colorSuccess);
    QVERIFY2(successPixels > 500, qPrintable(countMessage("success progress", successPixels, 500)));

    AntProgress exceptionProgress;
    exceptionProgress.setShowInfo(false);
    exceptionProgress.setPercent(72);
    exceptionProgress.setStatus(Ant::ProgressStatus::Exception);
    const int exceptionPixels = countNearColor(renderWidget(&exceptionProgress, QSize(240, 32)), token.colorError);
    QVERIFY2(exceptionPixels > 500, qPrintable(countMessage("exception progress", exceptionPixels, 500)));
}

void TestAntVisualRegression::navigationActiveIndicatorsStayPrimary()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const QColor primary = antTheme->tokens().colorPrimary;

    AntTabs tabs;
    tabs.addTab(new QWidget, QStringLiteral("one"), QStringLiteral("One"));
    tabs.addTab(new QWidget, QStringLiteral("two"), QStringLiteral("Two"));
    tabs.setActiveKey(QStringLiteral("two"));
    const int tabsPrimaryPixels = countNearColor(renderWidget(&tabs, QSize(320, 120)), primary);
    QVERIFY2(tabsPrimaryPixels > 80, qPrintable(countMessage("tabs active", tabsPrimaryPixels, 80)));

    AntNavItem navItem(QStringLiteral("Dashboard"));
    navItem.setActive(true);
    const int navPrimaryPixels = countNearColor(renderWidget(&navItem, QSize(220, 36)), primary);
    QVERIFY2(navPrimaryPixels > 80, qPrintable(countMessage("nav item active", navPrimaryPixels, 80)));
}

void TestAntVisualRegression::inputNumberHandlersStayVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    // A 7px antialiased SVG has very few opaque pixels. Measure the two
    // centers separately and exclude the input value, frame and divider.
    const auto verifyArrows = [](const QImage& image) {
        const auto& t = antTheme->tokens();
        const int cx = image.width() - t.controlHeightSM / 2;
        for (const int cy : {image.height() / 4, image.height() * 3 / 4})
        {
            int ink = 0;
            for (int y = cy - 4; y < cy + 4; ++y)
                for (int x = cx - 5; x < cx + 5; ++x)
                {
                    const auto c = image.pixelColor(x, y);
                    if (c.alpha() && qAbs(c.lightness() - t.colorBgContainer.lightness()) > 20)
                        ++ink;
                }
            QVERIFY2(ink >= 4, qPrintable(QStringLiteral("handler centered at %1,%2 has %3 visible pixels")
                                         .arg(cx).arg(cy).arg(ink)));
        }
    };
    AntInputNumber inputNumber;
    inputNumber.setValue(24);
    inputNumber.setControlsProgress(1.0);
    const QImage lightImage = renderWidget(&inputNumber, QSize(220, 40));
    verifyArrows(lightImage);
    assertNearColorPixels(lightImage, antTheme->tokens().colorText, 10, "light input number value text", 36);

    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCoreApplication::processEvents();
    const auto& darkToken = antTheme->tokens();
    const QImage darkImage = renderWidget(&inputNumber, QSize(220, 40));
    assertNearColorPixels(darkImage, darkToken.colorBgContainer, 3500, "dark input number container surface", 18);
    assertNearColorPixels(darkImage, darkToken.colorText, 10, "dark input number value text", 36);
    verifyArrows(darkImage);

    antTheme->setThemeMode(Ant::ThemeMode::Default);
    QWidget page;
    auto* pageLayout = new QVBoxLayout(&page);
    pageLayout->setContentsMargins(32, 24, 32, 24);
    pageLayout->setSpacing(16);
    auto* card = new AntCard(QStringLiteral("Runtime Switch"));
    auto* containedInput = new AntInputNumber;
    // Use multiple glyphs so the foreground sample is stable across system fonts.
    containedInput->setValue(38);
    containedInput->setControlsVisible(false);
    containedInput->setFixedWidth(90);
    card->bodyLayout()->addWidget(containedInput, 0, Qt::AlignLeft);
    pageLayout->addWidget(card);
    pageLayout->addStretch();
    page.resize(360, 220);
    page.show();
    QCoreApplication::processEvents();
    renderCurrentWidget(&page);

    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    QCoreApplication::processEvents();
    if (QWidget* focusWidget = QApplication::focusWidget())
    {
        focusWidget->clearFocus();
    }
    page.setFocus(Qt::OtherFocusReason);
    QCoreApplication::processEvents();
    const QImage runtimeDarkImage = renderCurrentWidget(&page);
    const QRect inputRect(containedInput->mapTo(&page, QPoint(0, 0)), containedInput->QWidget::size());
    assertNearColorPixels(runtimeDarkImage.copy(inputRect), antTheme->tokens().colorText, 18,
                          "dark input number value after runtime theme switch", 36);
    page.hide();
}

void TestAntVisualRegression::colorPickerTriggerBordersStayInsideFrame()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntColorPicker normal(QColor(QStringLiteral("#1677ff")));
    // A shown top-level trigger can take focus automatically on the offscreen platform.
    normal.resize(32, 32);
    const QImage normalImage = renderCurrentWidget(&normal);
    QVERIFY(countNearColorOnOuterEdge(normalImage, token.colorBorder, 30) >= 64);
    QCOMPARE(nearColorBounds(normalImage, token.colorBorder, 30), normalImage.rect());

    AntColorPicker focused(QColor(QStringLiteral("#1677ff")));
    focused.resize(32, 32);
    focused.show();
    QVERIFY(QTest::qWaitForWindowExposed(&focused));
    QApplication::setActiveWindow(&focused);
    focused.setFocus(Qt::OtherFocusReason);
    QVERIFY(focused.hasFocus());
    QCoreApplication::processEvents();

    const QImage focusedImage = renderCurrentWidget(&focused);
    QVERIFY(countNearColorOnOuterEdge(focusedImage, token.colorPrimary, 30) >= 64);
    QCOMPARE(nearColorBounds(focusedImage, token.colorPrimary, 30), focusedImage.rect());
    focused.hide();
}

void TestAntVisualRegression::selectionControlsKeepPrimaryStateFills()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const QColor primary = antTheme->tokens().colorPrimary;

    AntCheckBox checkbox(QStringLiteral("Checked"));
    checkbox.setChecked(true);
    assertNearColorPixels(renderWidget(&checkbox, QSize(120, 32)), primary, 90, "checked checkbox");

    AntRadio radio(QStringLiteral("Selected"));
    radio.setChecked(true);
    assertNearColorPixels(renderWidget(&radio, QSize(120, 32)), primary, 60, "checked radio");

    AntSwitch switcher;
    switcher.setChecked(true);
    switcher.setHandleProgress(1.0);
    assertNearColorPixels(renderWidget(&switcher, QSize(72, 36)), primary, 420, "checked switch");

    AntTag checkableTag(QStringLiteral("Active"));
    checkableTag.setCheckable(true);
    checkableTag.setChecked(true);
    assertNearColorPixels(renderWidget(&checkableTag, QSize(92, 28)), primary, 1000, "checked tag");
}

void TestAntVisualRegression::tagAndBadgeStatusColorsStayVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntTag successTag(QStringLiteral("Successful"));
    successTag.setColor(QStringLiteral("success"));
    const QImage successTagImage = renderWidget(&successTag, QSize(96, 28));
    assertNearColorPixels(successTagImage, token.colorSuccessBg, 1000, "success tag bg", 18);
    assertNearColorPixels(successTagImage, token.colorSuccess, 60, "success tag text/border");

    AntTag errorTag(QStringLiteral("Error"));
    errorTag.setColor(QStringLiteral("error"));
    const QImage errorTagImage = renderWidget(&errorTag, QSize(80, 28));
    assertNearColorPixels(errorTagImage, token.colorErrorBg, 800, "error tag bg", 18);
    assertNearColorPixels(errorTagImage, token.colorError, 40, "error tag text/border");

    AntBadge countBadge(12);
    assertNearColorPixels(renderWidget(&countBadge, QSize(56, 32)), token.colorError, 120, "count badge fill");

    AntBadge successStatus;
    successStatus.setStatus(Ant::BadgeStatus::Success);
    successStatus.setText(QStringLiteral("Ready"));
    assertNearColorPixels(renderWidget(&successStatus, QSize(120, 32)), token.colorSuccess, 24, "success badge status");
}

void TestAntVisualRegression::feedbackSurfacesKeepElevatedTokenFill()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntMessage message;
    message.setText(QStringLiteral("Saved"));
    message.setMessageType(Ant::MessageType::Success);
    const QImage messageImage = renderWidget(&message, QSize(180, 52));
    assertNearColorPixels(messageImage, token.colorBgElevated, 3400, "message elevated surface", 12);
    assertNearColorPixels(messageImage, token.colorSuccess, 50, "message success icon");

    AntNotification notification;
    notification.setTitle(QStringLiteral("Notice"));
    notification.setDescription(QStringLiteral("Visual surface"));
    notification.setNotificationType(Ant::MessageType::Info);
    notification.setShowProgress(true);
    const QImage notificationImage = renderWidget(&notification, QSize(420, 140));
    assertNearColorPixels(notificationImage, token.colorBgElevated, 18000, "notification elevated surface", 12);
    assertNearColorPixels(notificationImage, token.colorPrimary, 80, "notification primary accent");
}

void TestAntVisualRegression::resultStatusIconKeepsTransparentBackground()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Dark);

    AntResult result(QStringLiteral("Done"));
    result.setStatus(Ant::ResultStatus::Success);
    result.setSubTitle(QStringLiteral("The status icon should not paint an opaque tile."));
    const QImage image = renderWidget(&result, QSize(320, 220));
    const QRect iconRect((image.width() - 72) / 2, 48, 72, 72);
    const int cornerSize = 12;
    const int whitePixels =
        countNearColor(image, QRect(iconRect.topLeft(), QSize(cornerSize, cornerSize)), QColor(255, 255, 255), 24) +
        countNearColor(image, QRect(iconRect.topRight() - QPoint(cornerSize - 1, 0), QSize(cornerSize, cornerSize)), QColor(255, 255, 255), 24) +
        countNearColor(image, QRect(iconRect.bottomLeft() - QPoint(0, cornerSize - 1), QSize(cornerSize, cornerSize)), QColor(255, 255, 255), 24) +
        countNearColor(image, QRect(iconRect.bottomRight() - QPoint(cornerSize - 1, cornerSize - 1), QSize(cornerSize, cornerSize)), QColor(255, 255, 255), 24);

    QVERIFY2(whitePixels < 16,
             qPrintable(QStringLiteral("AntResult dark icon corners contain %1 near-white pixels")
                            .arg(whitePixels)));
}

void TestAntVisualRegression::feedbackPopupShadowsStaySubtle()
{
    ThemeModeGuard guard;

    auto assertMessageShadow = [](Ant::ThemeMode mode, int maxExpected) {
        antTheme->setThemeMode(mode);
        AntMessage message;
        message.setText(QStringLiteral("Saved"));
        message.setMessageType(Ant::MessageType::Success);
        const QImage image = renderWidget(&message, QSize(180, 52));
        const int maxAlpha = maxAlphaOutsideSurface(image, QRect(8, 4, 164, 40));
        QVERIFY2(maxAlpha <= maxExpected,
                 qPrintable(QStringLiteral("message shadow max alpha: %1, expected <= %2")
                                .arg(maxAlpha)
                                .arg(maxExpected)));
    };

    auto assertNotificationShadow = [](Ant::ThemeMode mode, int maxExpected) {
        antTheme->setThemeMode(mode);
        AntNotification notification;
        notification.setTitle(QStringLiteral("Notice"));
        notification.setDescription(QStringLiteral("Visual surface"));
        notification.setNotificationType(Ant::MessageType::Info);
        const QImage image = renderWidget(&notification, QSize(420, 140));
        const int maxAlpha = maxAlphaOutsideSurface(image, QRect(18, 18, 384, 104));
        QVERIFY2(maxAlpha <= maxExpected,
                 qPrintable(QStringLiteral("notification shadow max alpha: %1, expected <= %2")
                                .arg(maxAlpha)
                                .arg(maxExpected)));
    };

    assertMessageShadow(Ant::ThemeMode::Default, 34);
    assertNotificationShadow(Ant::ThemeMode::Default, 34);
    assertMessageShadow(Ant::ThemeMode::Dark, 7);
    assertNotificationShadow(Ant::ThemeMode::Dark, 7);
}

void TestAntVisualRegression::modalShadowFadesBeforeDialogEdge()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    QWidget host;
    prepareHost(host, QSize(640, 420), token.colorBgLayout);
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    AntModal modal(&host);
    modal.setTitle(QStringLiteral("Delete item"));
    modal.setContent(QStringLiteral("This modal shadow should fade smoothly before the dialog widget edge."));
    modal.setOpen(true);
    QTest::qWait(300);

    QWidget* dialog = nullptr;
    const auto children = modal.findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget* child : children)
    {
        if (child && child->isVisible())
        {
            dialog = child;
            break;
        }
    }
    QVERIFY(dialog != nullptr);

    const QImage image = renderCurrentWidget(&host);
    const QColor maskColor = image.pixelColor(4, 4);
    auto colorDelta = [](const QColor& a, const QColor& b) {
        return qMax(std::abs(a.red() - b.red()),
                    qMax(std::abs(a.green() - b.green()), std::abs(a.blue() - b.blue())));
    };
    auto maxDeltaIn = [&](const QRect& rect) {
        int maxDelta = 0;
        const QRect clipped = rect.intersected(image.rect());
        for (int y = clipped.top(); y <= clipped.bottom(); ++y)
        {
            for (int x = clipped.left(); x <= clipped.right(); ++x)
            {
                maxDelta = qMax(maxDelta, colorDelta(image.pixelColor(x, y), maskColor));
            }
        }
        return maxDelta;
    };

    const QRect dialogRect = dialog->geometry();
    const int edgeDelta = qMax(maxDeltaIn(QRect(dialogRect.left(), dialogRect.top(), 2, dialogRect.height())),
                               qMax(maxDeltaIn(QRect(dialogRect.right() - 1, dialogRect.top(), 2, dialogRect.height())),
                                    qMax(maxDeltaIn(QRect(dialogRect.left(), dialogRect.top(), dialogRect.width(), 2)),
                                         maxDeltaIn(QRect(dialogRect.left(), dialogRect.bottom() - 1, dialogRect.width(), 2)))));
    QVERIFY2(edgeDelta <= 4,
             qPrintable(QStringLiteral("modal shadow should fade before the dialog widget edge; edge delta: %1")
                            .arg(edgeDelta)));

    modal.setOpen(false);
}

void TestAntVisualRegression::popconfirmArrowSurfaceHasNoInternalSeam()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const QColor elevated = antTheme->tokens().colorBgElevated;

    AntPopover popover;
    popover.setTitle(QStringLiteral("Delete the task?"));
    popover.setTitleIconType(Ant::IconType::ExclamationCircle);
    popover.setContent(QStringLiteral("This action cannot be undone."));
    popover.setPlacement(Ant::Placement::Bottom);
    popover.setArrowVisible(true);

    const QImage image = renderWidget(&popover, QSize(280, 132));
    const QRect bubble = image.rect().adjusted(8, 16, -8, -8);
    const QRect arrowJoin(bubble.center().x() - 5, bubble.top(), 11, 1);
    const int joinedPixels = countNearColor(image, arrowJoin, elevated, 4);

    QCOMPARE(joinedPixels, arrowJoin.width() * arrowJoin.height());
}

void TestAntVisualRegression::popupEffectShadowPaintsOutsidePanel()
{
    ThemeModeGuard guard;

    auto maxAlphaInStrip = [](const QImage& image, const QRect& strip) {
        int maxAlpha = 0;
        const QRect clipped = strip.intersected(image.rect());
        for (int y = clipped.top(); y <= clipped.bottom(); ++y)
        {
            for (int x = clipped.left(); x <= clipped.right(); ++x)
            {
                maxAlpha = qMax(maxAlpha, image.pixelColor(x, y).alpha());
            }
        }
        return maxAlpha;
    };

    auto assertPopupShadow = [](Ant::ThemeMode mode) {
        antTheme->setThemeMode(mode);
        const auto& token = antTheme->tokens();

        QImage image(QSize(152, 112), QImage::Format_ARGB32);
        image.fill(Qt::transparent);

        const QRect panel(32, 28, 72, 44);
        {
            QPainter painter(&image);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
            antTheme->drawEffectShadow(&painter, panel, 12, token.borderRadiusLG, 0.75);
            painter.setPen(QPen(token.colorBorderSecondary, token.lineWidth));
            painter.setBrush(token.colorBgElevated);
            painter.drawRoundedRect(QRectF(panel), token.borderRadiusLG, token.borderRadiusLG);
        }

        int shadowPixels = 0;
        const QRect shadowBounds = panel.adjusted(-22, -22, 22, 22).intersected(image.rect());
        for (int y = shadowBounds.top(); y <= shadowBounds.bottom(); ++y)
        {
            for (int x = shadowBounds.left(); x <= shadowBounds.right(); ++x)
            {
                if (!panel.contains(x, y) && image.pixelColor(x, y).alpha() > 0)
                {
                    ++shadowPixels;
                }
            }
        }

        QVERIFY2(shadowPixels > 120,
                 qPrintable(QStringLiteral("popup outside-shadow pixels: %1").arg(shadowPixels)));
    };

    auto assertSoftFeather = [maxAlphaInStrip](Ant::ThemeMode mode) {
        antTheme->setThemeMode(mode);
        const auto& token = antTheme->tokens();

        QImage image(QSize(176, 120), QImage::Format_ARGB32);
        image.fill(Qt::transparent);

        const QRect panel(36, 30, 78, 46);
        {
            QPainter painter(&image);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
            antTheme->drawEffectShadow(&painter, panel, 12, token.borderRadiusLG, 0.75);
            painter.setPen(Qt::NoPen);
            painter.setBrush(token.colorBgElevated);
            painter.drawRoundedRect(QRectF(panel), token.borderRadiusLG, token.borderRadiusLG);
        }

        const QRect sampleBand(panel.right() + 1, panel.top() + 8, 24, panel.height() - 16);
        const int nearAlpha = maxAlphaInStrip(image, QRect(sampleBand.left(), sampleBand.top(), 3, sampleBand.height()));
        const int midAlpha = maxAlphaInStrip(image, QRect(sampleBand.left() + 8, sampleBand.top(), 3, sampleBand.height()));
        const int farAlpha = maxAlphaInStrip(image, QRect(sampleBand.left() + 18, sampleBand.top(), 3, sampleBand.height()));

        const int sidePeakAlpha = qMax(nearAlpha, qMax(midAlpha, farAlpha));
        if (mode == Ant::ThemeMode::Dark)
            QVERIFY2(sidePeakAlpha <= 5, "dark shadow layers must retain the theme's low opacity");
        QVERIFY2(sidePeakAlpha > 0,
                 qPrintable(QStringLiteral("popup shadow side alpha should be visible: %1/%2/%3")
                                .arg(nearAlpha)
                                .arg(midAlpha)
                                .arg(farAlpha)));
        QVERIFY2(farAlpha <= 8,
                 qPrintable(QStringLiteral("popup shadow should be almost transparent at the feather edge; far alpha: %1")
                                .arg(farAlpha)));

        QImage popupImage(QSize(160, 140), QImage::Format_ARGB32);
        popupImage.fill(Qt::transparent);
        const QRect popupPanel(40, 40, 80, 48);
        {
            QPainter painter(&popupImage);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
            antTheme->drawEffectShadow(&painter, popupPanel, 16, token.borderRadiusLG, 0.75);
            painter.setPen(Qt::NoPen);
            painter.setBrush(token.colorBgElevated);
            painter.drawRoundedRect(QRectF(popupPanel), token.borderRadiusLG, token.borderRadiusLG);
        }

        const int clippedEdgeAlpha =
            qMax(maxAlphaInStrip(popupImage, QRect(0, 0, popupImage.width(), 2)),
                 qMax(maxAlphaInStrip(popupImage, QRect(0, popupImage.height() - 2, popupImage.width(), 2)),
                      qMax(maxAlphaInStrip(popupImage, QRect(0, 0, 2, popupImage.height())),
                           maxAlphaInStrip(popupImage, QRect(popupImage.width() - 2, 0, 2, popupImage.height())))));
        QVERIFY2(clippedEdgeAlpha <= 1,
                 qPrintable(QStringLiteral("popup shadow should fade before the popup edge; edge alpha: %1")
                                .arg(clippedEdgeAlpha)));

        QImage bottomShadowImage(QSize(160, 140), QImage::Format_ARGB32);
        bottomShadowImage.fill(Qt::transparent);
        {
            QPainter painter(&bottomShadowImage);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
            antTheme->drawEffectShadow(&painter, popupPanel, 16, token.borderRadiusLG, 0.75);
        }

        auto bottomAlphaAt = [&](int distance) {
            return maxAlphaInStrip(bottomShadowImage,
                                   QRect(popupPanel.left() + 12,
                                         popupPanel.y() + popupPanel.height() + distance,
                                         popupPanel.width() - 24,
                                         1));
        };
        const int edgeAlpha = bottomAlphaAt(1);
        const int bodyAlpha = qMax(bottomAlphaAt(4), bottomAlphaAt(6));
        const int tailAlpha = bottomAlphaAt(18);
        QVERIFY2(edgeAlpha > 0,
                 qPrintable(QStringLiteral("popup shadow should start immediately next to the panel edge; edge alpha: %1")
                                .arg(edgeAlpha)));
        QVERIFY2(edgeAlpha <= 18,
                 qPrintable(QStringLiteral("popup shadow beside the panel edge should stay soft, not read as a second border; edge alpha: %1")
                                .arg(edgeAlpha)));
        QVERIFY2(qMax(edgeAlpha, bodyAlpha) > tailAlpha,
                 qPrintable(QStringLiteral("popup bottom shadow should fade outward; peak/tail alpha: %1/%2")
                                .arg(qMax(edgeAlpha, bodyAlpha))
                                .arg(tailAlpha)));
        QVERIFY2(tailAlpha <= 6,
                 qPrintable(QStringLiteral("popup bottom shadow should be transparent at the far edge; tail alpha: %1")
                                .arg(tailAlpha)));
    };

    assertPopupShadow(Ant::ThemeMode::Default);
    assertPopupShadow(Ant::ThemeMode::Dark);
    assertSoftFeather(Ant::ThemeMode::Default);
    assertSoftFeather(Ant::ThemeMode::Dark);
}

void TestAntVisualRegression::dropdownShadowMatchesDatePicker()
{
    ThemeModeGuard guard;
    for (auto mode : {Ant::ThemeMode::Default, Ant::ThemeMode::Dark})
    {
        antTheme->setThemeMode(mode);
        QWidget host;
        host.resize(420, 250);
        AntDatePicker date(&host);
        date.setGeometry(50, 30, 180, 32);
        AntButton target(&host);
        target.setGeometry(245, 30, 120, 32);
        AntDropdown dropdown(&host);
        dropdown.setTrigger(Ant::DropdownTrigger::Click);
        dropdown.setTarget(&target);
        for (int i = 0; i < 5; ++i)
            dropdown.addItem(QString::number(i), QStringLiteral("Option %1").arg(i));
        host.show();
        QVERIFY(QTest::qWaitForWindowExposed(&host));

        date.setOpen(true);
        auto* calendar = date.findChild<QFrame*>();
        QTRY_VERIFY(calendar && calendar->isVisible());
        const QImage reference = renderCurrentWidget(calendar);
        date.setOpen(false);
        dropdown.setOpen(true);
        QTRY_VERIFY(dropdown.menu()->isVisible());
        const QImage actual = renderCurrentWidget(dropdown.menu()->window());
        dropdown.setOpen(false);

        // Compare straight edges, independent of the different panel sizes.
        constexpr int margin = 32;
        QVERIFY(reference.width() > 2 * margin && reference.height() > 2 * margin);
        QVERIFY(actual.width() > 2 * margin && actual.height() > 2 * margin);
        QCOMPARE(reference.pixelColor(reference.width() / 2, reference.height() - margin).alpha(),
                 mode == Ant::ThemeMode::Dark ? 7 : 34);
        for (int i = 0; i < margin; ++i)
        {
            QCOMPARE(actual.pixelColor(actual.width() / 2, actual.height() - margin + i),
                     reference.pixelColor(reference.width() / 2, reference.height() - margin + i));
            QCOMPARE(actual.pixelColor(i, actual.height() / 2),
                     reference.pixelColor(i, reference.height() / 2));
            QCOMPARE(actual.pixelColor(actual.width() - 1 - i, actual.height() / 2),
                     reference.pixelColor(reference.width() - 1 - i, reference.height() / 2));
        }
        // The calendar reserves only 12 pixels next to the trigger.
        constexpr int topMargin = 12;
        for (int i = 0; i < topMargin; ++i)
        {
            QCOMPARE(actual.pixelColor(actual.width() / 2, margin - topMargin + i),
                     reference.pixelColor(reference.width() / 2, i));
        }
    }
}

void TestAntVisualRegression::largePopupShadowKeepsEdgeProfile()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    auto shadow = [](const QSize& size) {
        QImage image(size, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        AntPopupShadow::drawForPanel(painter, AntPopupShadow::panelRect(image.rect()));
        painter.end();
        return image;
    };
    const QImage reference = shadow(QSize(352, 396));
    for (const QSize size : {QSize(800, 396), QSize(352, 900), QSize(800, 900)})
    {
        const QImage image = shadow(size);
        for (int i = 0; i < 32; ++i)
        {
            QCOMPARE(image.pixel(i, image.height() / 2), reference.pixel(i, reference.height() / 2));
            QCOMPARE(image.pixel(image.width() / 2, image.height() - 1 - i),
                     reference.pixel(reference.width() / 2, reference.height() - 1 - i));
            QCOMPARE(image.pixel(i, i), reference.pixel(i, i));
        }
    }
}

void TestAntVisualRegression::darkPopupEdges()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    AntDialog dialog;
    dialog.resize(368, 240);
    dialog.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dialog));
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    const auto& token = antTheme->tokens();
    const QImage frame = renderCurrentWidget(&dialog);
    // Transparent strips let a light window behind the dialog show through.
    const QRect r = frame.rect();
    for (const auto& point : {QPoint(r.center().x(), r.top()), QPoint(r.center().x(), r.bottom()),
                              QPoint(r.left(), r.center().y()), QPoint(r.right(), r.center().y())})
        QCOMPARE(frame.pixelColor(point), token.colorBgContainer);
    if (dialog.usesRoundedCorners())
        QCOMPARE(frame.pixelColor(0, 0).alpha(), 0);

    AntDropdown dropdown(&dialog);
    dropdown.setTrigger(Ant::DropdownTrigger::Click);
    dropdown.setTarget(dialog.contentWidget());
    dropdown.addItem("first", "First");
    dropdown.addItem("second", "Second");
    dropdown.setOpen(true);
    auto* menu = dropdown.menu();
    QTRY_VERIFY(menu->isVisible());
    const QImage popup = renderCurrentWidget(menu->window());
    const QRect panel = menu->geometry().adjusted(-4, -4, 4, 4);
    // The padding, menu and outermost pixels should form one elevated surface.
    const int x = panel.center().x();
    QCOMPARE(popup.pixelColor(x, panel.top()), token.colorBgElevated);
    QCOMPARE(popup.pixelColor(x, panel.bottom()), token.colorBgElevated);
    QCOMPARE(popup.pixelColor(menu->geometry().topLeft()), token.colorBgElevated);
    QCOMPARE(popup.pixelColor(panel.left(), panel.center().y()), token.colorBgElevated);
    QCOMPARE(popup.pixelColor(panel.right(), panel.center().y()), token.colorBgElevated);
    QVERIFY(popup.pixelColor(x, panel.top() - 1).alpha() <= 8);
    QVERIFY(popup.pixelColor(x, panel.bottom() + 1).alpha() <= 8);
    // Dock and list context menus explicitly enable the dark menu theme.
    menu->setMenuTheme(Ant::MenuTheme::Dark);
    const QImage darkMenu = renderCurrentWidget(menu->window());
    QCOMPARE(darkMenu.pixelColor(menu->geometry().topLeft()), token.colorBgElevated);
    dropdown.setOpen(false);
}

void TestAntVisualRegression::dataDisplayBordersAndSeparatorsStayVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntCard card(QStringLiteral("Card Title"));
    card.setExtra(QStringLiteral("More"));
    card.bodyLayout()->addWidget(new AntButton(QStringLiteral("Action"), &card));
    const QImage cardImage = renderWidget(&card, QSize(320, 160));
    assertNearColorPixels(cardImage, token.colorBgContainer, 22000, "card container surface", 12);
    assertNearColorPixels(cardImage, token.colorBorderSecondary, 600, "card border and header separator", 18);

    AntList list;
    list.setBordered(true);
    list.setSplit(true);
    list.setHeaderWidget(new QLabel(QStringLiteral("Header")));
    list.setFooterWidget(new QLabel(QStringLiteral("Footer")));
    for (const QString& text : {QStringLiteral("First item"), QStringLiteral("Second item")})
    {
        auto* item = new AntListItem;
        item->setContentWidget(new QLabel(text));
        list.addItem(item);
    }
    const QImage listImage = renderWidget(&list, QSize(360, 190));
    assertNearColorPixels(listImage, token.colorBorder, 700, "list outer/header/footer border", 18);
    assertNearColorPixels(listImage, token.colorSplit, 280, "list item split lines", 18);

    AntTableColumn nameColumn;
    nameColumn.title = QStringLiteral("Name");
    nameColumn.dataIndex = QStringLiteral("name");
    nameColumn.key = QStringLiteral("name");
    nameColumn.width = 160;

    AntTableColumn roleColumn;
    roleColumn.title = QStringLiteral("Role");
    roleColumn.dataIndex = QStringLiteral("role");
    roleColumn.key = QStringLiteral("role");
    roleColumn.width = 160;

    AntTableRow selectedRow;
    selectedRow.data.insert(QStringLiteral("name"), QStringLiteral("Alice"));
    selectedRow.data.insert(QStringLiteral("role"), QStringLiteral("Designer"));
    selectedRow.selected = true;

    AntTableRow normalRow;
    normalRow.data.insert(QStringLiteral("name"), QStringLiteral("Bob"));
    normalRow.data.insert(QStringLiteral("role"), QStringLiteral("Engineer"));

    AntTable table;
    table.setBordered(true);
    table.setRowSelection(Ant::TableSelectionMode::Checkbox);
    table.setPageSize(4);
    table.setColumns({nameColumn, roleColumn});
    table.setRows({selectedRow, normalRow});
    const QImage tableImage = renderWidget(&table, QSize(420, 180));
    assertNearColorPixels(tableImage, token.colorFillQuaternary, 9000, "table header and alternating fill", 18);
    assertNearColorPixels(tableImage, token.colorBorderSecondary, 1200, "table grid separators", 18);
    assertNearColorPixels(tableImage, token.colorPrimaryBg, 7000, "table selected row fill", 18);
    assertNearColorPixels(tableImage, token.colorPrimary, 120, "table selected checkbox fill");

    AntDescriptions descriptions;
    descriptions.setTitle(QStringLiteral("User Info"));
    descriptions.setBordered(true);
    descriptions.setColumnCount(2);
    descriptions.addItem(QStringLiteral("Name"), QStringLiteral("Alice"));
    descriptions.addItem(QStringLiteral("Role"), QStringLiteral("Designer"));
    const QImage descriptionsImage = renderWidget(&descriptions, QSize(420, 150));
    assertNearColorPixels(descriptionsImage, token.colorFillQuaternary, 7000, "descriptions label cells", 18);
    assertNearColorPixels(descriptionsImage, token.colorBgContainer, 12000, "descriptions content cells", 12);
    assertNearColorPixels(descriptionsImage, token.colorSplit, 1000, "descriptions cell borders", 18);

    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    const auto& darkToken = antTheme->tokens();
    AntCalendar calendar;
    const QImage calendarImage = renderWidget(&calendar, QSize(460, 340));
    assertNearColorPixels(calendarImage, darkToken.colorBgContainer, 80000, "dark calendar container surface", 5);
    const int staleLightCalendarPixels = countNearColor(calendarImage, QColor(QStringLiteral("#bfbfbf")), 18);
    QVERIFY2(staleLightCalendarPixels < 1200,
             qPrintable(QStringLiteral("dark calendar should not keep stale light viewport pixels: %1")
                            .arg(staleLightCalendarPixels)));
}

void TestAntVisualRegression::showcaseModalPreviewKeepsContentReadable()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);

    std::unique_ptr<AntCard> modal(makeShowcaseModalPreviewProbe());
    Q_UNUSED(renderWidget(modal.get(), QSize(484, 196)));

    auto* header = modal->findChild<QWidget*>(QStringLiteral("showcaseModalHeaderProbe"));
    auto* body = modal->findChild<AntTypography*>(QStringLiteral("showcaseModalBodyProbe"));
    auto* footer = modal->findChild<QWidget*>(QStringLiteral("showcaseModalFooterProbe"));
    QVERIFY(header);
    QVERIFY(body);
    QVERIFY(footer);

    const QMargins margins = modal->bodyLayout()->contentsMargins();
    QCOMPARE(margins.left(), 24);
    QCOMPARE(margins.top(), 20);
    QCOMPARE(margins.right(), 24);
    QCOMPARE(margins.bottom(), 16);
    QCOMPARE(header->height(), 28);
    QCOMPARE(footer->height(), 32);
    QVERIFY(body->width() > 360);

    const int bodyRequiredHeight = body->heightForWidth(body->width());
    QVERIFY2(body->height() >= bodyRequiredHeight,
             qPrintable(QStringLiteral("showcase modal paragraph is clipped: actual %1, required %2")
                            .arg(body->height())
                            .arg(bodyRequiredHeight)));

    const int headerTop = header->mapTo(modal.get(), QPoint(0, 0)).y();
    const int footerBottom = footer->mapTo(modal.get(), QPoint(0, footer->height())).y();
    QVERIFY2(headerTop >= 18 && headerTop <= 24,
             qPrintable(QStringLiteral("showcase modal header moved out of expected top band: %1").arg(headerTop)));
    QVERIFY2(footerBottom <= modal->height() - 14,
             qPrintable(QStringLiteral("showcase modal footer is clipped at bottom: %1").arg(footerBottom)));
}

void TestAntVisualRegression::navigationAndLayoutStructureStayVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntMenu menu;
    menu.setMode(Ant::MenuMode::Vertical);
    menu.addItem(QStringLiteral("home"), QStringLiteral("Home"), Ant::IconType::Home);
    menu.addItem(QStringLiteral("reports"), QStringLiteral("Reports"), Ant::IconType::Setting);
    menu.addDivider();
    menu.addItem(QStringLiteral("alerts"), QStringLiteral("Alerts"), Ant::IconType::Bell, QStringLiteral("8"));
    menu.setSelectedKey(QStringLiteral("reports"));
    const QImage menuImage = renderWidget(&menu, QSize(260, 160));
    assertNearColorPixels(menuImage, token.colorBgContainer, 26000, "menu container surface", 12);
    assertNearColorPixels(menuImage, token.colorPrimaryBg, 3500, "menu selected item fill", 18);
    // In the second 40px row, the 14px icon and the normal-weight label
    // must each be primary. A solid underline must not mask missing glyphs.
    QVERIFY(countNearColor(menuImage, QRect(20, 61, 14, 14), token.colorPrimary, 42) > 16);
    QVERIFY(countNearColor(menuImage, QRect(44, 57, 80, 22), token.colorPrimary, 42) > 55);
    assertNearColorPixels(menuImage, token.colorSplit, 120, "menu divider", 18);

    AntPagination pagination;
    pagination.setTotal(180);
    pagination.setCurrent(4);
    pagination.setShowTotal(true);
    pagination.setShowSizeChanger(true);
    pagination.setShowQuickJumper(true);
    const QImage paginationImage = renderWidget(&pagination, QSize(640, 48));
    assertNearColorPixels(paginationImage, token.colorBgContainer, 7000, "pagination item surfaces", 12);
    assertNearColorPixels(paginationImage, token.colorBorder, 200, "pagination input borders", 18);
    // Default AntD 6 page numbers and arrows have a transparent border.
    AntPagination pages;
    pages.setTotal(50);
    pages.setCurrent(2);
    const QImage pageImage = renderWidget(&pages, pages.sizeHint());
    QCOMPARE(pageImage.pixelColor(40, 16).rgb(), token.colorBgContainer.rgb());
    QCOMPARE(pageImage.pixelColor(80, 16).rgb(), token.colorPrimary.rgb());
    assertNearColorPixels(paginationImage, token.colorPrimary, 80, "pagination active page");
    assertNearColorPixels(paginationImage, token.colorTextSecondary, 120, "pagination total text", 36);

    AntSteps steps;
    steps.addStep(QStringLiteral("Login"), QStringLiteral("Done"), QString(), Ant::StepStatus::Finish);
    steps.addStep(QStringLiteral("Profile"), QStringLiteral("In progress"));
    steps.addStep(QStringLiteral("Review"), QStringLiteral("Needs attention"), QString(), Ant::StepStatus::Error);
    steps.addStep(QStringLiteral("Done"), QStringLiteral("Waiting"));
    steps.setCurrentIndex(1);
    const QImage stepsImage = renderWidget(&steps, QSize(720, 104));
    assertNearColorPixels(stepsImage, token.colorPrimary, 700, "steps process and finish color", 28);
    assertNearColorPixels(stepsImage, token.colorPrimaryBg, 500, "steps finished icon fill", 18);
    assertNearColorPixels(stepsImage, token.colorError, 500, "steps error state", 28);
    assertNearColorPixels(stepsImage, token.colorSplit, 300, "steps wait connector", 28);

    AntLayout layout;
    layout.setBorderRadius(8);
    auto* sider = new AntLayoutSider;
    sider->setWidth(120);
    sider->setCollapsible(true);
    layout.addSider(sider);
    layout.setHeader(new AntLayoutHeader);
    layout.setContent(new AntLayoutContent);
    layout.setFooter(new AntLayoutFooter);
    const QImage layoutImage = renderWidget(&layout, QSize(480, 260));
    assertNearColorPixels(layoutImage, token.colorBgLayout, 56000, "layout background and footer", 12);
    QCOMPARE(layoutImage.pixelColor(360, 120), token.colorBgLayout);
    assertNearColorPixels(layoutImage, QColor(0, 21, 41), 34000, "layout header and sider dark surface", 12);

    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    const auto& darkToken = antTheme->tokens();
    AntLayout darkLayout;
    darkLayout.setBorderRadius(8);
    darkLayout.setHeader(new AntLayoutHeader);
    darkLayout.setContent(new AntLayoutContent);
    darkLayout.setFooter(new AntLayoutFooter);
    const QImage darkLayoutImage = renderWidget(&darkLayout, QSize(480, 260));
    assertNearColorPixels(darkLayoutImage, darkToken.colorBgLayout, 30000, "dark layout footer surface", 12);
    const int staleLightFooterPixels = countNearColor(darkLayoutImage, QColor(QStringLiteral("#f0f2f5")), 18);
    QVERIFY2(staleLightFooterPixels < 800,
             qPrintable(QStringLiteral("dark layout should not keep stale light footer pixels: %1")
                            .arg(staleLightFooterPixels)));
}

void TestAntVisualRegression::stepsFirstIconKeepsLeftBorderVisible()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const QColor primary = antTheme->tokens().colorPrimary;

    AntSteps steps;
    steps.addStep(QStringLiteral("First"));
    steps.addStep(QStringLiteral("Second"));
    steps.addStep(QStringLiteral("Third"));
    steps.setCurrentIndex(0);

    const QImage image = renderWidget(&steps, QSize(520, 96));
    const QRect primaryBounds = nearColorBounds(image, primary, 28);
    QVERIFY2(!primaryBounds.isNull(), "steps process icon should render primary pixels");
    QVERIFY2(primaryBounds.left() >= 2,
             qPrintable(QStringLiteral("first steps icon touches the widget edge at x=%1")
                            .arg(primaryBounds.left())));
    QCOMPARE(countNearColor(image, QRect(0, 0, 2, image.height()), primary, 28), 0);
}

void TestAntVisualRegression::complexPopupSurfacesStayElevated()
{
    ThemeModeGuard guard;
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const auto& token = antTheme->tokens();

    AntMenu popupSource;
    popupSource.setMode(Ant::MenuMode::Horizontal);
    popupSource.addSubMenu(QStringLiteral("products"), QStringLiteral("Products"), Ant::IconType::Setting);
    popupSource.addSubItem(QStringLiteral("products"), QStringLiteral("analytics"), QStringLiteral("Analytics"));
    popupSource.addSubItem(QStringLiteral("products"), QStringLiteral("billing"), QStringLiteral("Billing"));
    popupSource.resize(popupSource.sizeHint());
    popupSource.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popupSource));
    QTest::mouseClick(&popupSource, Qt::LeftButton, Qt::NoModifier, QPoint(24, 20));

    AntMenu* popupMenu = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT(([&]() {
        const auto menus = popupSource.findChildren<AntMenu*>();
        for (AntMenu* candidate : menus)
        {
            if (candidate && candidate->isVisible())
            {
                popupMenu = candidate;
                return true;
            }
        }
        return false;
    })(), 300);
    QWidget* popupPanel = popupMenu->parentWidget();
    QVERIFY(popupPanel != nullptr);
    const QRect popupSurface = popupPanel->rect().adjusted(32, 32, -32, -32);
    QVERIFY2(popupMenu->geometry().left() > popupSurface.left(),
             "horizontal submenu content should leave the popup left edge visible");
    QVERIFY2(popupMenu->geometry().top() > popupSurface.top(),
             "horizontal submenu content should leave the popup top edge visible");
    QVERIFY2(popupMenu->geometry().right() < popupSurface.right(),
             "horizontal submenu content should leave the popup right edge visible");
    QVERIFY2(popupMenu->geometry().bottom() < popupSurface.bottom(),
             "horizontal submenu content should leave the popup bottom edge visible");
    QTest::qWait(180);
    const QImage submenuImage = renderCurrentWidget(popupPanel);
    assertNearColorPixels(submenuImage, token.colorBgElevated, 8500, "submenu popup elevated surface", 12);
    const int centerX = popupSurface.center().x();
    QCOMPARE(submenuImage.pixelColor(centerX, popupSurface.top()), token.colorBgElevated);
    QCOMPARE(submenuImage.pixelColor(centerX, popupSurface.bottom()), token.colorBgElevated);
    QCOMPARE(submenuImage.pixelColor(centerX, popupSurface.bottom() + 1).alpha(), 34);
    QVERIFY(submenuImage.pixelColor(centerX, popupSurface.bottom() + 32).alpha() <= 2);

    AntPopover popover;
    popover.setTitle(QStringLiteral("Popover Title"));
    popover.setTitleIconType(Ant::IconType::InfoCircle);
    popover.setContent(QStringLiteral("Elevated popover body"));
    popover.setPlacement(Ant::Placement::Bottom);
    popover.setArrowVisible(true);
    const QImage popoverImage = renderWidget(&popover, QSize(280, 132));
    assertNearColorPixels(popoverImage, token.colorBgElevated, 19000, "popover elevated surface", 12);
    assertNearColorPixels(popoverImage, token.colorPrimary, 70, "popover title icon");

    QWidget modalHost;
    prepareHost(modalHost, QSize(640, 420), token.colorBgLayout);
    QVERIFY(QTest::qWaitForWindowExposed(&modalHost));
    AntModal modal(&modalHost);
    modal.setTitle(QStringLiteral("Modal Title"));
    modal.setContent(QStringLiteral("Dialog content"));
    modal.setCommandIconType(Ant::IconType::InfoCircle);
    modal.setOpen(true);
    QTest::qWait(280);
    const QImage modalImage = renderCurrentWidget(&modalHost);
    assertNearColorPixels(modalImage, token.colorBgElevated, 54000, "modal elevated dialog", 12);
    assertNearColorPixels(modalImage, token.colorPrimary, 950, "modal primary action and icon", 28);
    modal.setOpen(false);

    QWidget drawerHost;
    prepareHost(drawerHost, QSize(640, 420), token.colorBgLayout);
    QVERIFY(QTest::qWaitForWindowExposed(&drawerHost));
    AntDrawer drawer(&drawerHost);
    drawer.setTitle(QStringLiteral("Drawer Title"));
    drawer.setDrawerWidth(260);
    drawer.setPlacement(Ant::Placement::Right);
    drawer.setBodyWidget(new QLabel(QStringLiteral("Drawer body")));
    drawer.setOpen(true);
    QTest::qWait(240);
    const QImage drawerImage = renderCurrentWidget(&drawerHost);
    assertNearColorPixels(drawerImage, token.colorBgContainer, 94000, "drawer panel surface", 12);
    assertNearColorPixels(drawerImage, token.colorBorderSecondary, 220, "drawer header divider", 18);
    drawer.setOpen(false);
}

void TestAntVisualRegression::lightAndDarkThemesRenderDifferentSurfaces()
{
    ThemeModeGuard guard;

    AntCard lightCard(QStringLiteral("Theme Surface"));
    lightCard.bodyLayout()->addWidget(new AntButton(QStringLiteral("Action"), &lightCard));
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    const QImage lightImage = renderWidget(&lightCard, QSize(280, 140));
    const qreal lightLuminance = averageLuminance(lightImage);

    AntCard darkCard(QStringLiteral("Theme Surface"));
    darkCard.bodyLayout()->addWidget(new AntButton(QStringLiteral("Action"), &darkCard));
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    const QImage darkImage = renderWidget(&darkCard, QSize(280, 140));
    const qreal darkLuminance = averageLuminance(darkImage);

    QVERIFY2(std::abs(lightLuminance - darkLuminance) > 40.0,
             qPrintable(QStringLiteral("light luminance: %1, dark luminance: %2")
                            .arg(lightLuminance)
                            .arg(darkLuminance)));
}

QTEST_MAIN(TestAntVisualRegression)
#include "TestAntVisualRegression.moc"
