#include "AntSelectStyle.h"

#include <QtMath>
#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include <utility>

#include "core/AntSpinner.h"
#include "styles/AntFieldStyle_p.h"
#include "AntIconPainter.h"
#include "AntIconSvgRenderer.h"
#include "widgets/AntSelect.h"

namespace
{
void drawIcon(QPainter* painter, Ant::IconType type, const QRectF& rect, const QColor& color)
{
    const int size = qCeil(rect.width() * painter->device()->devicePixelRatioF());
    const QPixmap pixmap = AntIcon::renderPixmap(AntIcon::iconNameForType(type), size, color);
    if (pixmap.isNull())
    {
        AntIconPainter::drawIcon(*painter, type, rect, color);
        return;
    }
    painter->drawPixmap(rect, pixmap, pixmap.rect());
}
}

AntSelectStyle::AntSelectStyle(QStyle* style)
    : AntStyleBase(style)
{
}

void AntSelectStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntSelect>(widget);
}

void AntSelectStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntSelect>(widget);
    AntStyleBase::unpolish(widget);
}

void AntSelectStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntSelect*>(widget))
    {
        drawSelect(option, painter, widget);
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

bool AntSelectStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* select = qobject_cast<AntSelect*>(widget);
    if (!select)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(select);
    option.rect = select->rect();
    if (select->isHoveredState())
    {
        option.state |= QStyle::State_MouseOver;
    }
    if (select->isPressedState())
    {
        option.state |= QStyle::State_Sunken;
    }
    if (select->isOpen())
    {
        option.state |= QStyle::State_On;
    }

    QPainter painter(select);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, select);

    return false;
}

void AntSelectStyle::drawSelect(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* select = qobject_cast<const AntSelect*>(widget);
    if (!select || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const AntSelect::Metrics metrics = select->metrics();
    const QRectF control = select->controlRect();
    const QRectF clearRect = select->clearButtonRect(metrics);
    const bool disabled = !option->state.testFlag(QStyle::State_Enabled);
    const bool focused = option->state.testFlag(QStyle::State_HasFocus) || select->isOpen();
    const QColor borderColor = AntFieldStyle::animated(select->m_frameTransition, select->borderColor(),
        [&](bool hover, bool focus) {
            return AntFieldStyle::borderColor(select->status(), !disabled, hover, focus);
        });
    const QColor backgroundColor = AntFieldStyle::animated(select->m_frameTransition, select->backgroundColor(),
        [&](bool hover, bool focus) {
            return AntFieldStyle::backgroundColor(select->variant(), select->status(), !disabled, hover, focus);
        });
    const bool multiMode = select->selectMode() != Ant::SelectMode::Single;

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    const auto variant = select->variant();
    if (variant == Ant::Variant::Underlined)
    {
        painter->fillRect(control, backgroundColor);
        painter->fillRect(QRectF(control.left(), control.bottom() - token.lineWidth,
                                 control.width(), token.lineWidth), borderColor);
    }
    else
    {
        const bool outlined = variant == Ant::Variant::Outlined || (focused && !disabled)
            || (variant == Ant::Variant::Filled && disabled);
        const QPen pen = outlined ? QPen(borderColor, token.lineWidth) : QPen(Qt::NoPen);
        AntStyleBase::drawCrispRoundedRect(painter, control.toRect(), pen, backgroundColor,
                                           metrics.radius, metrics.radius);
    }

    painter->setFont(AntStyleBase::withPixelSize(select->font(), metrics.fontSize));
    if (!select->prefixIconName().isEmpty())
    {
        const qreal side = metrics.fontSize;
        AntIconSvgRenderer::drawIcon(*painter, select->prefixIconName(),
            QRectF(control.left() + metrics.paddingX, control.center().y() - side / 2, side, side),
            disabled ? token.colorTextDisabled : token.colorText);
    }
    if (multiMode && !select->m_selectedIndices.isEmpty())
    {
        QList<AntSelect::TagLayout> tags;
        select->layoutTags(select->width(), &tags);
        const int pad = token.paddingXS + token.lineWidth;
        for (const auto& tag : std::as_const(tags))
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(token.colorFillSecondary);
            painter->drawRoundedRect(tag.rect, token.borderRadiusSM, token.borderRadiusSM);
            painter->setPen(disabled ? token.colorTextDisabled : token.colorText);
            painter->drawText(tag.rect.adjusted(pad, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, tag.label);
            if (!tag.closeRect.isEmpty())
                drawIcon(painter, Ant::IconType::Close, tag.closeRect, token.colorTextTertiary);
        }
    }
    else if (!select->isSearching())
    {
        const bool hasValue = !multiMode && select->currentIndex() >= 0;
        const QString text = hasValue ? select->currentText() : select->placeholderText();
        const bool dim = !hasValue || select->isOpen();
        painter->setPen(disabled || dim ? AntFieldStyle::mutedText() : token.colorText);
        const QRectF textRect = control.adjusted(metrics.paddingX + select->prefixWidth(), 0,
                                                 -(metrics.arrowWidth + metrics.paddingX), 0);
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft,
                          painter->fontMetrics().elidedText(text, Qt::ElideRight, qFloor(textRect.width())));
    }

    if (select->isLoading())
    {
        const QColor spinnerColor = disabled ? token.colorTextDisabled : token.colorTextTertiary;
        AntSpinner::drawArc(painter, clearRect, spinnerColor,
                            select->loadingAngle());
    }
    else if (select->canClear())
    {
        const QPointF center = clearRect.center();
        painter->setPen(Qt::NoPen);
        painter->setBrush(token.colorTextTertiary);
        painter->drawEllipse(center, 5, 5);
        painter->setPen(QPen(token.colorBgContainer, 1.3, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(center + QPointF(-2.2, -2.2), center + QPointF(2.2, 2.2));
        painter->drawLine(center + QPointF(2.2, -2.2), center + QPointF(-2.2, 2.2));
    }
    else
    {
        painter->save();
        painter->translate(clearRect.center());
        painter->rotate(select->arrowRotation());
        painter->translate(-clearRect.center());
        drawIcon(painter, select->isEditable() && select->isOpen()
                     ? Ant::IconType::Search : Ant::IconType::Down, clearRect,
                 AntPalette::mix(disabled ? token.colorBgContainerDisabled : token.colorBgContainer,
                                 antTheme->isDarkMode() ? Qt::white : Qt::black, 0.25));
        painter->restore();
    }

    painter->restore();
}
