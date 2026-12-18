#include "Pages.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QTime>
#include <QVBoxLayout>
#include <QWidget>

#include "PageCommon.h"
#include "core/AntTypes.h"
#include "widgets/AntButton.h"
#include "widgets/AntCard.h"
#include "widgets/AntInput.h"
#include "widgets/AntRadio.h"
#include "widgets/AntRate.h"
#include "widgets/AntSegmented.h"
#include "widgets/AntSelect.h"
#include "widgets/AntSlider.h"
#include "widgets/AntSwitch.h"
#include "widgets/AntTimePicker.h"
#include "widgets/AntTransfer.h"
#include "widgets/AntTree.h"
#include "widgets/AntTreeSelect.h"
#include "widgets/AntTypography.h"
#include "widgets/AntUpload.h"

namespace example::pages
{
QWidget* createRadioPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basicRow = new QHBoxLayout();
        basicRow->setSpacing(16);
        auto* radioA = new AntRadio(QStringLiteral("A"));
        auto* radioB = new AntRadio(QStringLiteral("B"));
        auto* radioC = new AntRadio(QStringLiteral("C"));
        radioA->setChecked(true);
        basicRow->addWidget(radioA);
        basicRow->addWidget(radioB);
        basicRow->addWidget(radioC);
        basicRow->addStretch();
        cl->addLayout(basicRow);

        auto* echo = makeSecondaryText(QStringLiteral("Selected: A"), page);
        const auto reflect = [echo](const QString& label) {
            echo->setText(QStringLiteral("Selected: %1").arg(label));
        };
        QObject::connect(radioA, &AntRadio::toggled, echo, [reflect](bool checked) {
            if (checked) reflect(QStringLiteral("A"));
        });
        QObject::connect(radioB, &AntRadio::toggled, echo, [reflect](bool checked) {
            if (checked) reflect(QStringLiteral("B"));
        });
        QObject::connect(radioC, &AntRadio::toggled, echo, [reflect](bool checked) {
            if (checked) reflect(QStringLiteral("C"));
        });
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Button Style"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* buttonRow = new QHBoxLayout();
        buttonRow->setSpacing(0);
        auto* daily = new AntRadio(QStringLiteral("Daily"));
        daily->setButtonStyle(true);
        daily->setChecked(true);
        auto* weekly = new AntRadio(QStringLiteral("Weekly"));
        weekly->setButtonStyle(true);
        auto* monthly = new AntRadio(QStringLiteral("Monthly"));
        monthly->setButtonStyle(true);
        buttonRow->addWidget(daily);
        buttonRow->addWidget(weekly);
        buttonRow->addWidget(monthly);
        buttonRow->addStretch();
        cl->addLayout(buttonRow);

    }

    layout->addStretch();
    return page;
}

QWidget* createRatePage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basic = new AntRate();
        basic->setValue(3.0);
        cl->addWidget(basic, 0, Qt::AlignLeft);

        auto* echo = makeSecondaryText(QStringLiteral("Value: 3"), page);
        QObject::connect(basic, &AntRate::valueChanged, echo, [echo](double value) {
            echo->setText(QStringLiteral("Value: %1").arg(value));
        });
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Half & Disabled"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* row = new QHBoxLayout();
        row->setSpacing(16);
        auto* half = new AntRate();
        half->setAllowHalf(true);
        half->setValue(2.5);
        auto* disabled = new AntRate();
        disabled->setDisabled(true);
        disabled->setValue(3.0);
        row->addWidget(half);
        row->addWidget(disabled);
        row->addStretch();
        cl->addLayout(row);

    }

    layout->addStretch();
    return page;
}

