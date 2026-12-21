#include "Website.h"

#include "core/AntTheme.h"
#include "widgets/AntAvatar.h"
#include "widgets/AntButton.h"
#include "widgets/AntCard.h"
#include "widgets/AntDivider.h"
#include "widgets/AntFileDialog.h"
#include "widgets/AntImage.h"
#include "widgets/AntMessage.h"
#include "widgets/AntSegmented.h"
#include "widgets/AntSelect.h"
#include "widgets/AntStatistic.h"
#include "widgets/AntTable.h"
#include "widgets/AntTag.h"
#include "widgets/AntTypography.h"
#include "widgets/AntWidget.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QResizeEvent>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <array>

namespace
{
AntWidget* createHeader(QWidget* parent)
{
    auto* header = new AntWidget(parent);
    header->setObjectName("dashboardHeader");
    header->setFixedHeight(47);
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(24, 0, 24, 0);
    row->setSpacing(0);
    auto* image = new AntImage(header);
    image->setSrc(":/website/logo.svg");
    image->setPreview(false);
    image->setFixedSize(30, 30);
    row->addWidget(image);
    row->addSpacing(16);
    auto* title = new AntTypography("Ant Design", header);
    title->setPixelSize(16);
    row->addWidget(title);
    row->addStretch();
    const auto tool = [header, row](const QString& name, const QString& icon, const QString& message) {
        auto* button = new AntButton(header);
        button->setButtonIconName(icon);
        button->setAccessibleName(name);
        button->setButtonType(Ant::ButtonType::Text);
        button->setButtonShape(Ant::ButtonShape::Circle);
        button->setFixedSize(30, 30);
        QObject::connect(button, &AntButton::clicked, header, [header, message] {
            AntMessage::info(message, header->window());
        });
        row->addWidget(button);
    };
    tool("Notifications", "BellOutlined", "No new notifications");
    tool("Help", "QuestionCircleOutlined", "Use Search or Filter to find people. Download saves the visible results.");
    row->addSpacing(8);
    auto* profile = new AntAvatar(header);
    profile->setCustomSize(20);
    const auto theme = [header, profile] {
        const bool dark = antTheme->isDarkMode();
        header->setBackgroundBrush(dark ? QColor("#111111") : header->tokens().colorBgContainer);
        profile->setBackgroundColor(Qt::transparent);
        profile->setImagePath(dark ? ":/website/dark.svg" : ":/website/logo.svg");
    };
    QObject::connect(antTheme, &AntTheme::themeChanged, header, theme);
    theme();
    row->addWidget(profile);
    return header;
}

struct Metric
{
    const char* title;
    int value;
    bool currency;
    double change;
};

// The first row reproduces the website. Other tabs and periods use local demo data.
const Metric metrics[][4] = {
    {{"Revenue", 228441, true, 3.3}, {"Expenses", 25108, true, -3.3},
     {"Sales", 458, false, 3.3}, {"Profit", 203133, true, 4.1}},
    {{"Gross sales", 228441, true, 3.3}, {"Orders", 458, false, 3.3},
     {"Customers", 310, false, 2.4}, {"Average order", 499, true, 1.2}},
    {{"Payroll", 15410, true, -1.1}, {"Operations", 4922, true, -2.3},
     {"Marketing", 3420, true, 2.1}, {"Other", 1356, true, -1.7}},
};

class Statistics : public AntWidget
{
public:
    explicit Statistics(QWidget* parent) : AntWidget(parent)
    {
        grid = new QGridLayout(this);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(16);
        for (int i = 0; i < 4; ++i)
        {
            auto* card = cards[i] = new AntCard(this);
            card->setFixedHeight(110);
            card->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            auto* body = card->bodyLayout();
            body->setSpacing(0);
            titles[i] = new AntTypography(card);
            titles[i]->setType(Ant::TypographyType::Secondary);
            titles[i]->setFixedHeight(22);
            body->addWidget(titles[i]);
            auto* line = new QHBoxLayout;
            line->setSpacing(0);
            values[i] = new AntStatistic(card);
            values[i]->setFixedHeight(values[i]->sizeHint().height());
            values[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            line->addWidget(values[i], 1, Qt::AlignVCenter);
            trends[i] = new AntTag(card);
            trends[i]->setStrong(true);
            line->addWidget(trends[i], 0, Qt::AlignVCenter);
            body->addLayout(line, 1);
        }
        arrange(4);
        display(0, 0);
    }

    void display(int tab, int period)
    {
        if (tab < 0 || tab > 2)
            return;
        for (int i = 0; i < 4; ++i)
        {
            const auto& item = metrics[tab][i];
            titles[i]->setText(item.title);
            const auto prefix = item.currency ? QStringLiteral("US$") : QString();
            values[i]->setFormatter([prefix](const QString& text) { return prefix + text; });
            const double scale = period == 1 ? 7.0 / 30 : period == 2 ? 1.0 / 30 : 1;
            values[i]->setValue(qRound(item.value * (tab == 1 && i == 3 ? 1 : scale)));
            trends[i]->setColor(item.change < 0 ? "error" : "success");
            trends[i]->setIconName(item.change < 0 ? "ArrowDownOutlined" : "ArrowUpOutlined");
            trends[i]->setText(QString::number(qAbs(item.change), 'f', 1) + "%");
        }
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        AntWidget::resizeEvent(event);
        arrange(width() < 1056 ? 2 : 4);
    }

private:
    void arrange(int count)
    {
        if (columns == count)
            return;
        columns = count;
        for (int i = 0; i < 4; ++i)
        {
            grid->removeWidget(cards[i]);
            grid->addWidget(cards[i], i / columns, i % columns);
            grid->setColumnStretch(i, i < columns ? 1 : 0);
        }
        setFixedHeight(columns == 4 ? 110 : 236);
    }

    int columns = 0;
    QGridLayout* grid;
    std::array<AntCard*, 4> cards;
    std::array<AntTypography*, 4> titles;
    std::array<AntStatistic*, 4> values;
    std::array<AntTag*, 4> trends;
};

QHBoxLayout* createToolbar(QWidget* parent, Statistics* stats, AntTable* table)
{
    auto* bar = new QHBoxLayout;
    bar->setSpacing(8);
    auto* tabs = new AntSegmented(parent);
    tabs->setObjectName("metrics");
    tabs->setOptions({{"overview", "Overview"}, {"sales", "Sales"}, {"expenses", "Expenses"}});
    tabs->setShape(Ant::SegmentedShape::Round);
    tabs->setStrong(true);
    tabs->setBlock(true);
    tabs->setFixedSize(294, 32);
    bar->addWidget(tabs);
    bar->addStretch();
    auto* reload = new AntButton(parent);
    reload->setButtonIconName("ReloadOutlined");
    reload->setAccessibleName("Refresh");
    reload->setButtonShape(Ant::ButtonShape::Circle);
    bar->addWidget(reload);
    auto* period = new AntSelect(parent);
    period->setObjectName("period");
    period->setFixedWidth(144);
    period->setPrefixIconName("CalendarOutlined");
    period->addItems({"Monthly", "Weekly", "Daily"});
    bar->addWidget(period);
    auto* download = new AntButton("Download", parent);
    download->setObjectName("download");
    download->setButtonType(Ant::ButtonType::Primary);
    download->setButtonIconName("DownloadOutlined");
    download->setFixedSize(118, 32);
    bar->addWidget(download);
    const auto update = [tabs, period, stats] {
        stats->display(tabs->currentIndex(), period->currentIndex());
    };
    QObject::connect(tabs, &AntSegmented::currentIndexChanged, stats, update);
    QObject::connect(period, &AntSelect::currentIndexChanged, stats, update);
    QObject::connect(reload, &AntButton::clicked, parent, [reload, table, update] {
        reload->setLoading(true);
        table->setLoading(true);
        QTimer::singleShot(450, reload, [reload, table, update] {
            update();
            table->setLoading(false);
            reload->setLoading(false);
        });
    });
    QObject::connect(download, &AntButton::clicked, parent, [parent, table] {
        auto* dialog = new AntFileDialog(parent, "Download employees",
            QStandardPaths::writableLocation(QStandardPaths::DownloadLocation), "CSV (*.csv)");
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowModality(Qt::WindowModal);
        dialog->setAcceptMode(QFileDialog::AcceptSave);
        dialog->setFileMode(QFileDialog::AnyFile);
        dialog->setDefaultSuffix("csv");
        dialog->selectFile("employees.csv");
        QObject::connect(dialog, &QDialog::accepted, table, [table, dialog] {
            const auto path = dialog->selectedFiles().value(0);
            if (saveEmployees(*table, path))
                AntMessage::success(QString("Exported %1 employees").arg(table->rowCount()), table->window());
            else
                AntMessage::error("Could not save the CSV file", table->window());
        });
        dialog->open();
    });
    return bar;
}
} // namespace

QWidget* createDashboard(QWidget* parent)
{
    auto* page = new AntWidget(parent);
    page->setObjectName("dashboard");
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(createHeader(page));
    auto* divider = new AntDivider(page);
    divider->setFixedHeight(1);
    root->addWidget(divider);

    QWidget* sidebar = nullptr;
    QWidget* breadcrumb = nullptr;
    createDashboardNavigation(page, sidebar, breadcrumb);
    sidebar->setFixedWidth(200);
    auto* row = new QHBoxLayout;
    row->setSpacing(0);
    row->addWidget(sidebar);
    auto* main = new AntWidget(page);
    main->setObjectName("dashboardBody");
    const auto theme = [main, page] {
        const auto& t = main->tokens();
        // The homepage overrides Layout.bodyBg and Layout.siderBg locally.
        const bool dark = antTheme->isDarkMode();
        const QColor body = dark ? QColor("#050505") : QColor("#f5f8ff");
        page->setBackgroundBrush(dark ? body : t.colorBgContainer);
        main->setBackgroundBrush(body);
    };
    QObject::connect(antTheme, &AntTheme::themeChanged, page, theme);
    theme();
    auto* body = new QVBoxLayout(main);
    body->setContentsMargins(23, 16, 25, 24);
    body->setSpacing(0);
    breadcrumb->setFixedHeight(23);
    body->addWidget(breadcrumb);
    body->addSpacing(16);
    auto* stats = new Statistics(main);
    AntTable* table = nullptr;
    auto* people = createEmployeePanel(main, table);
    people->setMinimumHeight(375);
    body->addLayout(createToolbar(main, stats, table));
    body->addSpacing(21);
    body->addWidget(stats);
    body->addSpacing(20);
    body->addWidget(people, 1);
    row->addWidget(main, 1);
    root->addLayout(row, 1);
    return page;
}
