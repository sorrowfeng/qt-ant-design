#include "Pages.h"

#include <QColor>
#include <QDate>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QStringList>
#include <QTime>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "PageCommon.h"
#include "core/AntTypes.h"
#include "widgets/AntCard.h"
#include "widgets/AntAutoComplete.h"
#include "widgets/AntButton.h"
#include "widgets/AntCascader.h"
#include "widgets/AntCheckBox.h"
#include "widgets/AntColorPicker.h"
#include "widgets/AntDatePicker.h"
#include "widgets/AntForm.h"
#include "widgets/AntInput.h"
#include "widgets/AntInputNumber.h"
#include "widgets/AntMentions.h"
#include "widgets/AntMessage.h"
#include "widgets/AntPlainTextEdit.h"
#include "widgets/AntSelect.h"
#include "widgets/AntSwitch.h"
#include "widgets/AntTypography.h"

namespace example::pages
{
QWidget* createAutoCompletePage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    auto* card = makeCard(layout, QStringLiteral("Basic"));
    auto* cl = card->bodyLayout();
    cl->setAlignment(Qt::AlignTop);

    auto* ac = new AntAutoComplete(card);
    ac->setFixedWidth(280);
    ac->setPlaceholderText(QStringLiteral("Type to search..."));
    ac->addSuggestion(QStringLiteral("a"));
    ac->addSuggestion(QStringLiteral("aa"));
    ac->addSuggestion(QStringLiteral("a!"));
    cl->addWidget(ac, 0, Qt::AlignLeft);

    layout->addStretch();
    return page;
}

QWidget* createCascaderPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);

        auto* cascader = new AntCascader(card);
        cascader->setFixedWidth(280);
        cascader->setPlaceholder(QStringLiteral("Please select"));

        QVector<AntCascaderOption> options;
        AntCascaderOption zhejiang;
        zhejiang.value = QStringLiteral("zhejiang");
        zhejiang.label = QStringLiteral("Zhejiang");
        zhejiang.isLeaf = false;
        AntCascaderOption hangzhou;
        hangzhou.value = QStringLiteral("hangzhou");
        hangzhou.label = QStringLiteral("Hangzhou");
        hangzhou.isLeaf = false;
        hangzhou.children.push_back({QStringLiteral("xihu"), QStringLiteral("West Lake")});
        zhejiang.children.push_back(hangzhou);
        options.push_back(zhejiang);

        AntCascaderOption jiangsu;
        jiangsu.value = QStringLiteral("jiangsu");
        jiangsu.label = QStringLiteral("Jiangsu");
        jiangsu.isLeaf = false;
        AntCascaderOption nanjing;
        nanjing.value = QStringLiteral("nanjing");
        nanjing.label = QStringLiteral("Nanjing");
        nanjing.isLeaf = false;
        nanjing.children.push_back({QStringLiteral("zhonghua"), QStringLiteral("Zhonghua")});
        jiangsu.children.push_back(nanjing);
        options.push_back(jiangsu);

        cascader->setOptions(options);
        cl->addWidget(cascader, 0, Qt::AlignLeft);

    }

    layout->addStretch();
    return page;
}