QWidget* createSelectPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basic = new AntSelect();
        basic->setEditable(true);
        basic->addOptions({QStringLiteral("Apple"), QStringLiteral("Banana"), QStringLiteral("Orange")});
        basic->setCurrentIndex(0);
        basic->setFixedWidth(160);
        cl->addWidget(basic, 0, Qt::AlignLeft);

        auto* echo = makeSecondaryText(QStringLiteral("Selected: Apple"), page);
        QObject::connect(basic, &AntSelect::currentTextChanged, echo, [echo](const QString& text) {
            echo->setText(QStringLiteral("Selected: %1").arg(text));
        });
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Multiple with maxCount"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* multi = new AntSelect();
        multi->setSelectMode(Ant::SelectMode::Multiple);
        multi->setMaxCount(3);
        multi->setPopupMatchSelectWidth(false);
        auto* clear = new AntButton(QStringLiteral("Clear selection"));
        clear->setButtonType(Ant::ButtonType::Text);
        QObject::connect(clear, &AntButton::clicked, multi, &AntSelect::clearSelection);
        multi->setPopupFooterWidget(clear);
        multi->setMaxTagCount(2);
        multi->setAllowClear(true);
        multi->setPlaceholderText(QStringLiteral("Choose up to three fruits"));
        multi->addOptions({QStringLiteral("Apple"), QStringLiteral("Banana"), QStringLiteral("Orange"),
                           QStringLiteral("Cherry"), QStringLiteral("Peach"), QStringLiteral("Mango"),
                           QStringLiteral("Grape"), QStringLiteral("Pear")});
        auto* count = makeSecondaryText(QString(), page);
        QObject::connect(multi, &AntSelect::selectionChanged, count, [multi, count](const QList<QVariant>& values) {
            count->setText(QStringLiteral("Selected %1 / %2").arg(values.size()).arg(multi->maxCount()));
        });
        multi->addSelectedIndex(0);
        multi->setFixedWidth(280);
        cl->addWidget(multi, 0, Qt::AlignLeft);
        cl->addWidget(count);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Sizes"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* sizeRow = new QHBoxLayout();
        sizeRow->setSpacing(12);
        auto* large = new AntSelect();
        large->setSelectSize(Ant::Size::Large);
        large->addOptions({QStringLiteral("Large"), QStringLiteral("B")});
        large->setCurrentIndex(0);
        large->setFixedWidth(120);
        auto* middle = new AntSelect();
        middle->addOptions({QStringLiteral("Middle"), QStringLiteral("B")});
        middle->setCurrentIndex(0);
        middle->setFixedWidth(120);
        auto* small = new AntSelect();
        small->setSelectSize(Ant::Size::Small);
        small->addOptions({QStringLiteral("Small"), QStringLiteral("B")});
        small->setCurrentIndex(0);
        small->setFixedWidth(120);
        sizeRow->addWidget(large);
        sizeRow->addWidget(middle);
        sizeRow->addWidget(small);
        sizeRow->addStretch();
        cl->addLayout(sizeRow);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Input and Select variants"));
        auto* controls = new QHBoxLayout;
        auto* status = new AntSegmented(card);
        status->setOptions({{QStringLiteral("normal"), QStringLiteral("Normal")},
                            {QStringLiteral("warning"), QStringLiteral("Warning")},
                            {QStringLiteral("error"), QStringLiteral("Error")}});
        status->setCurrentIndex(0);
        controls->addWidget(status);
        controls->addSpacing(16);
        auto* disabled = new AntSwitch(card);
        disabled->setAccessibleName(QStringLiteral("Disable fields"));
        controls->addWidget(disabled);
        controls->addWidget(makeSecondaryText(QStringLiteral("Disabled"), card));
        controls->addStretch();
        card->bodyLayout()->addLayout(controls);

        auto* grid = new QGridLayout;
        grid->setSpacing(12);
        const auto addRow = [&](int row, const QString& label, Ant::Variant variant) {
            auto* input = new AntInput(card);
            input->setVariant(variant);
            input->setAllowClear(true);
            input->setText(QStringLiteral("Design system"));
            input->setAccessibleName(label + QStringLiteral(" input"));
            auto* select = new AntSelect(card);
            select->setVariant(variant);
            select->setAllowClear(true);
            select->setAccessibleName(label + QStringLiteral(" select"));
            select->setPlaceholderText(QStringLiteral("Choose a fruit"));
            select->addOptions({QStringLiteral("Apple"), QStringLiteral("Banana")});
            select->addOption(QStringLiteral("Cherry"), 3, true);
            select->addOption(QStringLiteral("Pear"));
            grid->addWidget(makeSecondaryText(label, card), row, 0);
            grid->addWidget(input, row, 1);
            grid->addWidget(select, row, 2);
            const auto fieldStatus = [](int index) {
                return index == 1 ? Ant::Status::Warning : index == 2 ? Ant::Status::Error : Ant::Status::Normal;
            };
            QObject::connect(status, &AntSegmented::currentIndexChanged, input,
                             [input, fieldStatus](int index) { input->setStatus(fieldStatus(index)); });
            QObject::connect(status, &AntSegmented::currentIndexChanged, select,
                             [select, fieldStatus](int index) { select->setStatus(fieldStatus(index)); });
            QObject::connect(disabled, &AntSwitch::checkedChanged, input, &QWidget::setDisabled);
            QObject::connect(disabled, &AntSwitch::checkedChanged, select, &QWidget::setDisabled);
        };
        addRow(0, QStringLiteral("Outlined"), Ant::Variant::Outlined);
        addRow(1, QStringLiteral("Filled"), Ant::Variant::Filled);
        addRow(2, QStringLiteral("Borderless"), Ant::Variant::Borderless);
        addRow(3, QStringLiteral("Underlined"), Ant::Variant::Underlined);
        grid->setColumnStretch(1, 1);
        grid->setColumnStretch(2, 1);
        card->bodyLayout()->addLayout(grid);
    }

    layout->addStretch();
    return page;
}

