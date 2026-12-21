#include "Website.h"

#include "widgets/AntButton.h"
#include "widgets/AntCard.h"
#include "widgets/AntDialog.h"
#include "widgets/AntDivider.h"
#include "widgets/AntDropdown.h"
#include "widgets/AntIcon.h"
#include "widgets/AntInput.h"
#include "widgets/AntMessage.h"
#include "widgets/AntSelect.h"
#include "widgets/AntTable.h"
#include "widgets/AntTag.h"
#include "widgets/AntTypography.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScreen>
#include <QVBoxLayout>
#include <utility>

namespace
{
const QStringList workerTypes{"Employee", "Contractor", "Intern"};

class EmployeePanel : public AntCard
{
public:
    explicit EmployeePanel(QWidget* parent) : AntCard(parent)
    {
        setBodyPadding(0);
        setObjectName("employeePanel");
        auto* body = bodyLayout();
        body->setSpacing(0);
        auto* header = new QHBoxLayout;
        header->setContentsMargins(24, 0, 24, 0);
        header->setSpacing(8);
        auto* heading = new AntTypography("All Employees", this);
        heading->setTitle(true);
        heading->setTitleLevel(Ant::TypographyTitleLevel::H4);
        heading->setFixedHeight(55);
        header->addWidget(heading);
        m_count = new AntTag(this);
        m_count->setStrong(true);
        header->addWidget(m_count);
        header->addStretch();
        m_search = new AntInput(this);
        m_search->setObjectName("search");
        m_search->setAllowClear(true);
        m_search->setPlaceholderText("Search...");
        m_search->setPrefixWidget(new AntIcon("SearchOutlined", m_search));
        m_search->setFixedWidth(218);
        header->addWidget(m_search);
        body->addLayout(header);
        auto* divider = new AntDivider(this);
        divider->setFixedHeight(1);
        body->addWidget(divider);
        auto* content = new QVBoxLayout;
        content->setContentsMargins(24, 43, 24, 24);
        content->setSpacing(20);
        auto* actions = new QHBoxLayout;
        actions->setSpacing(8);
        auto* filter = menu(actions, "Filter", "FilterOutlined", 86);
        auto* sort = menu(actions, "Sort", "SortAscendingOutlined", 81);
        m_columns = menu(actions, "Columns", "ColumnHeightOutlined", 110);
        actions->addStretch();
        content->addLayout(actions);
        table = createEmployeeTable(this, [this](int index, const QString& key) {
            showEmployee(table->rowAt(index), key);
        });
        table->setObjectName("employees");
        content->addWidget(table, 1);
        body->addLayout(content, 1);
        m_people = table->rows();
        m_count->setText(QString::number(m_people.size()));
        connect(m_search, &AntInput::textChanged, this, &EmployeePanel::search);

        filter->addItem("all", "All types");
        for (const auto& type : workerTypes)
            filter->addItem(type, type);
        connect(filter, &AntDropdown::itemTriggered, this, [this, filter](const QString& key) {
            m_workerType = key == "all" ? QString() : key;
            filter->menu()->setSelectedKey(key);
            search();
        });
        sort->addItem("none", "Original order");
        sort->addItem("asc", "Name (A–Z)");
        sort->addItem("desc", "Name (Z–A)");
        sort->addItem("id", "Worker ID");
        connect(sort, &AntDropdown::itemTriggered, this, [this, sort](const QString& key) {
            table->setSortOrder(key == "id" ? "id" : "name",
                key == "none" ? Ant::TableSortOrder::None : key == "desc" ?
                Ant::TableSortOrder::Descending : Ant::TableSortOrder::Ascending);
            sort->menu()->setSelectedKey(key);
        });
        updateColumnsMenu();
        connect(m_columns, &AntDropdown::itemTriggered, this, [this](const QString& key) {
            auto columns = table->columns();
            const auto order = table->sortOrder();
            const auto sortedBy = table->currentSortColumn();
            for (auto& column : columns)
                if (column.key == key)
                    column.hidden = !column.hidden;
            table->setColumns(columns);
            table->setSortOrder(sortedBy, order);
            updateColumnsMenu();
        });
    }

    AntTable* table = nullptr;

private:
    AntDropdown* menu(QHBoxLayout* layout, const QString& label, const QString& icon, int width)
    {
        auto* button = new AntButton(label, this);
        button->setObjectName(label.toLower());
        button->setButtonIconName(icon);
        button->setFixedSize(width, 32);
        layout->addWidget(button);
        auto* dropdown = new AntDropdown(this);
        dropdown->setObjectName(label.toLower() + "Menu");
        dropdown->setTrigger(Ant::DropdownTrigger::Click);
        dropdown->setPlacement(Ant::Placement::BottomLeft);
        dropdown->setTarget(button);
        connect(button, &AntButton::clicked, dropdown, [dropdown] { dropdown->setOpen(true); });
        return dropdown;
    }

    void updateColumnsMenu()
    {
        QVector<AntMenuItem> items;
        for (const auto& column : table->columns())
        {
            if (column.key == "name" || column.key == "actions")
                continue;
            AntMenuItem item{column.key, column.title};
            if (!column.hidden)
                item.iconName = "CheckOutlined";
            items.append(item);
        }
        m_columns->setItems(items);
    }