QWidget* createCheckboxPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basicRow = new QHBoxLayout();
        basicRow->setSpacing(16);
        auto* apple = new AntCheckBox(QStringLiteral("Apple"));
        auto* banana = new AntCheckBox(QStringLiteral("Banana"));
        banana->setChecked(true);
        auto* orange = new AntCheckBox(QStringLiteral("Orange"));
        basicRow->addWidget(apple);
        basicRow->addWidget(banana);
        basicRow->addWidget(orange);
        basicRow->addStretch();
        cl->addLayout(basicRow);

        auto* echo = makeSecondaryText(QStringLiteral("Checked: Banana"), page);
        const auto reflect = [echo, apple, banana, orange]() {
            QStringList checked;
            if (apple->isChecked()) checked << QStringLiteral("Apple");
            if (banana->isChecked()) checked << QStringLiteral("Banana");
            if (orange->isChecked()) checked << QStringLiteral("Orange");
            echo->setText(checked.isEmpty() ? QStringLiteral("Checked: (none)")
                                           : QStringLiteral("Checked: %1").arg(checked.join(QStringLiteral(", "))));
        };
        QObject::connect(apple, &AntCheckBox::toggled, echo, [reflect](bool) { reflect(); });
        QObject::connect(banana, &AntCheckBox::toggled, echo, [reflect](bool) { reflect(); });
        QObject::connect(orange, &AntCheckBox::toggled, echo, [reflect](bool) { reflect(); });
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Group"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* groupRow = new QHBoxLayout();
        groupRow->setSpacing(16);
        auto* apple = new AntCheckBox(QStringLiteral("Apple"));
        apple->setChecked(true);
        auto* banana = new AntCheckBox(QStringLiteral("Banana"));
        auto* orange = new AntCheckBox(QStringLiteral("Orange"));
        groupRow->addWidget(apple);
        groupRow->addWidget(banana);
        groupRow->addWidget(orange);
        groupRow->addStretch();
        cl->addLayout(groupRow);

    }

    layout->addStretch();
    return page;
}

QWidget* createColorPickerPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);

        auto* row = new QHBoxLayout();
        row->setSpacing(20);
        auto* picker = new AntColorPicker(QColor(QStringLiteral("#1677ff")), card);
        row->addWidget(picker);
        row->addWidget(makeText(QStringLiteral("Pick a color"), card));
        row->addStretch();
        cl->addLayout(row);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("With Text"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);

        auto* picker = new AntColorPicker(QColor(QStringLiteral("#52c41a")), card);
        picker->setShowText(true);
        cl->addWidget(picker, 0, Qt::AlignLeft);

    }

    layout->addStretch();
    return page;
}

QWidget* createDatePickerPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basicRow = new QHBoxLayout();
        basicRow->setSpacing(24);
        auto* basic = new AntDatePicker();
        auto* range = new AntDatePicker();
        range->setRangeMode(true);
        basicRow->addWidget(basic);
        basicRow->addWidget(range);
        basicRow->addStretch();
        cl->addLayout(basicRow);

        auto* echo = makeSecondaryText(QStringLiteral("Selected: (none)"), page);
        QObject::connect(basic, &AntDatePicker::selectedDateChanged, echo, [echo](const QDate& date) {
            echo->setText(QStringLiteral("Selected: %1").arg(date.toString(Qt::ISODate)));
        });
        QObject::connect(range, &AntDatePicker::dateRangeChanged, echo, [echo](const QDate& minDate, const QDate& maxDate) {
            echo->setText(QStringLiteral("Range: %1 ~ %2")
                              .arg(minDate.toString(Qt::ISODate), maxDate.toString(Qt::ISODate)));
        });
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Sizes"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* sizeRow = new QHBoxLayout();
        sizeRow->setSpacing(12);
        auto* large = new AntDatePicker();
        large->setPickerSize(Ant::Size::Large);
        large->setPlaceholderText(QStringLiteral("Large"));
        auto* middle = new AntDatePicker();
        middle->setPlaceholderText(QStringLiteral("Middle"));
        auto* small = new AntDatePicker();
        small->setPickerSize(Ant::Size::Small);
        small->setPlaceholderText(QStringLiteral("Small"));
        sizeRow->addWidget(large);
        sizeRow->addWidget(middle);
        sizeRow->addWidget(small);
        sizeRow->addStretch();
        cl->addLayout(sizeRow);

    }

    layout->addStretch();
    return page;
}