QWidget* createSliderPage(QWidget* owner)
{
    Q_UNUSED(owner)
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basic = new AntSlider();
        basic->setFixedWidth(400);
        basic->setValue(30);
        cl->addWidget(basic, 0, Qt::AlignLeft);

        auto* echo = makeSecondaryText(QStringLiteral("Value: 30"), page);
        QObject::connect(basic, &AntSlider::valueChanged, echo, [echo](int value) {
            echo->setText(QStringLiteral("Value: %1").arg(value));
        });
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Range"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* range = new AntSlider();
        range->setRangeMode(true);
        range->setRangeValues(20, 60);
        range->setFixedWidth(400);
        cl->addWidget(range, 0, Qt::AlignLeft);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("With Step"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* marks = new AntSlider();
        marks->setSingleStep(25);
        marks->setMarks({{0, QStringLiteral("A")}, {25, QStringLiteral("B")}, {50, QStringLiteral("C")},
                         {75, QStringLiteral("D")}, {100, QStringLiteral("E")}});
        marks->setValue(50);
        marks->setFixedSize(400, 46);
        cl->addWidget(marks, 0, Qt::AlignLeft);

    }

    layout->addStretch();
    return page;
}

QWidget* createSwitchPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basicRow = new QHBoxLayout();
        basicRow->setSpacing(16);
        auto* onSwitch = new AntSwitch();
        onSwitch->setChecked(true);
        auto* offSwitch = new AntSwitch();
        basicRow->addWidget(onSwitch);
        basicRow->addWidget(offSwitch);
        basicRow->addStretch();
        cl->addLayout(basicRow);

        auto* echo = makeSecondaryText(QStringLiteral("State: ON | OFF"), page);
        const auto reflect = [echo, onSwitch, offSwitch]() {
            echo->setText(QStringLiteral("State: %1 | %2")
                              .arg(onSwitch->isChecked() ? QStringLiteral("ON") : QStringLiteral("OFF"))
                              .arg(offSwitch->isChecked() ? QStringLiteral("ON") : QStringLiteral("OFF")));
        };
        QObject::connect(onSwitch, &AntSwitch::toggled, echo, reflect);
        QObject::connect(offSwitch, &AntSwitch::toggled, echo, reflect);
        cl->addWidget(echo);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("With Text"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* textRow = new QHBoxLayout();
        textRow->setSpacing(16);
        auto* textSwitch = new AntSwitch();
        textSwitch->setCheckedText(QStringLiteral("ON"));
        textSwitch->setUncheckedText(QStringLiteral("OFF"));
        textSwitch->setChecked(true);
        auto* digitSwitch = new AntSwitch();
        digitSwitch->setCheckedText(QStringLiteral("1"));
        digitSwitch->setUncheckedText(QStringLiteral("0"));
        textRow->addWidget(textSwitch);
        textRow->addWidget(digitSwitch);
        textRow->addStretch();
        cl->addLayout(textRow);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Disabled"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* disabledOn = new AntSwitch();
        disabledOn->setChecked(true);
        disabledOn->setEnabled(false);
        cl->addWidget(disabledOn, 0, Qt::AlignLeft);

    }

    layout->addStretch();
    return page;
}