    void search()
    {
        const auto query = m_search->text().trimmed();
        QVector<AntTableRow> matches;
        for (const auto& person : std::as_const(m_people))
        {
            if (!m_workerType.isEmpty() && person.data.value("type") != m_workerType)
                continue;
            for (const auto* field : {"name", "email", "role", "type", "id"})
            {
                if (person.data.value(field).toString().contains(query, Qt::CaseInsensitive))
                {
                    matches.append(person);
                    break;
                }
            }
        }
        table->setRows(matches);
        m_count->setText(QString::number(table->rowCount()));
    }

    void showEmployee(const AntTableRow& person, const QString& action)
    {
        const bool remove = action == "delete";
        const bool view = action == "view";
        const auto id = person.data.value("id").toString();
        auto* dialog = new AntDialog(this);
        dialog->setObjectName("employeeDialog");
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle((remove ? "Delete " : view ? "Details " : "Edit ") + id);
        dialog->setMinimumWidth(qBound(dialog->minimumWidth(), screen()->availableGeometry().width() - 32, 416));
        auto* content = new QVBoxLayout(dialog->contentWidget());
        content->setContentsMargins(24, 16, 24, 24);
        content->setSpacing(20);
        auto* buttons = new QHBoxLayout;
        buttons->setSpacing(8);
        buttons->addStretch();
        auto* cancel = new AntButton(view ? "Close" : "Cancel", dialog);
        connect(cancel, &AntButton::clicked, dialog, &QDialog::reject);
        buttons->addWidget(cancel);
        auto* confirm = new AntButton(remove ? "Delete" : "Save", dialog);
        confirm->setObjectName("confirm");
        confirm->setButtonType(Ant::ButtonType::Primary);
        confirm->setDanger(remove);
        confirm->setVisible(!view);
        buttons->addWidget(confirm);
        if (remove)
        {
            auto* message = new AntTypography(QString("Remove %1 from the employee list?")
                                                .arg(person.data.value("name").toString()), dialog);
            message->setWordWrap(true);
            content->addWidget(message);
            connect(confirm, &AntButton::clicked, dialog, [this, dialog, id] {
                for (int i = 0; i < m_people.size(); ++i)
                    if (m_people.at(i).data.value("id") == id)
                    {
                        m_people.removeAt(i);
                        break;
                    }
                search();
                dialog->accept();
            });
        }
        else
        {
            auto* form = new QFormLayout;
            form->setVerticalSpacing(12);
            form->setHorizontalSpacing(16);
            form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
            form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            QMap<QString, AntInput*> fields;
            for (const auto* key : {"name", "email", "role"})
            {
                auto* field = new AntInput(dialog);
                field->setObjectName(key);
                field->setText(person.data.value(key).toString());
                field->setReadOnly(view);
                fields.insert(key, field);
                QString label = key;
                label[0] = label[0].toUpper();
                form->addRow(new AntTypography(label, dialog), field);
            }
            auto* type = new AntSelect(dialog);
            type->setObjectName("workerType");
            type->addItems(workerTypes);
            type->setCurrentText(person.data.value("type").toString());
            type->setEnabled(!view);
            form->addRow(new AntTypography("Worker Type", dialog), type);
            content->addLayout(form);
            if (!view)
                fields.value("name")->setFocus(Qt::OtherFocusReason);
            connect(confirm, &AntButton::clicked, dialog, [this, dialog, id, fields, type] {
                for (auto it = fields.cbegin(); it != fields.cend(); ++it)
                {
                    const auto text = it.value()->text().trimmed();
                    static const QRegularExpression email(QStringLiteral("^[^\\s@]+@[^\\s@]+$"));
                    const bool valid = !text.isEmpty() && (it.key() != "email" || email.match(text).hasMatch());
                    it.value()->setStatus(valid ? Ant::Status::Normal : Ant::Status::Error);
                    if (!valid)
                    {
                        AntMessage::warning("Enter a valid " + it.key() + ".", dialog);
                        return;
                    }
                }
                for (auto& row : m_people)
                    if (row.data.value("id") == id)
                    {
                        for (auto it = fields.cbegin(); it != fields.cend(); ++it)
                            row.data[it.key()] = it.value()->text().trimmed();
                        row.data["type"] = type->currentText();
                        break;
                    }
                search();
                dialog->accept();
            });
        }
        content->addLayout(buttons);
        // Keep the frameless AntDialog chrome when QDialog::open runs on macOS.
        dialog->setWindowModality(Qt::WindowModal);
        dialog->open();
    }

    QVector<AntTableRow> m_people;
    QString m_workerType;
    AntInput* m_search;
    AntTag* m_count;
    AntDropdown* m_columns;
};
} // namespace

QWidget* createEmployeePanel(QWidget* parent, AntTable*& table)
{
    auto* panel = new EmployeePanel(parent);
    table = panel->table;
    return panel;
}

bool saveEmployees(const AntTable& table, const QString& path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    QStringList keys, labels;
    for (const auto& column : table.columns())
    {
        if (column.hidden || column.key == "actions")
            continue;
        keys << column.key;
        labels << column.title;
        if (column.key == "name")
        {
            keys << "email";
            labels << "Email";
        }
    }
    QByteArray csv = labels.join(',').toUtf8() + "\r\n";
    for (const auto& row : table.rows())
    {
        QStringList values;
        for (const auto& key : keys)
        {
            auto text = row.data.value(key).toString();
            // Keep edited cells literal when the CSV is opened in a spreadsheet.
            if (!text.isEmpty() && QStringLiteral("=+-@\t\r\n").contains(text.front()))
                text.prepend(QLatin1Char('\''));
            values << '"' + text.replace("\"", "\"\"") + '"';
        }
        csv += values.join(',').toUtf8() + "\r\n";
    }
    return file.write(csv) == csv.size() && file.commit();
}