QWidget* createFormPage(QWidget* owner)
{
    auto [page, layout] = makePage();

    auto* card = makeCard(layout, QStringLiteral("Basic Form"));
    auto* cl = card->bodyLayout();
    cl->setAlignment(Qt::AlignTop);

    auto* form = new AntForm(card);
    form->setFixedWidth(480);
    form->setLabelWidth(112);
    form->setItemSpacing(24);

    auto* username = new AntInput(form);
    username->setPlaceholderText(QStringLiteral("Enter username"));
    auto* usernameItem = form->addItem(QStringLiteral("Username"), username, true);
    Ant::FormRule usernameRule;
    usernameRule.required = true;
    usernameRule.minLength = 3;
    usernameRule.message = QStringLiteral("At least 3 characters");
    usernameItem->setRules({usernameRule});

    auto* password = new AntInput(form);
    password->setPasswordMode(true);
    password->setPlaceholderText(QStringLiteral("Enter password"));
    auto* passwordItem = form->addItem(QStringLiteral("Password"), password, true);
    Ant::FormRule passwordRule;
    passwordRule.required = true;
    passwordRule.minLength = 6;
    passwordRule.message = QStringLiteral("At least 6 characters");
    passwordItem->setRules({passwordRule});

    auto* email = new AntInput(form);
    email->setPlaceholderText(QStringLiteral("Enter email"));
    auto* emailItem = form->addItem(QStringLiteral("Email"), email);
    Ant::FormRule emailRule;
    emailRule.type = QStringLiteral("email");
    emailRule.message = QStringLiteral("Invalid email address");
    emailItem->setRules({emailRule});

    auto* gender = new AntSelect(form);
    gender->setPlaceholderText(QStringLiteral("Select"));
    gender->addOptions({QStringLiteral("Male"), QStringLiteral("Female")});
    form->addItem(QStringLiteral("Gender"), gender);

    auto* remember = new AntCheckBox(QStringLiteral("Remember me"), form);
    form->addItem(QStringLiteral("Remember"), remember);

    auto* submit = new AntButton(QStringLiteral("Submit"), form);
    submit->setButtonType(Ant::ButtonType::Primary);
    submit->setFixedWidth(submit->sizeHint().width());
    auto* submitItem = form->addItem(QStringLiteral(" "), submit);
    submitItem->setColon(false);

    form->setOnFinish([owner](const QVariantMap&) {
        AntMessage::success(QStringLiteral("Form submitted"), owner);
    });

    QObject::connect(submit, &AntButton::clicked, owner, [form]() {
        form->finish();
    });

    cl->addWidget(form, 0, Qt::AlignLeft);

    auto* contacts = makeCard(layout, QStringLiteral("Dynamic contacts"));
    auto* list = new AntFormList(contacts);
    list->setItemFactory([](int) {
        auto* field = new AntFormItem;
        field->setFieldName(QStringLiteral("email"));
        field->setLabel(QStringLiteral("Email"));
        auto* input = new AntInput(field);
        input->setPlaceholderText(QStringLiteral("name@example.com"));
        field->setFieldWidget(input);
        return field;
    });
    auto* summary = makeSecondaryText(QString(), contacts);
    QObject::connect(list, &AntFormList::fieldsChanged, summary, [summary](const QList<QVariantMap>& rows) {
        int filled = 0;
        for (const auto& row : rows)
            if (!row.value(QStringLiteral("email")).toString().trimmed().isEmpty())
                ++filled;
        summary->setText(QStringLiteral("%1 of %2 contacts filled in").arg(filled).arg(rows.size()));
    });
    list->setMaxCount(5);
    list->setMinCount(1);
    contacts->bodyLayout()->addWidget(list);
    contacts->bodyLayout()->addWidget(summary);

    layout->addStretch();
    return page;
}

