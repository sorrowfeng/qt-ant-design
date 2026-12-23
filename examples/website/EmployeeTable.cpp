#include "Website.h"

#include "core/AntTheme.h"
#include "widgets/AntAvatar.h"
#include "widgets/AntButton.h"
#include "widgets/AntTable.h"
#include "widgets/AntTypography.h"
#include "widgets/AntWidget.h"

#include <QHBoxLayout>
#include <QLinearGradient>
#include <QVBoxLayout>
#include <iterator>

namespace
{
QVector<AntTableRow> employees()
{
    static const struct Employee
    {
        int id;
        const char* name;
        const char* role;
        const char* type;
    } people[] = {
        {4586936, "Alex Turner", "Product Manager", "Employee"},
        {4586937, "Emma Davis", "Senior Designer", "Employee"},
        {4586933, "John Smith", "Chief Technology Officer", "Employee"},
        {4586932, "Kate Moore", "Chief Executive Officer", "Employee"},
        {4586935, "Noah Wilson", "Design Researcher", "Intern"},
        {4586938, "Ava Robinson", "Finance Manager", "Employee"},
        {4586939, "Leo Wang", "Data Analyst", "Employee"},
        {4586940, "Mia Shaw", "Marketing Manager", "Employee"},
        {4586941, "Liam Johnson", "Account Executive", "Contractor"},
        {4586942, "Sophia Garcia", "Product Designer", "Employee"},
        {4586943, "Aria Miller", "UX Writer", "Contractor"},
        {4586944, "Ethan Walker", "Software Engineer", "Employee"},
        {4586945, "Grace Kim", "Recruiter", "Employee"},
        {4586946, "James Lee", "Data Scientist", "Intern"},
        {4586947, "Alice Evans", "Sales Director", "Employee"},
        {4586948, "Maya Patel", "Design Manager", "Employee"},
        {4586949, "Isla Wright", "Account Executive", "Employee"},
        {4586950, "Mason Moore", "QA Engineer", "Contractor"},
        {4586951, "Sofia Chen", "Product Manager", "Employee"},
        {4586952, "Daniel Harris", "Sales Analyst", "Intern"},
        {4586953, "Ella White", "Support Engineer", "Employee"},
        {4586954, "Ryan Allen", "Content Designer", "Contractor"},
        {4586955, "Lily Brooks", "Software Engineer", "Employee"},
        {4586956, "Luke Thomas", "Finance Analyst", "Employee"},
        {4586957, "Jamie Clark", "Legal Counsel", "Employee"},
        {4586958, "Amelia Lopez", "UX Researcher", "Intern"},
        {4586959, "Isaac Baker", "Engineering Manager", "Employee"},
        {4586960, "Chloe King", "Product Designer", "Contractor"},
        {4586961, "Hannah Scott", "Support Lead", "Employee"},
        {4586962, "Owen Adams", "Operations Manager", "Employee"},
        {4586963, "Ruby Young", "Data Analyst", "Employee"},
        {4586964, "Henry Torres", "Software Engineer", "Intern"},
    };
    static const QRgb colors[][2] = {
        {0x69c0ff, 0x9254de}, {0xffadd2, 0xeb2f96}, {0xb5f5ec, 0x1677ff},
        {0xd3f261, 0x5cdbd3}, {0x95de64, 0x13c2c2}, {0xd3adf7, 0x597ef7},
    };
    QVector<AntTableRow> rows;
    for (const auto& person : people)
    {
        const auto& pair = colors[rows.size() % std::size(colors)];
        QLinearGradient gradient(0, 0, 1, 1);
        gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
        gradient.setColorAt(0, QColor::fromRgb(pair[0]));
        gradient.setColorAt(1, QColor::fromRgb(pair[1]));
        const auto name = QString::fromLatin1(person.name);
        AntTableRow row;
        row.data = {
            {QStringLiteral("id"), QStringLiteral("#%1").arg(person.id)},
            {QStringLiteral("name"), name},
            {QStringLiteral("email"), name.section(QLatin1Char(' '), 0, 0).toLower() + QStringLiteral("@acme.com")},
            {QStringLiteral("role"), QString::fromLatin1(person.role)},
            {QStringLiteral("type"), QString::fromLatin1(person.type)},
            {QStringLiteral("avatar"), QBrush(gradient)},
        };
        rows.append(row);
    }
    return rows;
}

QWidget* memberCell(QWidget* parent, int, const AntTableRow& row)
{
    auto* cell = new AntWidget(parent);
    cell->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* layout = new QHBoxLayout(cell);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(cell->tokens().padding);
    auto* avatar = new AntAvatar(cell);
    avatar->setSize(Ant::Size::Large);
    avatar->setBackgroundBrush(row.data.value(QStringLiteral("avatar")).value<QBrush>());
    layout->addWidget(avatar, 0, Qt::AlignVCenter);

    auto* details = new QVBoxLayout;
    details->setSpacing(0);
    details->addStretch();
    auto* name = new AntTypography(row.data.value(QStringLiteral("name")).toString(), cell);
    name->setStrong(true);
    details->addWidget(name);
    auto* email = new AntTypography(row.data.value(QStringLiteral("email")).toString(), cell);
    email->setType(Ant::TypographyType::Secondary);
    details->addWidget(email);
    details->addStretch();
    layout->addLayout(details, 1);
    return cell;
}
} // namespace

