#include "AntProgressStyle.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntIconPainter.h"
#include "styles/AntIconSvgRenderer.h"
#include "styles/AntPalette.h"
#include "widgets/AntProgress.h"

namespace
{
void drawStatusIcon(QPainter* painter, const QRectF& rect, Ant::ProgressStatus status, const QColor& color)
{
    const auto name = status == Ant::ProgressStatus::Exception ? QStringLiteral("CloseCircleFilled")
                                                              : QStringLiteral("CheckCircleFilled");
    if (AntIconSvgRenderer::drawIcon(*painter, name, rect, color))
        return;
    const Ant::IconType iconType = status == Ant::ProgressStatus::Exception
        ? Ant::IconType::CloseCircle
        : Ant::IconType::CheckCircle;
    AntIconPainter::drawIcon(*painter,
                             iconType,
                             rect,
                             color,
                             Ant::IconTheme::Filled,
                             antTheme->tokens().colorTextLightSolid);
}
} // namespace

AntProgressStyle::AntProgressStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntProgressStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntProgress>(widget);
}

void AntProgressStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntProgress>(widget);
    AntStyleBase::unpolish(widget);
}

void AntProgressStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntProgress*>(widget))
    {
        drawProgress(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntProgressStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntProgressStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* progress = qobject_cast<AntProgress*>(widget);
    if (!progress)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(progress);
    option.rect = progress->rect();
    QPainter painter(progress);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, progress);

    return true;
}

void AntProgressStyle::drawProgress(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* progress = qobject_cast<const AntProgress*>(widget);
    if (!progress || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto& layout = progress->progressLayout();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    if (layout.progressType == Ant::ProgressType::Line)
    {
        const qreal radius = layout.strokeWidth / 2.0;
        AntStyleBase::drawCrispRoundedRect(painter, layout.lineBarRect.toRect(),
            Qt::NoPen, layout.railColor, radius, radius);

        AntStyleBase::drawCrispRoundedRect(painter, layout.lineFilledRect.toRect(),
            Qt::NoPen, layout.progressColor, radius, radius);

        if (layout.status == Ant::ProgressStatus::Active && layout.percent > 0 && layout.percent < 100)
        {
            const qreal t = progress->m_activeOffset / 60.0;
            QRectF shine = layout.lineFilledRect;
            shine.setWidth(shine.width() * (1.0 - (1.0 - t) * (1.0 - t)));
            AntStyleBase::drawCrispRoundedRect(painter, shine.toRect(),
                Qt::NoPen, AntPalette::alpha(Qt::white, 0.3 * (1.0 - t)), radius, radius);
        }

        if (layout.showInfo)
        {
            if (layout.hasStatusIcon)
            {
                drawStatusIcon(painter, layout.lineStatusIconRect, layout.status, layout.infoColor);
            }
            else
            {
                const QFont f = AntStyleBase::withPixelSize(painter->font(), token.fontSize, QFont::Normal);
                painter->setFont(f);
                painter->setPen(layout.infoColor);
                painter->drawText(layout.lineInfoRect, Qt::AlignCenter, layout.infoText);
            }
        }
    }
    else
    {
        painter->setPen(QPen(layout.railColor, layout.circleLineWidth, Qt::SolidLine, Qt::RoundCap));
        painter->drawArc(layout.circleArcRect, layout.circleStartAngle, layout.circleFullSpan);
        painter->setPen(QPen(layout.progressColor, layout.circleLineWidth, Qt::SolidLine, Qt::RoundCap));
        painter->drawArc(layout.circleArcRect, layout.circleStartAngle, layout.circleProgressSpan);

        if (layout.showInfo)
        {
            if (layout.hasStatusIcon)
            {
                drawStatusIcon(painter, layout.circleStatusIconRect, layout.status, layout.infoColor);
            }
            else
            {
                const QFont f = AntStyleBase::withPixelSize(painter->font(), layout.circleInfoFontSize, QFont::Normal);
                painter->setFont(f);
                painter->setPen(token.colorText);
                painter->drawText(option->rect, Qt::AlignCenter, layout.infoText);
            }
        }
    }

    painter->restore();
}