QWidget* createInputPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basicRow = new QHBoxLayout();
        basicRow->setSpacing(12);
        auto* basic = new AntInput();
        basic->setPlaceholderText(QStringLiteral("Basic input"));
        basic->setFixedWidth(240);
        auto* disabled = new AntInput();
        disabled->setPlaceholderText(QStringLiteral("Disabled"));
        disabled->setFixedWidth(240);
        disabled->setEnabled(false);
        basicRow->addWidget(basic);
        basicRow->addWidget(disabled);
        basicRow->addStretch();
        cl->addLayout(basicRow);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Sizes"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* sizeRow = new QHBoxLayout();
        sizeRow->setSpacing(12);
        auto* large = new AntInput();
        large->setPlaceholderText(QStringLiteral("Large"));
        large->setInputSize(Ant::Size::Large);
        large->setFixedWidth(180);
        auto* middle = new AntInput();
        middle->setPlaceholderText(QStringLiteral("Middle"));
        middle->setFixedWidth(180);
        auto* small = new AntInput();
        small->setPlaceholderText(QStringLiteral("Small"));
        small->setInputSize(Ant::Size::Small);
        small->setFixedWidth(180);
        sizeRow->addWidget(large);
        sizeRow->addWidget(middle);
        sizeRow->addWidget(small);
        sizeRow->addStretch();
        cl->addLayout(sizeRow);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Search & Password"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* searchRow = new QHBoxLayout();
        searchRow->setSpacing(12);
        auto* search = new AntInput();
        search->setPlaceholderText(QStringLiteral("Search"));
        search->setSearchMode(true);
        search->setAllowClear(true);
        search->setFixedWidth(280);
        auto* password = new AntInput();
        password->setPlaceholderText(QStringLiteral("Password"));
        password->setPasswordMode(true);
        password->setFixedWidth(200);
        searchRow->addWidget(search);
        searchRow->addWidget(password);
        searchRow->addStretch();
        cl->addLayout(searchRow);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("TextArea"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* textArea = new AntPlainTextEdit(card);
        textArea->setPlaceholderText(QStringLiteral("Enter text..."));
        textArea->setFixedSize(400, 78);
        textArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        textArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        cl->addWidget(textArea, 0, Qt::AlignLeft);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("With Addon"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* addon = new AntInput();
        addon->setAddonBefore(QStringLiteral("http://"));
        addon->setAddonAfter(QStringLiteral(".com"));
        addon->setText(QStringLiteral("mysite"));
        addon->setFixedWidth(300);
        cl->addWidget(addon, 0, Qt::AlignLeft);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Input.OTP"));
        auto* otp = new AntInputOTP(card);
        otp->setSize(Ant::Size::Large);
        otp->setVariant(Ant::Variant::Filled);
        otp->setText(QStringLiteral("4320"));
        card->bodyLayout()->addWidget(otp, 0, Qt::AlignLeft);
    }
    layout->addStretch();
    return page;
}

QWidget* createInputNumberPage(QWidget* owner)
{
    Q_UNUSED(owner)
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basic = new AntInputNumber();
        basic->setRange(1, 10);
        basic->setControlsVisible(false);
        basic->setValue(3);
        basic->setFixedWidth(90);
        cl->addWidget(basic, 0, Qt::AlignLeft);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("With Prefix/Suffix"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* formatRow = new QHBoxLayout();
        formatRow->setSpacing(12);
        auto* currency = new AntInputNumber();
        currency->setPrefixText(QStringLiteral("$ "));
        currency->setRange(0, 100000);
        currency->setControlsVisible(false);
        currency->setValue(100);
        currency->setFixedWidth(160);
        auto* percent = new AntInputNumber();
        percent->setRange(0, 100);
        percent->setAddonAfterText(QStringLiteral("%"));
        percent->setControlsVisible(false);
        percent->setValue(50);
        percent->setFixedWidth(160);
        formatRow->addWidget(currency);
        formatRow->addWidget(percent);
        formatRow->addStretch();
        cl->addLayout(formatRow);

    }

    layout->addStretch();
    return page;
}

QWidget* createMentionsPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    auto* card = makeCard(layout, QStringLiteral("Basic"));
    auto* cl = card->bodyLayout();
    cl->setAlignment(Qt::AlignTop);

    auto* mentions = new AntMentions(card);
    mentions->setPlaceholderText(QStringLiteral("Type @ to mention"));
    mentions->setSuggestions({QStringLiteral("afc163"), QStringLiteral("zombieJ")});
    mentions->setRows(3);
    mentions->setFixedWidth(400);
    cl->addWidget(mentions, 0, Qt::AlignLeft);

    layout->addStretch();
    return page;
}
}
