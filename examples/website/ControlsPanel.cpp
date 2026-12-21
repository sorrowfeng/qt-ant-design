#include "Website.h"

#include "widgets/AntBadge.h"
#include "widgets/AntButton.h"
#include "widgets/AntCard.h"
#include "widgets/AntCheckBox.h"
#include "widgets/AntColorPicker.h"
#include "widgets/AntDatePicker.h"
#include "widgets/AntDropdown.h"
#include "widgets/AntInput.h"
#include "widgets/AntMessage.h"
#include "widgets/AntPopconfirm.h"
#include "widgets/AntProgress.h"
#include "widgets/AntQRCode.h"
#include "widgets/AntRadio.h"
#include "widgets/AntRate.h"
#include "widgets/AntSegmented.h"
#include "widgets/AntSelect.h"
#include "widgets/AntSpace.h"
#include "widgets/AntSpin.h"
#include "widgets/AntSteps.h"
#include "widgets/AntSwitch.h"
#include "widgets/AntTag.h"
#include "widgets/AntWidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

namespace
{
AntCard* makeCard(QWidget* parent, int padding)
{
    auto* card = new AntCard(parent);
    card->setVariant(Ant::Variant::Borderless);
    card->setBodyPadding(padding);
    card->setElevated(true);
    return card;
}

AntSpace* makeDropdown(QWidget* parent)
{
    auto* buttons = new AntSpace(parent);
    buttons->setCompact(true);
    auto* label = new AntButton(QStringLiteral("Dropdown"), buttons);
    label->setFixedSize(96, 32);
    auto* arrow = new AntButton(buttons);
    arrow->setButtonIconName(QStringLiteral("DownOutlined"));
    arrow->setAccessibleName(QStringLiteral("Show options"));
    arrow->setFixedSize(32, 32);
    buttons->addItem(label);
    buttons->addItem(arrow);

    auto* menu = new AntDropdown(buttons);
    menu->setTarget(arrow);
    menu->setPlacement(Ant::Placement::BottomRight);
    for (int i = 0; i < 5; ++i)
        menu->addItem(QStringLiteral("opt%1").arg(i), QStringLiteral("Option %1").arg(i));
    QObject::connect(arrow, &AntButton::clicked, menu, [menu] { menu->setOpen(true); });
    QObject::connect(label, &AntButton::clicked, menu, [menu] { menu->setOpen(!menu->isOpen()); });
    QObject::connect(menu, &AntDropdown::itemTriggered, label, [label](const QString& key) {
        label->setText(QStringLiteral("Option %1").arg(key.mid(3)));
    });
    return buttons;
}

void addDataEntry(QWidget* panel, QVBoxLayout* column)
{
    auto* email = new AntInput(panel);
    email->setPlaceholderText(QStringLiteral("hi@example.com"));
    auto* select = new AntSelect(panel);
    select->setSelectMode(Ant::SelectMode::Multiple);
    select->setResponsiveTagCount(true);
    select->setPlaceholderText(QStringLiteral("Select one"));
    select->addItems({QStringLiteral("Apple"), QStringLiteral("Banana"),
                      QStringLiteral("Orange"), QStringLiteral("Watermelon")});
    select->setSelectedIndices({0, 1});
    select->setFixedWidth(300);
    auto* inputRow = new QHBoxLayout;
    inputRow->setSpacing(16);
    inputRow->addWidget(email, 1);
    inputRow->addWidget(select);
    column->addLayout(inputRow);
    column->addSpacing(16);

    auto* color = new AntColorPicker(panel);
    color->setShowText(true);
    color->setCurrentColor(QColor(QStringLiteral("#1677ff")));
    color->setFixedWidth(100);
    auto* date = new AntDatePicker(panel);
    date->setPlaceholderText(QStringLiteral("Select Date"));
    date->setAllowClear(true);
    auto* pickers = new QHBoxLayout;
    pickers->setSpacing(16);
    pickers->addWidget(color);
    pickers->addWidget(makeDropdown(panel));
    pickers->addWidget(date, 1);
    column->addLayout(pickers);
    column->addSpacing(32);

    auto* options = new QHBoxLayout;
    options->setContentsMargins(4, 0, 4, 0);
    options->setSpacing(0);
    auto* appleCheck = new AntCheckBox(QStringLiteral("Apple"), panel);
    appleCheck->setChecked(true);
    options->addWidget(appleCheck);
    options->addSpacing(8);
    options->addWidget(new AntCheckBox(QStringLiteral("Pear"), panel));
    options->addStretch();
    auto* appleRadio = new AntRadio(QStringLiteral("Apple"), panel);
    appleRadio->setChecked(true);
    options->addWidget(appleRadio);
    options->addSpacing(8);
    options->addWidget(new AntRadio(QStringLiteral("Pear"), panel));
    options->addStretch();
    auto* toggle = new AntSwitch(panel);
    toggle->setChecked(true);
    options->addWidget(toggle);
    options->addStretch();
    auto* progress = new AntProgress(panel);
    progress->setProgressType(Ant::ProgressType::Circle);
    progress->setShowInfo(false);
    progress->setCircleSize(20);
    progress->setStrokeWidth(3);
    progress->setPercent(25);
    options->addWidget(progress);
    column->addLayout(options);
}

void addStatus(QWidget* panel, QVBoxLayout* column)
{
    auto* steps = new AntSteps(panel);
    steps->addStep(QStringLiteral("Finished"));
    steps->addStep(QStringLiteral("In Process"), {}, {}, Ant::StepStatus::Error);
    steps->addStep(QStringLiteral("Waiting"));
    steps->setCurrentIndex(1);
    steps->setFixedHeight(32);
    column->addSpacing(32);
    column->addWidget(steps);
    column->addSpacing(28);

    auto* active = new AntProgress(panel);
    active->setStatus(Ant::ProgressStatus::Active);
    active->setPercent(50);
    active->setFixedHeight(22);
    column->addWidget(active);
    column->addSpacing(8);
    auto* exception = new AntProgress(panel);
    exception->setStatus(Ant::ProgressStatus::Exception);
    exception->setPercent(70);
    exception->setFixedHeight(22);
    column->addWidget(exception);
    column->addSpacing(20);

    auto* row = new QHBoxLayout;
    row->setSpacing(0);
    auto addBadge = [panel, row](Ant::BadgeStatus status, const QString& text) {
        if (row->count()) row->addStretch();
        auto* badge = new AntBadge(panel);
        badge->setStatus(status);
        badge->setText(text);
        badge->setFixedHeight(22);
        row->addWidget(badge);
    };
    addBadge(Ant::BadgeStatus::Success, QStringLiteral("Success"));
    addBadge(Ant::BadgeStatus::Error, QStringLiteral("Error"));
    addBadge(Ant::BadgeStatus::Default, QStringLiteral("Default"));
    addBadge(Ant::BadgeStatus::Processing, QStringLiteral("Processing"));
    addBadge(Ant::BadgeStatus::Warning, QStringLiteral("Warning"));
    column->addLayout(row);
}

AntCard* makeTags(QWidget* panel)
{
    auto* card = makeCard(panel, 6);
    card->setFixedHeight(34);
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    auto addTag = [card, row](const QString& title, const QString& icon, const QString& color) {
        auto* tag = new AntTag(title, card);
        tag->setVariant(Ant::TagVariant::Filled);
        tag->setColor(color);
        tag->setIconName(icon);
        row->addWidget(tag);
    };
    addTag(QStringLiteral("Twitter"), QStringLiteral("XOutlined"), QStringLiteral("#55acee"));
    addTag(QStringLiteral("Youtube"), QStringLiteral("YoutubeOutlined"), QStringLiteral("#cd201f"));
    addTag(QStringLiteral("Facebook"), QStringLiteral("FacebookOutlined"), QStringLiteral("#3b5999"));
    card->bodyLayout()->addLayout(row);
    return card;
}

void addFeedback(QWidget* panel, QVBoxLayout* column)
{
    auto* qrCard = makeCard(panel, 6);
    auto* qr = new AntQRCode(qrCard);
    qr->setErrorLevel(Ant::QRCodeErrorLevel::H);
    qr->setValue(QStringLiteral("https://ant.design/"));
    qr->setIcon(QIcon(QStringLiteral(":/website/logo.svg")));
    qr->setIconSize(32);
    qr->setQrSize(160);
    qrCard->bodyLayout()->addWidget(qr);
    qrCard->setFixedSize(172, 172);

    auto* arc = new AntSpin(panel);
    arc->setIndicatorIconName(QStringLiteral("LoadingOutlined"));
    auto* dots = new AntSpin(panel);
    arc->setFixedSize(20, 20);
    dots->setFixedSize(20, 20);
    auto* stars = new AntRate(panel);
    stars->setValue(3);
    stars->setFixedHeight(20);
    auto* rating = new QHBoxLayout;
    rating->setSpacing(0);
    rating->setContentsMargins(8, 0, 8, 0);
    rating->addStretch(1);
    rating->addWidget(arc);
    rating->addStretch(2);
    rating->addWidget(dots);
    rating->addStretch(2);
    rating->addWidget(stars);
    rating->addStretch(1);

    auto* tags = new QHBoxLayout;
    tags->setContentsMargins(8, 0, 8, 0);
    tags->addWidget(makeTags(panel));
    auto* confirm = new AntPopconfirm(panel);
    confirm->setTitle(QStringLiteral("Are you OK?"));
    confirm->setPlacement(Ant::Placement::TopRight);
    confirm->setOkText(QStringLiteral("确定"));
    confirm->setCancelText(QStringLiteral("取消"));
    confirm->setEmbedded(true);
    confirm->setFixedHeight(102);
    QObject::connect(confirm, &AntPopconfirm::confirmRequested, panel, [panel] {
        AntMessage::success(QStringLiteral("Confirmed"), panel, 1500);
    });
    QObject::connect(confirm, &AntPopconfirm::cancelRequested, panel, [panel] {
        AntMessage::info(QStringLiteral("Canceled"), panel, 1500);
    });
    auto* right = new QVBoxLayout;
    right->setSpacing(0);
    right->addLayout(rating);
    right->addSpacing(20);
    right->addLayout(tags);
    right->addWidget(confirm);

    auto* row = new QHBoxLayout;
    row->setSpacing(4); // The popconfirm includes its 8 px shadow on both sides.
    row->setContentsMargins(16, 0, 8, 0);
    row->addWidget(qrCard, 0, Qt::AlignTop);
    row->addLayout(right, 1);
    column->addSpacing(24);
    column->addLayout(row);
}

AntCard* makeSegments(QWidget* panel)
{
    auto* card = makeCard(panel, 8);
    card->setFixedHeight(88);
    auto* range = new AntSegmented(card);
    range->setBlock(true);
    QVector<AntSegmentedOption> periods;
    for (const auto& text : {QStringLiteral("1D"), QStringLiteral("7D"), QStringLiteral("1M"),
                             QStringLiteral("1Y"), QStringLiteral("All")})
        periods.append({text, text, {}, false, {}});
    range->setOptions(periods);
    auto* channel = new AntSegmented(card);
    channel->setBlock(true);
    channel->setOptions({
        {QStringLiteral("Chats"), QStringLiteral("Chats"), QStringLiteral("MessageOutlined"), false, {}},
        {QStringLiteral("Emails"), QStringLiteral("Emails"), QStringLiteral("MailOutlined"), false, {}}
    });
    card->bodyLayout()->addWidget(range);
    card->bodyLayout()->addWidget(channel);
    return card;
}
} // namespace

QWidget* createControlsPanel(QWidget* parent)
{
    auto* panel = new AntWidget(parent);
    auto* column = new QVBoxLayout(panel);
    column->setContentsMargins(0, 16, 0, 16);
    column->setSpacing(0);
    auto* top = new QVBoxLayout;
    top->setContentsMargins(16, 0, 16, 0);
    top->setSpacing(0);
    addDataEntry(panel, top);
    addStatus(panel, top);
    column->addLayout(top);
    addFeedback(panel, column);
    column->addSpacing(20);
    auto* bottom = new QHBoxLayout;
    bottom->setContentsMargins(16, 0, 16, 0);
    bottom->addWidget(makeSegments(panel));
    column->addLayout(bottom);
    return panel;
}
