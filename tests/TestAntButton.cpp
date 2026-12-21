#include <QSignalSpy>
#include <QPainter>
#include <QFocusFrame>
#include <QTest>
#include <QVBoxLayout>

#include "core/AntTheme.h"
#include "widgets/AntButton.h"

class TestAntButton : public QObject
{
    Q_OBJECT
private slots:
    void propertiesAndSignals();
    void cursorAndSizeParity();
    void loadingAndKeyboardActivation();
    void buttonBoundsAndFocus();
    void contentSizing();
    void layoutUsesPaintedBounds();
    void centeredIconPlacement();
    void namedIcon();
};

void TestAntButton::layoutUsesPaintedBounds()
{
    QWidget host;
    auto* column = new QVBoxLayout(&host);
    column->setContentsMargins(24, 16, 24, 16);
    column->setSpacing(8);
    auto* first = new AntButton("First", &host);
    auto* second = new AntButton("Second", &host);
    for (auto* button : {first, second})
    {
        button->setBlock(true);
        column->addWidget(button);
    }
    column->addStretch();
    host.resize(320, 160);
    host.show();
    for (auto size : {Ant::Size::Large, Ant::Size::Middle, Ant::Size::Small})
    {
        first->setSize(size);
        second->setSize(size);
        const int height = first->sizeHint().height();
        column->activate();
        QCOMPARE(first->geometry(), QRect(24, 16, 272, height));
        QCOMPARE(second->geometry(), first->geometry().translated(0, height + column->spacing()));
    }
}

void TestAntButton::namedIcon()
{
    AntButton button("Download");
    const int width = button.sizeHint().width();
    QSignalSpy changed(&button, &AntButton::buttonIconNameChanged);
    button.setButtonIconName("DownloadOutlined");
    QVERIFY(button.sizeHint().width() > width);
    button.setButtonIconName(" DownloadOutlined ");
    QCOMPARE(changed.count(), 1);
    button.setButtonIconType(Ant::IconType::Search);
    QCOMPARE(changed.count(), 2);
    QVERIFY(button.buttonIconName().isEmpty());
    button.setButtonIconName("AppleFilled");
    QCOMPARE(button.buttonIconType(), Ant::IconType::None);
    button.setButtonIconType(Ant::IconType::None);
    QCOMPARE(button.sizeHint().width(), width);
}

void TestAntButton::propertiesAndSignals()
{
    // Heap-allocate to avoid QProxyStyle destructor crash in test environment
    auto* btn = new AntButton;
    QCOMPARE(btn->buttonType(), Ant::ButtonType::Default);
    QCOMPARE(btn->buttonSize(), Ant::Size::Middle);
    QCOMPARE(btn->buttonShape(), Ant::ButtonShape::Default);
    QCOMPARE(btn->isLoading(), false);
    QCOMPARE(btn->isDanger(), false);
    QCOMPARE(btn->isGhost(), false);
    QCOMPARE(btn->isBlock(), false);

    QSignalSpy typeSpy(btn, &AntButton::buttonTypeChanged);
    btn->setButtonType(Ant::ButtonType::Primary);
    QCOMPARE(btn->buttonType(), Ant::ButtonType::Primary);
    QCOMPARE(typeSpy.count(), 1);
    QCOMPARE(typeSpy.at(0).at(0).value<Ant::ButtonType>(), Ant::ButtonType::Primary);

    QSignalSpy sizeSpy(btn, &AntButton::buttonSizeChanged);
    btn->setButtonSize(Ant::Size::Large);
    QCOMPARE(btn->buttonSize(), Ant::Size::Large);
    QCOMPARE(sizeSpy.count(), 1);

    QSignalSpy shapeSpy(btn, &AntButton::buttonShapeChanged);
    btn->setButtonShape(Ant::ButtonShape::Circle);
    QCOMPARE(btn->buttonShape(), Ant::ButtonShape::Circle);
    QCOMPARE(shapeSpy.count(), 1);

    QSignalSpy dangerSpy(btn, &AntButton::dangerChanged);
    btn->setDanger(true);
    QCOMPARE(btn->isDanger(), true);
    QCOMPARE(dangerSpy.count(), 1);

    QSignalSpy ghostSpy(btn, &AntButton::ghostChanged);
    btn->setGhost(true);
    QCOMPARE(btn->isGhost(), true);
    QCOMPARE(ghostSpy.count(), 1);

    QSignalSpy blockSpy(btn, &AntButton::blockChanged);
    btn->setBlock(true);
    QCOMPARE(btn->isBlock(), true);
    QCOMPARE(blockSpy.count(), 1);

    QCOMPARE(btn->iconPlacement(), Ant::IconPlacement::Start);
    QSignalSpy placementSpy(btn, &AntButton::iconPlacementChanged);
    btn->setIconPlacement(Ant::IconPlacement::End);
    QCOMPARE(btn->iconPlacement(), Ant::IconPlacement::End);
    QCOMPARE(placementSpy.count(), 1);

    QSignalSpy loadingSpy(btn, &AntButton::loadingChanged);
    btn->setLoading(true);
    QCOMPARE(btn->isLoading(), true);
    QCOMPARE(loadingSpy.count(), 1);

    QSize hint = btn->sizeHint();
    QVERIFY(hint.width() > 0);
    QVERIFY(hint.height() > 0);

    auto* btn2 = new AntButton("Click Me");
    QCOMPARE(btn2->text(), "Click Me");
}

