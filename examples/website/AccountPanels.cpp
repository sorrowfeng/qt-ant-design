#include "Website.h"

#include "widgets/AntAvatar.h"
#include "widgets/AntButton.h"
#include "widgets/AntCard.h"
#include "widgets/AntDivider.h"
#include "widgets/AntInput.h"
#include "widgets/AntMessage.h"
#include "widgets/AntModal.h"
#include "widgets/AntNotification.h"
#include "widgets/AntTypography.h"
#include "widgets/AntWidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

namespace
{
QVBoxLayout* accountColumn(QWidget* panel)
{
    auto* column = new QVBoxLayout(panel);
    column->setContentsMargins(16, 16, 16, 16);
    column->setSpacing(0);
    return column;
}

AntTypography* heading(const QString& text, QWidget* parent,
                       Ant::TypographyTitleLevel level = Ant::TypographyTitleLevel::H5)
{
    auto* title = new AntTypography(text, parent);
    title->setTitle(true);
    title->setTitleLevel(level);
    title->setAlignment(Qt::AlignCenter);
    title->setFixedHeight(level == Ant::TypographyTitleLevel::H5 ? 24 : 28);
    return title;
}

AntTypography* secondary(const QString& text, QWidget* parent)
{
    auto* label = new AntTypography(text, parent);
    label->setType(Ant::TypographyType::Secondary);
    label->setAlignment(Qt::AlignCenter);
    label->setFixedHeight(22);
    return label;
}

AntCard* makePanel(QWidget* parent)
{
    auto* card = new AntCard(parent);
    card->setVariant(Ant::Variant::Borderless);
    card->setBodyPadding(24);
    card->setElevated(true);
    card->bodyLayout()->setSpacing(0);
    return card;
}

AntAvatar* logo(QWidget* parent, int size)
{
    auto* avatar = new AntAvatar(parent);
    avatar->setCustomSize(size);
    avatar->setShape(Ant::AvatarShape::Square);
    avatar->setImagePath(QStringLiteral(":/website/logo.svg"));
    avatar->setAccessibleName(QStringLiteral("Ant Design"));
    return avatar;
}

void addVerification(QWidget* panel, QVBoxLayout* column)
{
    auto* contributors = new AntAvatarGroup(panel);
    for (int i = 1; i <= 6; ++i)
    {
        auto* avatar = new AntAvatar(contributors);
        avatar->setCustomSize(46);
        avatar->setImagePath(QStringLiteral(":/website/avatar%1.png").arg(i));
        avatar->setAccessibleName(QStringLiteral("Ant Design contributor %1").arg(i));
        contributors->addAvatar(avatar);
    }
    auto* extra = new AntAvatar(QStringLiteral("+5"), contributors);
    extra->setCustomSize(46);
    extra->setBackgroundColor(Qt::white);
    extra->setTextColor(QColor(QStringLiteral("#666666")));
    contributors->addAvatar(extra);
    column->addWidget(contributors, 0, Qt::AlignHCenter);
    column->addSpacing(16);
    column->addWidget(heading(QStringLiteral("Verify account"), panel));
    column->addSpacing(8);
    column->addWidget(secondary(QStringLiteral("We've sent a code to a****@gmail.com"), panel));
    column->addSpacing(16);
    auto* otp = new AntInputOTP(panel);
    otp->setSize(Ant::Size::Large);
    otp->setVariant(Ant::Variant::Filled);
    otp->setText(QStringLiteral("4320"));
    column->addWidget(otp, 0, Qt::AlignHCenter);
    column->addSpacing(16);
    auto* row = new QHBoxLayout;
    row->setSpacing(4);
    row->addStretch();
    row->addWidget(secondary(QStringLiteral("Didn't receive a code?"), panel));
    auto* resend = new AntTypography(QStringLiteral("Resend"), panel);
    resend->setType(Ant::TypographyType::Link);
    resend->setFixedHeight(22);
    row->addWidget(resend);
    row->addStretch();
    column->addLayout(row);

    QObject::connect(resend, &AntTypography::linkActivated, otp, [otp] {
        otp->clear();
        otp->setFocus();
    });
    QObject::connect(otp, &AntInputOTP::completed, panel, [panel] {
        AntMessage::success(QStringLiteral("Code entered"), panel->window());
    });
}

void addButtonRow(QWidget* panel, QVBoxLayout* column, AntButton* first, AntButton* second)
{
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    row->addStretch();
    row->addWidget(first);
    row->addWidget(second);
    row->addStretch();
    column->addLayout(row);
    for (auto* button : {first, second})
        QObject::connect(button, &AntButton::clicked, panel, [button] {
            AntMessage::info(button->text(), button->window(), 1200);
        });
}

AntCard* createProfile(QWidget* parent)
{
    auto* card = makePanel(parent);
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    row->addWidget(logo(card, 60), 0, Qt::AlignTop);
    auto* info = new QVBoxLayout;
    info->setSpacing(0);
    auto* title = heading(QStringLiteral("Ant Design"), card);
    title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    info->addWidget(title);
    auto* handle = secondary(QStringLiteral("@ant-design"), card);
    handle->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    handle->setPixelSize(13);
    info->addWidget(handle);
    info->addSpacing(8);
    auto* description = new AntTypography(QStringLiteral("Building the future of UI for web & mobile."), card);
    description->setWordWrap(true);
    description->setMinimumHeight(22);
    info->addWidget(description);
    info->addSpacing(8);
    row->addLayout(info, 1);
    card->bodyLayout()->addLayout(row);
    return card;
}
} // namespace

