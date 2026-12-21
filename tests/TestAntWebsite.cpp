#include "Website.h"

#include "core/AntDesign.h"
#include "core/AntTheme.h"
#include "widgets/AntButton.h"
#include "widgets/AntDialog.h"
#include "widgets/AntDropdown.h"
#include "widgets/AntFileDialog.h"
#include "widgets/AntInput.h"
#include "widgets/AntMenu.h"
#include "widgets/AntModal.h"
#include "widgets/AntSegmented.h"
#include "widgets/AntSelect.h"
#include "widgets/AntStatistic.h"
#include "widgets/AntTable.h"
#include "widgets/AntTypography.h"

#include <QApplication>
#include <QFile>
#include <QLineEdit>
#include <QScreen>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

class TestAntWebsite : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { AntDesign::initialize(qApp); }
    void cleanup() { antTheme->setThemeMode(Ant::ThemeMode::Default); }
    void switchPagesAndResize();
    void signupButtonSpacing();
    void dashboardColors();
    void employeeActions_data();
    void employeeActions();
    void filtersAndDownload();
    void confirmExistingDownload();
};

void TestAntWebsite::switchPagesAndResize()
{
    std::unique_ptr<QWidget> window(createWebsite(false));
    window->resize(1370, 847);
    window->show();
    auto* pages = window->findChild<AntSegmented*>("pages");
    auto* otp = window->findChild<AntInputOTP*>();
    auto* modal = window->findChild<AntModal*>();
    auto* components = window->findChild<QWidget*>("components");
    QVERIFY(components);
    auto* select = components->findChild<AntSelect*>();
    auto* table = window->findChild<AntTable*>("employees");
    QVERIFY(pages && otp && modal && select && table);
    QTRY_VERIFY(otp->isVisible() && !table->isVisible());
    QCOMPARE(otp->text(), QStringLiteral("4320"));
    // The neighbouring panels overlap only in the transparent shadow gutter.
    const QPoint edge = select->mapTo(window.get(), QPoint(select->width() - 2, select->height() / 2));
    QCOMPARE(window->childAt(edge), select);
    window->resize(720, 570);
    QTRY_VERIFY(modal->mapTo(window.get(), QPoint()).y() > 1400);
    QTRY_VERIFY(components->height() >= 2012);
    window->resize(1370, 847);
    QTRY_VERIFY(modal->mapTo(window.get(), QPoint()).y() < 680);
    QTest::mouseClick(pages, Qt::LeftButton, {}, QPoint(188, 16));
    QTRY_VERIFY(table->isVisible() && !otp->isVisible());
    QCOMPARE(table->rowCount(), 32);
    auto* tabs = window->findChild<AntSegmented*>("metrics");
    auto* period = window->findChild<AntSelect*>("period");
    auto* value = window->findChild<AntStatistic*>();
    QVERIFY(tabs && period && value);
    QCOMPARE(value->formattedValue(), QStringLiteral("US$228,441"));
    QTest::mouseClick(tabs, Qt::LeftButton, {}, QPoint(245, 16));
    QCOMPARE(value->formattedValue(), QStringLiteral("US$15,410"));
    period->setCurrentIndex(2);
    QCOMPARE(value->formattedValue(), QStringLiteral("US$514"));
    auto* mode = window->findChild<AntButton*>("theme");
    QVERIFY(mode);
    QTest::mouseClick(mode, Qt::LeftButton);
    QVERIFY(antTheme->isDarkMode());
    window->resize(1180, 740);
    QTRY_VERIFY(table->height() >= 180);
    QTest::mouseClick(mode, Qt::LeftButton);
    QVERIFY(!antTheme->isDarkMode());
}

