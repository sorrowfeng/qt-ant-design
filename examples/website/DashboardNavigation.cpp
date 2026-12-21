#include "Website.h"

#include "core/AntTheme.h"
#include "styles/AntPalette.h"
#include "widgets/AntBreadcrumb.h"
#include "widgets/AntMenu.h"

void createDashboardNavigation(QWidget* parent, QWidget*& sidebar, QWidget*& breadcrumb)
{
    auto* menu = new AntMenu(parent);
    menu->setObjectName(QStringLiteral("dashboardMenu"));
    menu->setMode(Ant::MenuMode::Inline);
    menu->setBordered(false);
    menu->setExpandIconVisible(false);
    menu->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    const auto applyTheme = [menu]() {
        // The homepage uses a translucent menu over the layout's dark sider.
        const auto& seed = antTheme->tokens(Ant::ThemeMode::Default);
        AntMenu::DarkItemColors colors;
        colors.background = Qt::transparent;
        colors.text = AntPalette::alpha(seed.colorTextLightSolid, 0.68);
        colors.hoverBackground = AntPalette::alpha(seed.colorTextLightSolid, 0.08);
        colors.selectedBackground = AntPalette::alpha(seed.colorPrimary, 0.28);
        menu->setDarkItemColors(colors);
        menu->setMenuTheme(antTheme->isDarkMode() ? Ant::MenuTheme::Dark : Ant::MenuTheme::Light);
    };
    QObject::connect(antTheme, &AntTheme::themeChanged, menu, applyTheme);
    applyTheme();

    AntMenuItem design{QStringLiteral("Design"), QStringLiteral("Design")};
    design.iconName = QStringLiteral("FolderOutlined");
    design.subMenu = true;
    AntMenuItem development{QStringLiteral("Development"), QStringLiteral("Development")};
    development.iconName = design.iconName;
    const QVector<AntMenuItem> sections{
        {QStringLiteral("Design Values"), QStringLiteral("Design Values")},
        {QStringLiteral("Global Styles"), QStringLiteral("Global Styles")},
        {QStringLiteral("Themes"), QStringLiteral("Themes")},
        {QStringLiteral("DesignPatterns"), QStringLiteral("Design Patterns")},
    };
    QVector<AntMenuItem> items{design};
    for (auto section : sections)
    {
        section.parentKey = design.key;
        items.append(section);
    }
    items.append(development);
    menu->setItems(items);
    auto* crumbs = new AntBreadcrumb(parent);
    crumbs->setObjectName(QStringLiteral("dashboardBreadcrumb"));
    QObject::connect(menu, &AntMenu::selectedKeyChanged, crumbs, [crumbs, sections](const QString& key) {
        AntBreadcrumbItem home;
        home.iconName = QStringLiteral("HomeOutlined");
        home.href = QStringLiteral("/");
        AntBreadcrumbItem category{QStringLiteral("Design")};
        category.menuItems = sections;
        for (const auto& section : sections)
        {
            if (section.key == key)
            {
                crumbs->setItems({home, category, {section.label}});
                return;
            }
        }
        crumbs->setItems({home, {key}});
    });
    const auto selectSection = [menu](const QString& key) {
        menu->setOpenKeys({QStringLiteral("Design")});
        menu->setSelectedKey(key);
    };
    QObject::connect(crumbs, &AntBreadcrumb::itemMenuTriggered, menu,
                     [selectSection](int, const QString& key) { selectSection(key); });
    QObject::connect(crumbs, &AntBreadcrumb::itemClicked, menu, [selectSection](int index) {
        if (index == 0)
            selectSection(QStringLiteral("Themes"));
    });
    selectSection(QStringLiteral("Themes"));
    sidebar = menu;
    breadcrumb = crumbs;
}