QWidget* createTimePickerPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);
        auto* basicRow = new QHBoxLayout();
        basicRow->setSpacing(12);
        auto* basic = new AntTimePicker();
        auto* range = new AntTimePicker();
        range->setRangeMode(true);
        basicRow->addWidget(basic);
        basicRow->addWidget(range);
        basicRow->addStretch();
        cl->addLayout(basicRow);

    }

    layout->addStretch();
    return page;
}

QWidget* createTransferPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    auto* card = makeCard(layout, QStringLiteral("Basic"));
    auto* cl = card->bodyLayout();
    cl->setAlignment(Qt::AlignTop);

    auto* transfer = new AntTransfer(card);
    transfer->setSourceItems({QStringLiteral("Item 0"), QStringLiteral("Item 1"), QStringLiteral("Item 2"),
                              QStringLiteral("Item 3"), QStringLiteral("Item 4"), QStringLiteral("Item 5"),
                              QStringLiteral("Item 6"), QStringLiteral("Item 7"), QStringLiteral("Item 8"),
                              QStringLiteral("Item 9")});
    transfer->setTargetItems({});
    cl->addWidget(transfer, 0, Qt::AlignLeft);

    layout->addStretch();
    return page;
}

QWidget* createTreeSelectPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Basic"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);

        auto* treeSelect = new AntTreeSelect(card);
        treeSelect->setPlaceholder(QStringLiteral("Please select"));
        treeSelect->setFixedWidth(240);

        QVector<AntTreeNode> treeData;
        AntTreeNode parent1;
        parent1.key = QStringLiteral("1");
        parent1.title = QStringLiteral("Node 1");
        parent1.children.push_back({QStringLiteral("1-1"), QStringLiteral("Child 1-1")});
        parent1.children.push_back({QStringLiteral("1-2"), QStringLiteral("Child 1-2")});
        treeData.push_back(parent1);

        AntTreeNode parent2;
        parent2.key = QStringLiteral("2");
        parent2.title = QStringLiteral("Node 2");
        treeData.push_back(parent2);

        treeSelect->setTreeData(treeData);
        cl->addWidget(treeSelect, 0, Qt::AlignLeft);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Search and select"));
        auto* search = new AntTreeSelect(card);
        search->setFixedWidth(280);
        search->setPlaceholder(QStringLiteral("Find a city"));
        search->setShowSearch(true);
        search->setAllowClear(true);
        search->setTreeData({
            {QStringLiteral("asia"), QStringLiteral("Asia"), {}, {
                {QStringLiteral("china"), QStringLiteral("China"), {}, {
                    {QStringLiteral("shanghai"), QStringLiteral("Shanghai")},
                    {QStringLiteral("shenzhen"), QStringLiteral("Shenzhen")}}},
                {QStringLiteral("japan"), QStringLiteral("Japan"), {}, {
                    {QStringLiteral("tokyo"), QStringLiteral("Tokyo")}}}}},
            {QStringLiteral("europe"), QStringLiteral("Europe"), {}, {
                {QStringLiteral("paris"), QStringLiteral("Paris")}}}
        });
        card->bodyLayout()->addWidget(search, 0, Qt::AlignLeft);
        card->bodyLayout()->addWidget(makeSecondaryText(
            QStringLiteral("Type Sh to find Shanghai and Shenzhen. Use the arrow keys and Enter to select."), card));
    }
    layout->addStretch();
    return page;
}

QWidget* createUploadPage(QWidget* /*owner*/)
{
    auto [page, layout] = makePage();

    {
        auto* card = makeCard(layout, QStringLiteral("Default"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);

        auto* upload = new AntUpload(card);
        upload->setFixedWidth(180);
        cl->addWidget(upload, 0, Qt::AlignLeft);

    }

    {
        auto* card = makeCard(layout, QStringLiteral("Dragger"));
        auto* cl = card->bodyLayout();
        cl->setAlignment(Qt::AlignTop);

        auto* dragger = new AntUpload(card);
        dragger->setDraggerMode(true);
        dragger->setMultiple(true);
        dragger->setFixedSize(480, 150);
        cl->addWidget(dragger, 0, Qt::AlignLeft);

    }

    layout->addStretch();
    return page;
}
}