void TestAntWebsite::signupButtonSpacing()
{
    std::unique_ptr<QWidget> preview(createPreview(false));
    preview->resize(1370, 746);
    preview->show();
    AntButton* google = nullptr;
    AntButton* apple = nullptr;
    for (auto* button : preview->findChildren<AntButton*>())
    {
        if (button->text() == QStringLiteral("Continue with Google"))
            google = button;
        if (button->text() == QStringLiteral("Continue with Apple"))
            apple = button;
    }
    QVERIFY(google && apple);
    QTRY_VERIFY(google->isVisible() && apple->isVisible());
    QCOMPARE(google->parentWidget(), apple->parentWidget());
    QCOMPARE(google->geometry().size(), QSize(272, 40));
    QCOMPARE(apple->geometry(), google->geometry().translated(0, 40 + 8));
    const QRect body = google->parentWidget()->rect();
    QCOMPARE(google->x(), 24);
    QCOMPARE(body.right() - google->geometry().right(), 24);
    QCOMPARE(body.bottom() - apple->geometry().bottom(), 32);
}

void TestAntWebsite::dashboardColors()
{
    std::unique_ptr<QWidget> panel(createPreview(true));
    panel->resize(1368, 807);
    panel->show();
    auto* page = panel->findChild<QWidget*>("dashboard");
    auto* header = panel->findChild<QWidget*>("dashboardHeader");
    auto* body = panel->findChild<QWidget*>("dashboardBody");
    auto* menu = panel->findChild<AntMenu*>("dashboardMenu");
    auto* table = panel->findChild<AntTable*>("employees");
    QVERIFY(page && header && body && menu && table);
    QTRY_VERIFY(table->isVisible());
    // Sample the composited result, including the translucent menu over the sider.
    QImage image(page->size(), QImage::Format_ARGB32_Premultiplied);
    const auto sample = [&](QWidget* w, int x, int y) {
        return image.pixelColor(w->mapTo(page, QPoint(x, y)));
    };
    antTheme->setThemeMode(Ant::ThemeMode::Dark);
    page->render(&image);
    QCOMPARE(sample(header, 480, 10), QColor("#111111"));
    QCOMPARE(sample(body, 270, 10), QColor("#050505"));
    QCOMPARE(sample(menu, 12, 340), QColor("#050505"));
    const QColor selected = sample(menu, 20, 160);
    QVERIFY(qAbs(selected.red() - 10) <= 1 && qAbs(selected.green() - 37) <= 1 &&
            qAbs(selected.blue() - 75) <= 1);
    QCOMPARE(sample(table, 100, 10), QColor("#1d1d1d"));
    QCOMPARE(sample(table, 100, 60), QColor("#141414"));
    antTheme->setThemeMode(Ant::ThemeMode::Default);
    page->render(&image);
    QCOMPARE(sample(header, 480, 10), QColor(Qt::white));
    QCOMPARE(sample(menu, 12, 340), QColor(Qt::white));
    QCOMPARE(sample(body, 270, 10), QColor("#f5f8ff"));
}