void TestAntButton::cursorAndSizeParity()
{
    auto* btn = new AntButton("Button");
    QCOMPARE(btn->cursor().shape(), Qt::PointingHandCursor);

    btn->setLoading(true);
    QCOMPARE(btn->cursor().shape(), Qt::ArrowCursor);
    btn->resize(btn->sizeHint());
    btn->show();
    QVERIFY(QTest::qWaitForWindowExposed(btn));
    QVERIFY(btn->property("antButtonSpinnerTimerActive").toBool());
    const int initialAngle = btn->spinnerAngle();
    const int spinnerUpdatesBeforeWait = btn->property("antButtonSpinnerRegionUpdateCount").toInt();
    QTRY_VERIFY_WITH_TIMEOUT(btn->spinnerAngle() != initialAngle, 100);
    QVERIFY(btn->property("antButtonSpinnerRegionUpdateCount").toInt() > spinnerUpdatesBeforeWait);
    btn->hide();
    QVERIFY(!btn->property("antButtonSpinnerTimerActive").toBool());
    const int spinnerUpdatesWhileHidden = btn->property("antButtonSpinnerRegionUpdateCount").toInt();
    QTest::qWait(80);
    QCOMPARE(btn->property("antButtonSpinnerRegionUpdateCount").toInt(), spinnerUpdatesWhileHidden);

    btn->setEnabled(false);
    QCOMPARE(btn->cursor().shape(), Qt::ForbiddenCursor);

    auto* largeBtn = new AntButton("Large");
    largeBtn->setButtonSize(Ant::Size::Large);
    QCOMPARE(largeBtn->sizeHint().height(), antTheme->tokens().controlHeightLG);

    auto* smallBtn = new AntButton("Small");
    smallBtn->setButtonSize(Ant::Size::Small);
    QCOMPARE(smallBtn->sizeHint().height(), antTheme->tokens().controlHeightSM);
}

void TestAntButton::buttonBoundsAndFocus()
{
    QWidget root;
    root.resize(230, 90);
    AntButton button(QStringLiteral("Default"), &root);
    button.setGeometry(16, 16, 98, 32);
    AntButton next(QStringLiteral("Next"), &root);
    next.setGeometry(128, 16, 86, 32);
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    QCOMPARE(button.height(), antTheme->tokens().controlHeight);
    QSignalSpy clicks(&button, &QPushButton::clicked);
    QTest::mouseClick(&button, Qt::LeftButton, Qt::NoModifier, QPoint(1, 16));
    QCOMPARE(clicks.count(), 1);
    QFocusEvent in(QEvent::FocusIn, Qt::TabFocusReason);
    QCoreApplication::sendEvent(&button, &in);
    QVERIFY(button.isFocusVisibleState());
    QFocusFrame* frame = nullptr;
    for (auto* candidate : root.findChildren<QFocusFrame*>())
        if (candidate->widget() == &button)
            frame = candidate;
    QVERIFY(frame);
    const int margin = antTheme->tokens().lineWidthFocus + 1;
    QCOMPARE(frame->geometry(), button.geometry().adjusted(-margin, -margin, margin, margin));
    QVERIFY(frame->testAttribute(Qt::WA_TransparentForMouseEvents));
    QTest::mouseClick(&button, Qt::LeftButton);
    QVERIFY(!button.isFocusVisibleState());
    button.setEnabled(false);
    QVERIFY(!frame->widget());
}

