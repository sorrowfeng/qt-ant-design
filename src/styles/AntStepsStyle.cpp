#include "AntStepsStyle.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconPainter.h"
#include "styles/AntIconSvgRenderer.h"
#include "widgets/AntSteps.h"

AntStepsStyle::AntStepsStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntStepsStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntSteps>(widget);
}

void AntStepsStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntSteps>(widget);
    AntStyleBase::unpolish(widget);
}

void AntStepsStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntSteps*>(widget))
    {
        drawSteps(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntStepsStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntStepsStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* steps = qobject_cast<AntSteps*>(widget);
    if (!steps)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(steps);
    option.rect = steps->rect();
    QPainter painter(steps);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, steps);

    return true;
}

void AntStepsStyle::drawSteps(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* steps = qobject_cast<const AntSteps*>(widget);
    if (!steps || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto m = steps->metrics();
    const auto layouts = steps->layoutItems();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    for (int i = 0; i < layouts.size(); ++i)
    {
        const auto& layout = layouts.at(i);
        const QRect itemRect = layout.itemRect;
        const QRect circle = layout.iconRect;
        const QRect textArea = layout.textRect;
        const Ant::StepStatus status = steps->effectiveStatus(i);
        const QColor color = steps->statusColor(status);
        const AntStepItem step = steps->stepAt(i);
        const bool disabled = step.disabled;
        const QFont titleFontForItem = AntStyleBase::withPixelSize(painter->font(), m.titleFontSize, QFont::Normal);
        const QFont descFontForItem = AntStyleBase::withPixelSize(painter->font(), m.descFontSize, QFont::Normal);

        // Tail line（navigation 类型省略连接线）
        if (i < layouts.size() - 1 && steps->stepType() != Ant::StepType::Navigation)
        {
            if (steps->direction() == Ant::Orientation::Horizontal)
            {
                const qreal y = circle.top() + circle.height() / 2.0 + 0.5;
                int headerWidth = QFontMetrics(titleFontForItem).horizontalAdvance(step.title);
                if (!step.subTitle.isEmpty())
                {
                    headerWidth += token.marginXS + QFontMetrics(descFontForItem).horizontalAdvance(step.subTitle);
                }
                const int x1 = textArea.left() + headerWidth + token.margin;
                const int x2 = itemRect.right() + 1 - token.margin;
                const QColor line = steps->effectiveStatus(i + 1) == Ant::StepStatus::Error ? token.colorError
                    : i < steps->currentIndex() ? token.colorPrimary : token.colorTextDisabled;
                painter->setPen(QPen(line, m.tailThickness, Qt::SolidLine, Qt::FlatCap));
                if (x2 > x1)
                {
                    painter->drawLine(QPointF(x1, y), QPointF(x2, y));
                }
            }
            else
            {
                const int x = circle.center().x();
                const int y1 = circle.bottom() + 8;
                const int y2 = layouts.at(i + 1).itemRect.top() + 8;
                painter->setPen(QPen(i < steps->currentIndex() ? token.colorPrimary : token.colorSplit,
                                    m.tailThickness, Qt::SolidLine, Qt::RoundCap));
                painter->drawLine(QPoint(x, y1), QPoint(x, y2));
            }
        }

        // Circle fill/border（dot 类型用实心小圆点，跳过内部数字/图标）
        if (steps->stepType() == Ant::StepType::Dot)
        {
            QColor dotColor = color;
            if (status == Ant::StepStatus::Wait)
            {
                dotColor = disabled ? token.colorBorderDisabled : token.colorBorder;
            }
            else if (status == Ant::StepStatus::Finish)
            {
                dotColor = token.colorPrimary;
            }
            painter->setPen(Qt::NoPen);
            painter->setBrush(dotColor);
            painter->drawEllipse(circle);
        }
        else
        {
            QColor fill = Qt::transparent;
            QColor numberColor = color;
            if (status == Ant::StepStatus::Process)
            {
                fill = color;
                numberColor = token.colorTextLightSolid;
            }
            else if (status == Ant::StepStatus::Finish)
            {
                fill = token.colorPrimaryBg;
            }
            else if (status == Ant::StepStatus::Error)
            {
                fill = token.colorError;
                numberColor = token.colorTextLightSolid;
            }
            else
            {
                fill = token.colorFillTertiary;
                numberColor = disabled ? token.colorTextDisabled : token.colorTextSecondary;
            }

            painter->setPen(Qt::NoPen);
            painter->setBrush(fill);
            painter->drawEllipse(circle);

            // Icon / number
            if (status == Ant::StepStatus::Finish || status == Ant::StepStatus::Error)
            {
                const Ant::IconType iconType = status == Ant::StepStatus::Error ? Ant::IconType::Close : Ant::IconType::Check;
                const QColor iconColor = status == Ant::StepStatus::Finish ? token.colorPrimary : token.colorTextLightSolid;
                const auto name = status == Ant::StepStatus::Error ? QStringLiteral("CloseOutlined")
                                                                   : QStringLiteral("CheckOutlined");
                const QRectF icon = QRectF(circle).adjusted(9, 9, -9, -9);
                if (!AntIconSvgRenderer::drawIcon(*painter, name, icon, iconColor))
                    AntIconPainter::drawIcon(*painter, iconType, icon, iconColor);
            }
            else
            {
                const QFont iconFont = AntStyleBase::withPixelSize(painter->font(), token.fontSize, QFont::Normal);
                painter->setFont(iconFont);
                painter->setPen(numberColor);
                painter->drawText(circle, Qt::AlignCenter, steps->iconText(status, i));
            }
        }

        // Title
        painter->setFont(titleFontForItem);
        painter->setPen(disabled ? token.colorTextDisabled : (status == Ant::StepStatus::Error ? token.colorError : (status == Ant::StepStatus::Wait ? token.colorTextTertiary : token.colorText)));
        QRect titleRect = textArea;
        if (steps->direction() == Ant::Orientation::Horizontal)
        {
            if (steps->labelPlacement() == Ant::StepLabelPlacement::Vertical)
            {
                // 文字在图标下方，水平居中
                titleRect.setTop(circle.bottom() + m.titleGap);
                titleRect.setHeight(m.titleFontSize + 6);
                painter->drawText(titleRect, Qt::AlignHCenter | Qt::AlignTop, step.title);
            }
            else
            {
                titleRect.setTop(circle.top());
                titleRect.setHeight(m.iconSize);
                painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, step.title);
            }
        }
        else
        {
            titleRect.setHeight(m.titleFontSize + 8);
            painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignTop, step.title);
        }

        // Sub-title
        if (!step.subTitle.isEmpty())
        {
            painter->setFont(descFontForItem);
            painter->setPen(token.colorTextTertiary);
            if (steps->direction() == Ant::Orientation::Horizontal)
            {
                if (steps->labelPlacement() == Ant::StepLabelPlacement::Vertical)
                {
                    QRect subRect = titleRect;
                    subRect.moveTop(titleRect.bottom() + 2);
                    subRect.setHeight(m.descFontSize + 6);
                    painter->drawText(subRect, Qt::AlignHCenter | Qt::AlignTop, step.subTitle);
                }
                else
                {
                    const int titleWidth = QFontMetrics(titleFontForItem).horizontalAdvance(step.title);
                    QRect subRect(titleRect.left() + titleWidth + token.marginXS,
                                  titleRect.top(),
                                  qMax(0, titleRect.width() - titleWidth - token.marginXS),
                                  titleRect.height());
                    painter->drawText(subRect, Qt::AlignLeft | Qt::AlignVCenter, step.subTitle);
                }
            }
            else
            {
                QRect subRect = titleRect;
                subRect.moveTop(titleRect.bottom() + 2);
                subRect.setHeight(m.descFontSize + 6);
                painter->drawText(subRect, Qt::AlignLeft | Qt::AlignTop, step.subTitle);
            }
        }

        // Description
        if (!step.description.isEmpty())
        {
            painter->setFont(descFontForItem);
            painter->setPen(disabled ? token.colorTextDisabled : (status == Ant::StepStatus::Process ? token.colorText : token.colorTextTertiary));
            QRect descRect = textArea;
            if (steps->direction() == Ant::Orientation::Horizontal)
            {
                if (steps->labelPlacement() == Ant::StepLabelPlacement::Vertical)
                {
                    descRect.setTop(titleRect.bottom() + (step.subTitle.isEmpty() ? 6 : 22));
                }
                else
                {
                    descRect.setTop(titleRect.bottom() + 1);
                }
            }
            else
            {
                descRect.setTop(titleRect.bottom() + (step.subTitle.isEmpty() ? 6 : 22));
            }
            if (steps->labelPlacement() == Ant::StepLabelPlacement::Vertical &&
                steps->direction() == Ant::Orientation::Horizontal)
            {
                painter->drawText(descRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, step.description);
            }
            else
            {
                painter->drawText(descRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, step.description);
            }
        }
    }

    painter->restore();
}
