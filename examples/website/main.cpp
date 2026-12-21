#include "Website.h"
#include "core/AntDesign.h"
#include "core/AntTheme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QPixmap>
#include <QScreen>
#include <QTimer>
#include <QWidget>
#include <memory>

int main(int argc, char** argv)
{
    AntDesign::configureHighDpi();
    QApplication app(argc, argv);
    AntDesign::initialize(&app);
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"page", "Initial page (components or dashboard)", "page", "components"});
    parser.addOption({"dark", "Use dark theme"});
    parser.addOption({"capture", "Render the selected page at the website reference size", "png"});
    parser.process(app);
    const bool dashboard = parser.value("page") == "dashboard";
    if (!dashboard && parser.value("page") != "components")
        parser.showHelp(2);
    if (parser.isSet("dark"))
        antTheme->setThemeMode(Ant::ThemeMode::Dark);
    const auto capture = parser.value("capture");
    if (!capture.isEmpty())
    {
        std::unique_ptr<QWidget> preview(createPreview(dashboard));
        preview->setAttribute(Qt::WA_TranslucentBackground);
        preview->setAttribute(Qt::WA_ShowWithoutActivating);
        preview->setWindowFlags(Qt::FramelessWindowHint);
        preview->resize(dashboard ? QSize(1368, 807) : QSize(1370, 746));
        preview->show();
        preview->setFocus(Qt::OtherFocusReason);
        QTimer::singleShot(550, preview.get(), [&] {
            QPixmap image(preview->size());
            image.fill(Qt::transparent);
            preview->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
            app.exit(image.save(capture, "PNG") ? 0 : 1);
        });
        return app.exec();
    }
    std::unique_ptr<QWidget> window(createWebsite(dashboard));
    window->resize(QSize(1370, 847).boundedTo(app.primaryScreen()->availableSize() - QSize(32, 48)));
    window->show();
    return app.exec();
}