void TestAntButton::loadingAndKeyboardActivation()
{
    AntButton button(QStringLiteral("Save"));
    button.setAutoDefault(false);
    button.setCheckable(true);
    button.resize(button.sizeHint());
    QSignalSpy clicks(&button, &QPushButton::clicked);
    QSignalSpy presses(&button, &QPushButton::pressed);
    button.setLoading(true);
    QTest::mouseClick(&button, Qt::LeftButton);
    QTest::keyClick(&button, Qt::Key_Space);
    QTest::keyClick(&button, Qt::Key_Return);
    QTest::keyClick(&button, Qt::Key_Enter);
    QCOMPARE(presses.count(), 0);
    QCOMPARE(clicks.count(), 0);
    QVERIFY(!button.isChecked());
    QVERIFY(!button.isDown());
    button.setLoading(false);

    QTest::mousePress(&button, Qt::LeftButton);
    QVERIFY(button.isDown());
    button.setLoading(true);
    QVERIFY(!button.isDown());
    QTest::mouseRelease(&button, Qt::LeftButton);
    QCOMPARE(clicks.count(), 0);
    button.setLoading(false);
    QTest::keyClick(&button, Qt::Key_Return);
    QCOMPARE(clicks.count(), 1);
    QVERIFY(button.isChecked());
    QVERIFY(button.isFocusVisibleState());
    QTest::keyClick(&button, Qt::Key_Enter);
    QTest::keyClick(&button, Qt::Key_Space);
    QCOMPARE(clicks.count(), 3);
    QTest::mouseClick(&button, Qt::LeftButton);
    QCOMPARE(clicks.count(), 4);
    QVERIFY(!button.isFocusVisibleState());
}

void TestAntButton::contentSizing()
{
    AntButton button;
    button.setButtonIconType(Ant::IconType::Search);
    for (auto size : {Ant::Size::Small, Ant::Size::Middle, Ant::Size::Large})
    {
        button.setSize(size);
        QCOMPARE(button.sizeHint().width(), button.sizeHint().height());
        button.setLoading(true);
        QCOMPARE(button.sizeHint().width(), button.sizeHint().height());
        button.setLoading(false);
    }
    button.setSize(Ant::Size::Middle);
    button.setButtonIconType(Ant::IconType::None);
    button.setText(QStringLiteral("确定"));
    const auto& token = antTheme->tokens();
    const int insets = 2 * token.padding;
    const int compact = button.fontMetrics().horizontalAdvance(button.text()) + insets;
    QCOMPARE(button.sizeHint().width(), button.fontMetrics().horizontalAdvance(QStringLiteral("确 定")) + insets);
    QCOMPARE(button.text(), QStringLiteral("确定"));
    button.setAutoInsertSpace(false);
    QCOMPARE(button.sizeHint().width(), compact);
    button.setAutoInsertSpace(true);
    button.setButtonType(Ant::ButtonType::Link);
    QCOMPARE(button.sizeHint().width(), compact);
    button.setButtonType(Ant::ButtonType::Primary);
    button.setButtonIconType(Ant::IconType::Search);
    QCOMPARE(button.sizeHint().width(), compact + token.fontSize + token.marginXS);
}

void TestAntButton::centeredIconPlacement()
{
    AntButton button(QStringLiteral("Find"));
    button.setBlock(true);
    button.resize(280, button.sizeHint().height());
    button.setButtonIconType(Ant::IconType::Search);
    button.setButtonIconColor(Qt::red);
    const auto iconCenter = [&button]() {
        QImage image(button.rect().size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        button.render(&image);
        QRect bounds;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
            {
                const QColor color = image.pixelColor(x, y);
                if (color.red() > 200 && color.green() < 80 && color.blue() < 80)
                    bounds |= QRect(x, y, 1, 1);
            }
        return bounds.center().x();
    };
    const int leading = iconCenter();
    QVERIFY(leading > 80 && leading < 140);
    button.setIconPlacement(Ant::IconPlacement::End);
    const int trailing = iconCenter();
    QVERIFY(trailing > 140 && trailing < 200);
    button.setLayoutDirection(Qt::RightToLeft);
    QCOMPARE(iconCenter(), leading);
}

QTEST_MAIN(TestAntButton)
#include "TestAntButton.moc"