QWidget* createAccountCenter(QWidget* parent)
{
    auto* panel = new AntWidget(parent);
    auto* column = accountColumn(panel);
    addVerification(panel, column);
    column->addSpacing(24);

    auto* primary = new AntButton(QStringLiteral("Primary button"), panel);
    primary->setButtonType(Ant::ButtonType::Primary);
    auto* danger = new AntButton(QStringLiteral("Danger button"), panel);
    danger->setDanger(true);
    addButtonRow(panel, column, primary, danger);
    column->addSpacing(24);
    auto* outlined = new AntButton(QStringLiteral("Outlined button"), panel);
    outlined->setButtonType(Ant::ButtonType::Dashed);
    outlined->setButtonShape(Ant::ButtonShape::Round);
    auto* round = new AntButton(QStringLiteral("Round button"), panel);
    round->setButtonShape(Ant::ButtonShape::Round);
    round->setDanger(true);
    addButtonRow(panel, column, outlined, round);
    column->addSpacing(24);

    column->addWidget(createProfile(panel));
    column->addSpacing(24);
    auto* notice = new AntNotification(AntNotification::DisplayMode::Embedded, panel);
    notice->setTitle(QStringLiteral("Ant Design"));
    notice->setDescription(QStringLiteral("An enterprise-class design system for building modern, "
                                          "intelligent, and delightful user experiences."));
    notice->setNotificationType(Ant::MessageType::Success);
    column->addWidget(notice);
    column->addStretch();
    QObject::connect(primary, &AntButton::clicked, notice, &QWidget::show);
    return panel;
}

QWidget* createAccountRight(QWidget* parent)
{
    auto* panel = new AntWidget(parent);
    auto* column = accountColumn(panel);
    auto* card = makePanel(panel);
    auto* signup = card->bodyLayout();
    signup->addSpacing(13);
    signup->addWidget(logo(card, 40), 0, Qt::AlignHCenter);
    signup->addSpacing(21);
    signup->addWidget(heading(QStringLiteral("Create an account"), card, Ant::TypographyTitleLevel::H4));
    signup->addSpacing(10);
    auto* description = secondary(QStringLiteral("Start your free 7-day trial. No credit card required."), card);
    description->setWordWrap(true);
    description->setFixedHeight(44);
    signup->addWidget(description);
    signup->addSpacing(24);

    auto* start = new AntButton(QStringLiteral("Get Started"), card);
    start->setButtonType(Ant::ButtonType::Primary);
    start->setBlock(true);
    start->setSize(Ant::Size::Large);
    signup->addWidget(start);
    signup->addSpacing(32);
    auto* divider = new AntDivider(QStringLiteral("OR"), card);
    divider->setPlain(true);
    divider->setSize(Ant::Size::Small);
    divider->setFixedHeight(19);
    signup->addWidget(divider);
    for (const QString& provider : {QStringLiteral("Google"), QStringLiteral("Apple")})
    {
        const bool google = provider == QStringLiteral("Google");
        signup->addSpacing(google ? 16 : 8);
        auto* button = new AntButton(QStringLiteral("Continue with %1").arg(provider), card);
        button->setButtonIconName(google ? QStringLiteral("GoogleOutlined") : QStringLiteral("AppleFilled"));
        button->setBlock(true);
        button->setSize(Ant::Size::Large);
        signup->addWidget(button);
        QObject::connect(button, &AntButton::clicked, panel, [panel, provider] {
            AntMessage::info(QStringLiteral("%1 sign-in demo").arg(provider), panel->window());
        });
    }
    signup->addSpacing(8);
    column->addWidget(card);
    column->addSpacing(24);

    auto* modal = new AntModal(AntModal::DisplayMode::Embedded, panel);
    modal->setTitle(QStringLiteral("Ant Design"));
    modal->setCancelText(QStringLiteral("取消"));
    modal->setOkText(QStringLiteral("确定"));
    auto* body = new AntTypography(QStringLiteral("Ant Design use CSS-in-JS technology to provide dynamic & mix theme ability."), modal);
    body->setWordWrap(true);
    body->setMinimumHeight(44);
    modal->setContentWidget(body);
    column->addWidget(modal);
    column->addStretch();
    QObject::connect(start, &AntButton::clicked, modal, [modal] {
        modal->setOpen(true);
        modal->setFocus();
    });
    return panel;
}