void TestAntWebsite::confirmExistingDownload()
{
    std::unique_ptr<QWidget> panel(createPreview(true));
    panel->resize(1368, 807);
    panel->show();
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QFile file(tmp.filePath("existing.csv"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("original");
    file.close();
    auto* download = panel->findChild<AntButton*>("download");
    QVERIFY(download);
    QTest::mouseClick(download, Qt::LeftButton);
    auto* dialog = panel->findChild<AntFileDialog*>();
    QVERIFY(dialog && dialog->isVisible());
    QVERIFY(dialog->windowFlags().testFlag(Qt::FramelessWindowHint));
    QCOMPARE(dialog->windowModality(), Qt::WindowModal);
    auto* name = dialog->findChild<AntInput*>("antFileName");
    auto* save = dialog->findChild<AntButton*>("antFileAccept");
    QVERIFY(name && save);
    QCOMPARE(name->text(), QStringLiteral("employees.csv"));
    dialog->setDirectory(tmp.path());
    QCOMPARE(dialog->directory().canonicalPath(), QDir(tmp.path()).canonicalPath());
    name->setText("existing");
    QTest::mouseClick(save, Qt::LeftButton);
    QPointer<AntModal> prompt = dialog->findChild<AntModal*>();
    QVERIFY(prompt && prompt->isOpen());
    QTest::keyClick(prompt, Qt::Key_Escape);
    QTRY_VERIFY(prompt.isNull());
    QVERIFY(dialog->isVisible());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("original"));
    file.close();
    QTest::mouseClick(save, Qt::LeftButton);
    prompt = dialog->findChild<AntModal*>();
    QVERIFY(prompt && prompt->isOpen());
    for (auto* button : prompt->findChildren<AntButton*>())
        if (button->buttonType() == Ant::ButtonType::Primary)
        {
            QTest::mouseClick(button, Qt::LeftButton);
            break;
        }
    QTRY_VERIFY(!panel->findChild<AntFileDialog*>());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(file.readAll().startsWith("Worker ID,Member,Email,Role,Worker Type"));
}

void TestAntWebsite::employeeActions_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

static void checkEmployeeForm(AntDialog* dialog)
{
    QVERIFY(dialog->windowFlags().testFlag(Qt::FramelessWindowHint));
    QCOMPARE(dialog->windowModality(), Qt::WindowModal);
    QVERIFY(dialog->height() >= dialog->minimumSizeHint().height());
    QVERIFY(dialog->width() <= dialog->screen()->availableGeometry().width());
    auto* content = dialog->contentWidget();
    int bottom = -1;
    for (const auto* key : {"name", "email", "role", "workerType"})
    {
        auto* field = content->findChild<QWidget*>(key);
        QVERIFY(field && field->isVisible());
        QVERIFY(field->height() >= field->sizeHint().height());
        QVERIFY(field->y() > bottom);
        QVERIFY(content->rect().contains(field->geometry()));
        bottom = field->geometry().bottom();
    }
    const auto labels = content->findChildren<AntTypography*>(QString(), Qt::FindDirectChildrenOnly);
    QCOMPARE(labels.size(), 4);
    for (auto* label : labels)
        QVERIFY(label->height() >= label->sizeHint().height());
    for (auto* button : content->findChildren<AntButton*>(QString(), Qt::FindDirectChildrenOnly))
        if (button->isVisible())
            QVERIFY(button->y() > bottom && content->rect().contains(button->geometry()));
}

void TestAntWebsite::employeeActions()
{
    QFETCH(bool, dark);
    antTheme->setThemeMode(dark ? Ant::ThemeMode::Dark : Ant::ThemeMode::Default);
    std::unique_ptr<QWidget> panel(createPreview(true));
    panel->resize(1368, 807);
    panel->show();
    auto* table = panel->findChild<AntTable*>("employees");
    auto* search = panel->findChild<AntInput*>("search");
    QVERIFY(table && search);
    search->setText("emma@");
    QTRY_COMPARE(table->rowCount(), 1);
    QCOMPARE(table->cellData(0, "id").toString(), QStringLiteral("#4586937"));
    const auto click = [table](const QString& name) {
        QTRY_VERIFY(table->cellWidget(0, 4));
        auto* button = table->cellWidget(0, 4)->findChild<AntButton*>(name);
        QVERIFY(button);
        QTest::mouseClick(button, Qt::LeftButton);
    };
    click("view");
    auto* details = panel->findChild<AntDialog*>("employeeDialog");
    QVERIFY(details && details->isVisible());
    checkEmployeeForm(details);
    QVERIFY(details->findChild<AntInput*>("name")->isReadOnly());
    details->reject();
    QTRY_VERIFY(!panel->findChild<AntDialog*>("employeeDialog"));
    click("edit");
    auto* edit = panel->findChild<AntDialog*>("employeeDialog");
    QVERIFY(edit && edit->isVisible());
    checkEmployeeForm(edit);
    auto* name = edit->findChild<AntInput*>("name");
    auto* type = edit->findChild<AntSelect*>("workerType");
    QVERIFY(name && type);
    QTest::mouseClick(name->lineEdit(), Qt::LeftButton);
    name->selectAll();
    QTest::keyClicks(name->lineEdit(), "Emma, Taylor");
    QTest::mouseClick(type, Qt::LeftButton);
    QTRY_VERIFY(type->isOpen());
    QTest::keyClick(type, Qt::Key_Down);
    QTest::keyClick(type, Qt::Key_Return);
    QTRY_VERIFY(!type->isOpen());
    QCOMPARE(type->currentText(), QStringLiteral("Contractor"));
    QTest::mouseClick(edit->findChild<AntButton*>("confirm"), Qt::LeftButton);
    QTRY_VERIFY(!panel->findChild<AntDialog*>("employeeDialog"));
    search->clear();
    QCOMPARE(table->cellData(1, "name").toString(), QStringLiteral("Emma, Taylor"));
    QCOMPARE(table->cellData(1, "type").toString(), QStringLiteral("Contractor"));
    search->setText("Emma, Taylor");
    click("delete");
    auto* confirm = panel->findChild<AntDialog*>("employeeDialog");
    QVERIFY(confirm && confirm->isVisible());
    QVERIFY(confirm->height() >= confirm->minimumSizeHint().height());
    QTest::mouseClick(confirm->findChild<AntButton*>("confirm"), Qt::LeftButton);
    QCOMPARE(table->rowCount(), 0);
    search->clear();
    QCOMPARE(table->rowCount(), 31);
    QCOMPARE(table->cellData(0, "name").toString(), QStringLiteral("Alex Turner"));
}

void TestAntWebsite::filtersAndDownload()
{
    std::unique_ptr<QWidget> panel(createPreview(true));
    panel->resize(1368, 807);
    panel->show();
    auto* table = panel->findChild<AntTable*>("employees");
    QVERIFY(table);
    const auto choose = [&panel](const QString& name, int index) {
        auto* dropdown = panel->findChild<AntDropdown*>(name + "Menu");
        auto* button = panel->findChild<AntButton*>(name);
        QVERIFY(dropdown && button);
        QTest::mouseClick(button, Qt::LeftButton);
        QTRY_VERIFY(dropdown->isOpen() && dropdown->menu()->isVisible());
        auto* menu = dropdown->menu();
        QVERIFY(index < menu->itemCount());
        QTest::mouseClick(menu, Qt::LeftButton, {},
                          QPoint(32, menu->height() * (2 * index + 1) / (2 * menu->itemCount())));
        QTRY_VERIFY(!dropdown->isOpen());
    };
    choose("filter", 2);
    QVERIFY(table->rowCount() > 1 && table->rowCount() < 32);
    for (const auto& row : table->rows())
        QCOMPARE(row.data.value("type").toString(), QStringLiteral("Contractor"));
    choose("sort", 2);
    QCOMPARE(table->sortOrder(), Ant::TableSortOrder::Descending);
    choose("columns", 1);
    QVERIFY(table->columnAt(2).hidden);
    QCOMPARE(table->sortOrder(), Ant::TableSortOrder::Descending);
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const auto path = temp.filePath("report.csv");
    table->setData(0, "email", "=a,\"b\"");
    QVERIFY(saveEmployees(*table, path));
    QFile csv(path);
    QVERIFY(csv.open(QIODevice::ReadOnly));
    const auto lines = csv.readAll().trimmed().split('\n');
    QCOMPARE(lines.size(), table->rowCount() + 1);
    QVERIFY(!lines.first().contains("Role"));
    QVERIFY(lines.at(1).contains("\"'=a,\"\"b\"\"\""));
}

QTEST_MAIN(TestAntWebsite)
#include "TestAntWebsite.moc"
