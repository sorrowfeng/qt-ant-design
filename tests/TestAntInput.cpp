#include <QCoreApplication>
#include <QEnterEvent>
#include <QFocusFrame>
#include <QFocusEvent>
#include <QImage>
#include <QLayout>
#include <QPainter>
#include <QPixmap>
#include <QSignalSpy>
#include <QTest>

#include "core/AntTheme.h"
#include "widgets/AntInput.h"

class TestAntInput : public QObject
{
    Q_OBJECT
private slots:
    void propertiesAndSignals();
    void outlinedFrameStaysVisibleAroundLineEdit();
    void performanceCachesAndScopedUpdates();
    void clearActionAndSearch();
    void focusedEditorDestruction();
    void variantColorsAndInsets();
    void hoverAndFocusStatusColors();
    void focusRingTracksControl();
    void otpEditingAndPaste();
};

namespace
{
QImage renderInput(AntInput* input)
{
    input->ensurePolished();
    input->layout()->activate();
    input->show();
    QApplication::setActiveWindow(input);
    input->lineEdit()->setFocus(Qt::OtherFocusReason);
    QTest::qWait(240);

    QImage image(input->QWidget::size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    input->render(&painter, QPoint(), QRegion(), QWidget::DrawChildren);
    input->hide();
    return image;
}

QColor sampleFrame(AntInput& input, int y)
{
    input.layout()->activate();
    QImage image(input.QWidget::size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    input.render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    return image.pixelColor(30, y);
}

bool closeToColor(const QColor& color, const QColor& target)
{
    return color.alpha() > 80 &&
           qAbs(color.red() - target.red()) <= 48 &&
           qAbs(color.green() - target.green()) <= 64 &&
           qAbs(color.blue() - target.blue()) <= 64;
}

int countPrimaryPixelsOnRows(const QImage& image, const QList<int>& rows)
{
    const QColor primary = antTheme->tokens().colorPrimary;
    int count = 0;
    for (const int y : rows)
    {
        if (y < 0 || y >= image.height())
        {
            continue;
        }
        for (int x = 28; x < image.width() - 28; ++x)
        {
            if (closeToColor(image.pixelColor(x, y), primary))
            {
                ++count;
            }
        }
    }
    return count;
}
} // namespace

void TestAntInput::propertiesAndSignals()
{
    auto* input = new AntInput;
    QCOMPARE(input->text(), QString());
    QCOMPARE(input->inputSize(), Ant::Size::Middle);
    QCOMPARE(input->status(), Ant::Status::Normal);
    QCOMPARE(input->variant(), Ant::Variant::Outlined);
    QCOMPARE(input->allowClear(), false);
    QCOMPARE(input->isPasswordMode(), false);
    QCOMPARE(input->isSearchMode(), false);
    QCOMPARE(input->placeholderText(), QString());
    QCOMPARE(input->isReadOnly(), false);
    QCOMPARE(input->maxLength(), 32767);
    QCOMPARE(input->echoMode(), QLineEdit::Normal);
    QCOMPARE(input->alignment(), Qt::AlignLeft | Qt::AlignVCenter);

    QSignalSpy textSpy(input, &AntInput::textChanged);
    input->setText("hello");
    QCOMPARE(input->text(), "hello");
    QCOMPARE(textSpy.count(), 1);

    input->setPlaceholderText("Enter text");
    QCOMPARE(input->placeholderText(), "Enter text");
    QCOMPARE(input->lineEdit()->placeholderText(), "Enter text");

    input->setReadOnly(true);
    QCOMPARE(input->isReadOnly(), true);
    QCOMPARE(input->lineEdit()->isReadOnly(), true);
    input->setReadOnly(false);

    input->setMaxLength(4);
    QCOMPARE(input->maxLength(), 4);
    input->setText("abcdef");
    QCOMPARE(input->text(), "abcd");

    input->setEchoMode(QLineEdit::Password);
    QCOMPARE(input->echoMode(), QLineEdit::Password);
    QCOMPARE(input->lineEdit()->echoMode(), QLineEdit::Password);

    input->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(input->alignment(), Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(input->lineEdit()->alignment(), Qt::AlignRight | Qt::AlignVCenter);

    input->setCursorPosition(2);
    QCOMPARE(input->cursorPosition(), 2);
    input->selectAll();
    QVERIFY(input->hasSelectedText());
    QCOMPARE(input->selectedText(), QStringLiteral("abcd"));
    input->deselect();
    QVERIFY(!input->hasSelectedText());
    input->clear();
    QCOMPARE(input->text(), QString());

    QSignalSpy sizeSpy(input, &AntInput::inputSizeChanged);
    input->setInputSize(Ant::Size::Large);
    QCOMPARE(input->inputSize(), Ant::Size::Large);
    QCOMPARE(sizeSpy.count(), 1);

    QSignalSpy statusSpy(input, &AntInput::statusChanged);
    input->setStatus(Ant::Status::Error);
    QCOMPARE(input->status(), Ant::Status::Error);
    QCOMPARE(statusSpy.count(), 1);

    // setError is a deprecated alias for setStatus(Error/Normal); it must keep working.
    input->setStatus(Ant::Status::Normal);
    QSignalSpy errorAliasSpy(input, &AntInput::statusChanged);
    input->setError(true);
    QCOMPARE(input->status(), Ant::Status::Error);
    QCOMPARE(errorAliasSpy.count(), 1);
    input->setError(false);
    QCOMPARE(input->status(), Ant::Status::Normal);
    QCOMPARE(errorAliasSpy.count(), 2);

    QSignalSpy variantSpy(input, &AntInput::variantChanged);
    input->setVariant(Ant::Variant::Filled);
    QCOMPARE(input->variant(), Ant::Variant::Filled);
    QCOMPARE(variantSpy.count(), 1);
    input->setVariant(Ant::Variant::Outlined);
    QCOMPARE(input->variant(), Ant::Variant::Outlined);
    QCOMPARE(variantSpy.count(), 2);

    QSignalSpy clearSpy(input, &AntInput::allowClearChanged);
    input->setAllowClear(true);
    QCOMPARE(input->allowClear(), true);
    QCOMPARE(clearSpy.count(), 1);

    QSignalSpy passwordSpy(input, &AntInput::passwordModeChanged);
    input->setPasswordMode(true);
    QCOMPARE(input->isPasswordMode(), true);
    QCOMPARE(passwordSpy.count(), 1);

    QSignalSpy editedSpy(input, &AntInput::textEdited);
    QSignalSpy returnSpy(input, &AntInput::returnPressed);
    QTest::keyClicks(input->lineEdit(), "xy");
    QCOMPARE(input->text(), QStringLiteral("xy"));
    QCOMPARE(editedSpy.count(), 2);
    QTest::keyClick(input->lineEdit(), Qt::Key_Return);
    QCOMPARE(returnSpy.count(), 1);

    QSize hint = input->sizeHint();
    QVERIFY(hint.width() > 0);
    QVERIFY(hint.height() > 0);
}

void TestAntInput::outlinedFrameStaysVisibleAroundLineEdit()
{
    AntInput input;
    input.setPlaceholderText(QStringLiteral("File name"));
    input.resize(448, input.sizeHint().height());
    input.layout()->activate();

    QVERIFY(input.lineEdit()->geometry().top() > input.rect().top());
    QVERIFY(input.lineEdit()->geometry().bottom() < input.rect().bottom());

    const QImage image = renderInput(&input);
    QVERIFY(!image.isNull());

    const int topPrimary = countPrimaryPixelsOnRows(image, {0, 1, 2, 3});
    const int bottomPrimary = countPrimaryPixelsOnRows(image, {image.height() - 4,
                                                               image.height() - 3,
                                                               image.height() - 2,
                                                               image.height() - 1});
    QVERIFY2(topPrimary > image.width() / 2,
             qPrintable(QStringLiteral("top input border primary pixels too sparse: %1").arg(topPrimary)));
    QVERIFY2(bottomPrimary > image.width() / 2,
             qPrintable(QStringLiteral("bottom input border primary pixels too sparse: %1").arg(bottomPrimary)));
}

void TestAntInput::performanceCachesAndScopedUpdates()
{
    AntInput input;
    input.resize(260, input.sizeHint().height());

    const int sizeHintResolvesBefore = input.property("antInputSizeHintResolveCount").toInt();
    input.sizeHint();
    input.minimumSizeHint();
    input.sizeHint();
    QCOMPARE(input.property("antInputSizeHintResolveCount").toInt(), sizeHintResolvesBefore);

    const int metricsResolvesBefore = input.property("antInputMetricsResolveCount").toInt();
    input.sizeHint();
    input.minimumSizeHint();
    QCOMPARE(input.property("antInputMetricsResolveCount").toInt(), metricsResolvesBefore);

    const int rebuildsBeforeAddon = input.property("antInputLayoutRebuildCount").toInt();
    input.setAddonBefore(QStringLiteral("https://"));
    const int rebuildsAfterAddon = input.property("antInputLayoutRebuildCount").toInt();
    QVERIFY(rebuildsAfterAddon > rebuildsBeforeAddon);
    input.setAddonBefore(QStringLiteral("https://"));
    QCOMPARE(input.property("antInputLayoutRebuildCount").toInt(), rebuildsAfterAddon);

    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::blue);
    const QIcon icon(pixmap);
    input.setPrefixIcon(icon);
    const int rebuildsAfterIcon = input.property("antInputLayoutRebuildCount").toInt();
    input.setPrefixIcon(icon);
    QCOMPARE(input.property("antInputLayoutRebuildCount").toInt(), rebuildsAfterIcon);

    input.setAllowClear(true);
    const int visibilityChangesBefore = input.property("antInputButtonVisibilityChangeCount").toInt();
    input.setText(QStringLiteral("abc"));
    QVERIFY(input.property("antInputButtonVisibilityChangeCount").toInt() > visibilityChangesBefore);
    const int visibilityChangesAfterText = input.property("antInputButtonVisibilityChangeCount").toInt();
    input.setText(QStringLiteral("abcd"));
    QCOMPARE(input.property("antInputButtonVisibilityChangeCount").toInt(), visibilityChangesAfterText);

    input.setSearchMode(true);
    input.layout()->activate();
    QCoreApplication::processEvents();
    QVERIFY(input.clearButtonRect().isValid());
    QVERIFY(input.searchButtonRect().isValid());

    const int scopedUpdatesBefore = input.property("antInputScopedUpdateCount").toInt();
    input.setStatus(Ant::Status::Error);
    QVERIFY(input.property("antInputScopedUpdateCount").toInt() > scopedUpdatesBefore);
}

void TestAntInput::focusedEditorDestruction()
{
    QWidget root;
    auto* input = new AntInput(&root);
    input->setGeometry(12, 12, 200, 32);
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    QApplication::setActiveWindow(&root);
    input->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(input->lineEdit()->hasFocus());
    QSignalSpy finished(input, &AntInput::editingFinished);
    QTest::keyClicks(input->lineEdit(), "editing");
    QPointer<QLineEdit> editor = input->lineEdit();
    delete input;
    QVERIFY(!editor);
    QCOMPARE(finished.count(), 0);
}

void TestAntInput::clearActionAndSearch()
{
    AntInput input;
    input.setAllowClear(true);
    input.setSearchMode(true);
    input.setText(QStringLiteral("query"));
    input.resize(input.sizeHint());
    input.show();
    input.layout()->activate();
    QCOMPARE(input.focusProxy(), input.lineEdit());
    QSignalSpy cleared(&input, &AntInput::cleared);
    QSignalSpy searches(&input, &AntInput::searchTriggered);
    QSignalSpy changes(&input, &AntInput::textChanged);
    QVERIFY(input.clearButtonRect().isValid());
    input.setReadOnly(true);
    QVERIFY(!input.clearButtonRect().isValid());
    input.lineEdit()->setReadOnly(false);
    QVERIFY(input.clearButtonRect().isValid());
    input.setDisabled(true);
    QVERIFY(!input.clearButtonRect().isValid());
    input.setEnabled(true);
    input.layout()->activate();
    auto* button = qobject_cast<QToolButton*>(input.childAt(input.clearButtonRect().center()));
    QVERIFY(button);
    QTest::mouseClick(button, Qt::LeftButton);
    QVERIFY(input.text().isEmpty());
    QVERIFY(!input.clearButtonRect().isValid());
    QCOMPARE(cleared.count(), 1);
    QCOMPARE(changes.count(), 1);
    QCOMPARE(searches.count(), 1);
    QCOMPARE(searches.at(0).at(0).toString(), QString());
    QCOMPARE(input.focusWidget(), input.lineEdit());

    input.setText(QStringLiteral("programmatic"));
    input.clear();
    QCOMPARE(cleared.count(), 1);
    QCOMPARE(searches.count(), 1);
}

void TestAntInput::variantColorsAndInsets()
{
    AntInput input;
    const auto& token = antTheme->tokens();
    input.resize(input.sizeHint());
    input.ensurePolished();
    for (auto size : {Ant::Size::Small, Ant::Size::Middle, Ant::Size::Large})
    {
        input.setSize(size);
        input.layout()->activate();
        const int inset = size == Ant::Size::Small ? token.paddingXS : token.paddingSM;
        QCOMPARE(input.lineEdit()->x() + 2, inset);
        QCOMPARE(input.lineEdit()->font().pixelSize(), size == Ant::Size::Large ? token.fontSizeLG : token.fontSize);
    }

    input.setVariant(Ant::Variant::Filled);
    QCOMPARE(sampleFrame(input, 4), token.colorFillTertiary);
    input.setStatus(Ant::Status::Warning);
    QCOMPARE(sampleFrame(input, 4), token.colorWarningBg);
    QCOMPARE(input.lineEdit()->palette().color(QPalette::Text), token.colorWarning);
    input.setStatus(Ant::Status::Error);
    QCOMPARE(sampleFrame(input, 4), token.colorErrorBg);
    input.setDisabled(true);
    QCOMPARE(sampleFrame(input, 4), token.colorBgContainerDisabled);
    QCOMPARE(sampleFrame(input, 0), token.colorBorderDisabled);
    input.setVariant(Ant::Variant::Borderless);
    QCOMPARE(sampleFrame(input, 4).alpha(), 0);
    QCOMPARE(input.lineEdit()->palette().color(QPalette::Disabled, QPalette::Text), token.colorError);
    input.setVariant(Ant::Variant::Underlined);
    QCOMPARE(sampleFrame(input, 4), token.colorBgContainer);
    QCOMPARE(sampleFrame(input, input.height() - 1), token.colorError);
    input.setVariant(Ant::Variant::Outlined);
    QCOMPARE(sampleFrame(input, 0), token.colorError);
    QCOMPARE(sampleFrame(input, 4), token.colorBgContainerDisabled);
    input.setEnabled(true);
    QCOMPARE(input.lineEdit()->palette().color(QPalette::Text), token.colorText);
    QCOMPARE(sampleFrame(input, 0), token.colorError);
}

void TestAntInput::hoverAndFocusStatusColors()
{
    struct RestoreTheme
    {
        Ant::ThemeMode mode = antTheme->themeMode();
        ~RestoreTheme() { antTheme->setThemeMode(mode); }
    } restore;

    AntInput input;
    input.resize(input.sizeHint());
    input.ensurePolished();
    input.layout()->activate();
    QEnterEvent enter(QPointF(4, 4), QPointF(4, 4), QPointF(4, 4));
    QCoreApplication::sendEvent(&input, &enter);
    QVERIFY(input.isInputHovered());

    for (auto mode : {Ant::ThemeMode::Default, Ant::ThemeMode::Dark})
    {
        antTheme->setThemeMode(mode);
        const bool dark = mode == Ant::ThemeMode::Dark;
        const auto& token = antTheme->tokens();
        input.setVariant(Ant::Variant::Outlined);
        input.setStatus(Ant::Status::Normal);
        QCOMPARE(sampleFrame(input, 0), token.colorPrimaryHover);
        input.setStatus(Ant::Status::Error);
        QCOMPARE(sampleFrame(input, 0), QColor(dark ? "#7e2e2f" : "#ffa39e"));
        input.setVariant(Ant::Variant::Underlined);
        QCOMPARE(sampleFrame(input, input.height() - 1), token.colorErrorBorderHover);
        input.setVariant(Ant::Variant::Filled);
        QCOMPARE(sampleFrame(input, 4), QColor(dark ? "#451d1f" : "#fff1f0"));
        input.setStatus(Ant::Status::Warning);
        QCOMPARE(sampleFrame(input, 4), QColor(dark ? "#443111" : "#fff1b8"));

        QFocusEvent focusIn(QEvent::FocusIn, Qt::TabFocusReason);
        QCoreApplication::sendEvent(input.lineEdit(), &focusIn);
        QVERIFY(input.isInputFocused());
        QCOMPARE(sampleFrame(input, 4), token.colorBgContainer);
        QCOMPARE(sampleFrame(input, 0), token.colorWarning);
        input.setVariant(Ant::Variant::Borderless);
        QCOMPARE(sampleFrame(input, 0), token.colorWarning);
        input.setVariant(Ant::Variant::Outlined);
        input.setStatus(Ant::Status::Error);
        QCOMPARE(sampleFrame(input, 0), token.colorError);
        QFocusEvent focusOut(QEvent::FocusOut, Qt::TabFocusReason);
        QCoreApplication::sendEvent(input.lineEdit(), &focusOut);
        QCOMPARE(sampleFrame(input, 0), token.colorErrorBorderHover);
    }
}

void TestAntInput::focusRingTracksControl()
{
    QWidget host;
    host.resize(320, 120);
    auto* input = new AntInput(&host);
    input->setGeometry(20, 20, 180, input->sizeHint().height());
    host.show();
    QFocusEvent focusIn(QEvent::FocusIn, Qt::TabFocusReason);
    QCoreApplication::sendEvent(input->lineEdit(), &focusIn);
    const int margin = antTheme->tokens().controlOutlineWidth;
    QPointer<QFocusFrame> ring;
    for (auto* frame : host.findChildren<QFocusFrame*>())
        if (frame->widget() == input)
            ring = frame;
    QVERIFY(ring);
    QVERIFY(ring->testAttribute(Qt::WA_TransparentForMouseEvents));
    QCOMPARE(ring->geometry(), input->geometry().adjusted(-margin, -margin, margin, margin));
    input->move(32, 35);
    input->resize(225, input->height());
    QCOMPARE(ring->geometry(), input->geometry().adjusted(-margin, -margin, margin, margin));
    input->setStatus(Ant::Status::Warning);
    input->setVariant(Ant::Variant::Filled);
    QVERIFY(!ring->isVisible());
    input->setVariant(Ant::Variant::Outlined);
    QCOMPARE(ring->widget(), input);
    QFocusEvent focusOut(QEvent::FocusOut, Qt::TabFocusReason);
    QCoreApplication::sendEvent(input->lineEdit(), &focusOut);
    QVERIFY(!ring->isVisible());
    delete input;
    QVERIFY(!ring);
}

void TestAntInput::otpEditingAndPaste()
{
    AntInputOTP otp;
    otp.setSize(Ant::Size::Large);
    otp.setVariant(Ant::Variant::Filled);
    otp.setText(QStringLiteral("4320"));
    QCOMPARE(otp.length(), 6);
    QCOMPARE(otp.sizeHint(), QSize(220, 40));
    const auto cells = otp.findChildren<AntInput*>();
    QCOMPARE(cells.size(), 6);
    QCOMPARE(cells.at(0)->text(), QStringLiteral("4"));
    QCOMPARE(cells.at(3)->text(), QStringLiteral("0"));
    QVERIFY(cells.at(4)->text().isEmpty());
    QSignalSpy completed(&otp, &AntInputOTP::completed);
    QSignalSpy edited(&otp, &AntInputOTP::textEdited);
    otp.show();
    QVERIFY(QTest::qWaitForWindowExposed(&otp));
    QApplication::setActiveWindow(&otp);
    cells.at(5)->setFocus();
    QTRY_VERIFY(cells.at(4)->lineEdit()->hasFocus());
    QTest::keyClick(cells.at(4)->lineEdit(), Qt::Key_8);
    QCOMPARE(otp.text(), QStringLiteral("43208"));
    QCOMPARE(completed.count(), 0);
    QVERIFY(cells.at(5)->lineEdit()->hasFocus());
    QTest::keyClick(cells.at(5)->lineEdit(), Qt::Key_Backspace);
    QVERIFY(cells.at(4)->lineEdit()->hasFocus());
    QVERIFY(cells.at(4)->hasSelectedText());
    QTest::keyClick(cells.at(4)->lineEdit(), Qt::Key_9);
    QTest::keyClick(cells.at(5)->lineEdit(), Qt::Key_7);
    QCOMPARE(otp.text(), QStringLiteral("432097"));
    QCOMPARE(completed.count(), 1);
    QCOMPARE(edited.count(), 3);
    QTest::keyClick(cells.at(5)->lineEdit(), Qt::Key_Left);
    QVERIFY(cells.at(4)->lineEdit()->hasFocus());
    QTest::keyClick(cells.at(4)->lineEdit(), Qt::Key_Right);
    QVERIFY(cells.at(5)->lineEdit()->hasFocus());
    otp.clear();
    otp.setLength(4);
    QCOMPARE(otp.length(), 4);
    otp.setMasked(true);
    QCOMPARE(cells.at(0)->echoMode(), QLineEdit::Password);
    otp.setStatus(Ant::Status::Error);
    QCOMPARE(cells.at(1)->status(), Ant::Status::Error);
    QCOMPARE(edited.count(), 3);
    cells.at(0)->setFocus();
    // insert follows the same user-edit path as clipboard paste.
    cells.at(0)->lineEdit()->insert(QStringLiteral("123456"));
    QCOMPARE(otp.text(), QStringLiteral("1234"));
    QCOMPARE(cells.at(3)->text(), QStringLiteral("4"));
    QCOMPARE(completed.count(), 2);
    otp.setText(QStringLiteral("abcd"));
    QCOMPARE(completed.count(), 2);
    QCOMPARE(edited.count(), 4);
}

QTEST_MAIN(TestAntInput)
#include "TestAntInput.moc"