AntTable* createEmployeeTable(QWidget* parent, std::function<void(int, QString)> action)
{
    auto* table = new AntTable(parent);
    table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
    table->setBordered(false);
    table->setSize(Ant::Size::Middle);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setRowKey(QStringLiteral("id"));
    table->setRowHeight(69);
    AntTableColumn id{QStringLiteral("Worker ID"), QStringLiteral("id"), QStringLiteral("id"), 150};
    id.strong = true;
    AntTableColumn member{QStringLiteral("Member"), QStringLiteral("name"), QStringLiteral("name"), 210};
    member.stretch = 1;
    member.cellWidgetFactory = memberCell;
    AntTableColumn role{QStringLiteral("Role"), QStringLiteral("role"), QStringLiteral("role"), 210};
    role.stretch = 1;
    AntTableColumn type{QStringLiteral("Worker Type"), QStringLiteral("type"), QStringLiteral("type"), 160};
    AntTableColumn actions{QStringLiteral("Actions"), QStringLiteral("actions"), QStringLiteral("actions"), 149};
    actions.align = Ant::TableColumnAlign::Right;
    actions.cellWidgetFactory = [action](QWidget* host, int index, const AntTableRow& row) {
        auto* cell = new AntWidget(host);
        auto* layout = new QHBoxLayout(cell);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(cell->tokens().paddingXS);
        layout->addStretch();
        // MSVC rejects a reference-capturing closure whose enclosing const
        // lambda only holds a const std::function; capture explicitly instead.
        auto addButton = [action, cell, layout, index, row](const QString& name, const QString& icon) {
            auto* button = new AntButton(cell);
            button->setObjectName(name);
            button->setAccessibleName(name + QLatin1Char(' ') + row.data.value(QStringLiteral("name")).toString());
            button->setButtonShape(Ant::ButtonShape::Circle);
            button->setButtonIconName(icon);
            QObject::connect(button, &AntButton::clicked, cell, [action, index, name]() {
                if (action)
                    action(index, name);
            });
            layout->addWidget(button, 0, Qt::AlignVCenter);
            return button;
        };
        addButton(QStringLiteral("view"), QStringLiteral("EyeOutlined"));
        addButton(QStringLiteral("edit"), QStringLiteral("EditOutlined"));
        addButton(QStringLiteral("delete"), QStringLiteral("DeleteOutlined"))->setDanger(true);
        return cell;
    };
    table->setColumns({id, member, role, type, actions});
    const auto rows = employees();
    table->setPageSize(rows.size());
    table->setRows(rows);
    return table;
}
