#include "AntTreeStyle.h"

#include <algorithm>

#include <QEvent>
#include <QPainter>
#include <QStyleOption>
#include <QtMath>

#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntTree.h"

namespace
{
constexpr int RowHeight = 28;
constexpr int IndentWidth = 24;
constexpr int CheckboxSize = 16;
constexpr int IconSize = 16;
constexpr int ArrowZoneWidth = 24;
constexpr int CheckboxZoneWidth = 24;
} // namespace

AntTreeStyle::AntTreeStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTree>();
}

void AntTreeStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntTree>(widget);
}

void AntTreeStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTree>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTreeStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTree*>(widget))
    {
        drawTree(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

bool AntTreeStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* tree = qobject_cast<AntTree*>(widget);
    if (!tree)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(tree);
    option.rect = tree->rect();
    QPainter painter(tree);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, tree);

    return true;
}

void AntTreeStyle::drawTree(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* tree = qobject_cast<const AntTree*>(widget);
    if (!tree || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    // Background
    painter->fillRect(option->rect, token.colorBgContainer);

    const QVector<FlatNode> flat = tree->flattenVisible();
    const int scrollY = tree->m_scrollY;
    const int hoveredRow = tree->m_hoveredRow;
    const QStringList selectedKeys = tree->m_selectedKeys;
    const int viewWidth = option->rect.width();

    // Determine visible row range
    const int firstVisibleRow = scrollY / RowHeight;
    const int lastVisibleRow = std::min(firstVisibleRow + (option->rect.height() / RowHeight) + 1,
                                        static_cast<int>(flat.size()) - 1);

    for (int i = firstVisibleRow; i <= lastVisibleRow && i < flat.size(); ++i)
    {
        const FlatNode& fn = flat.at(i);
        const AntTreeNode* node = fn.node;
        if (!node)
        {
            continue;
        }

        const int y = i * RowHeight - scrollY;
        const int indent = fn.depth * IndentWidth;
        const bool isHovered = i == hoveredRow || (hoveredRow < 0 && tree->focusPolicy() == Qt::NoFocus
                                && !tree->m_currentKey.isEmpty() && tree->m_currentKey == node->key);
        const bool isSelected = selectedKeys.contains(node->key);

        const int contentH = RowHeight - token.paddingXXS;
        const int labelX = indent + ArrowZoneWidth +
                           (tree->isCheckable() && node->checkable ? CheckboxZoneWidth : token.paddingXXS);
        const int iconSpace = tree->isShowIcon() && !node->icon.isNull() ? IconSize + token.paddingXXS : 0;
        const QFont textFont = AntStyleBase::withPixelSize(tree->font(), token.fontSize,
                                                           node->highlighted ? QFont::DemiBold : QFont::Normal);
        painter->setFont(textFont);
        const int labelW = painter->fontMetrics().horizontalAdvance(node->title) + 2 * token.paddingXS + iconSpace;
        const int available = qMax(0, viewWidth - labelX);
        const bool block = tree->isBlockNode();
        const QRect label(labelX, y, block ? available : qMin(available, labelW), contentH);
        const bool focus = tree->hasFocus() && tree->m_currentKey == node->key;
        if (isSelected || (isHovered && !node->disabled) || focus)
        {
            const QColor bg = isSelected ? token.colorPrimaryBg :
                              isHovered ? token.colorFillTertiary : QColor(Qt::transparent);
            const QPen pen = focus ? QPen(token.colorPrimary, token.lineWidth) : QPen(Qt::NoPen);
            drawCrispRoundedRect(painter, label, pen, bg, token.borderRadius, token.borderRadius);
        }

        // Connecting lines (showLine mode)
        if (tree->isShowLine() && fn.depth > 0)
        {
            painter->setPen(QPen(token.colorBorderSecondary, 1, Qt::DashLine));
            const int lineX = indent - IndentWidth / 2;
            // Vertical line from parent level
            if (fn.isLastChild)
            {
                painter->drawLine(lineX, y, lineX, y + RowHeight / 2);
            }
            else
            {
                painter->drawLine(lineX, y, lineX, y + RowHeight);
            }
            // Horizontal connector
            painter->drawLine(lineX, y + RowHeight / 2, indent, y + RowHeight / 2);
        }

        int x = indent;

        // Expand arrow
        if (!node->isLeaf && !node->children.isEmpty())
        {
            painter->save();
            painter->translate(x + ArrowZoneWidth / 2, y + contentH / 2);
            if (!node->expanded)
                painter->rotate(-90);
            painter->setPen(Qt::NoPen);
            painter->setBrush(node->disabled ? token.colorTextDisabled : token.colorText);
            painter->drawPolygon(QPolygon() << QPoint(-4, -2) << QPoint(4, -2) << QPoint(0, 3));
            painter->restore();
        }
        x += ArrowZoneWidth;

        // Checkbox
        if (tree->isCheckable() && node->checkable)
        {
            const QRect cbRect(x + (CheckboxZoneWidth - CheckboxSize) / 2,
                               y + (contentH - CheckboxSize) / 2, CheckboxSize, CheckboxSize);
            const bool checked = node->checked && !node->halfChecked;
            const QColor fill = node->disabled ? token.colorBgContainerDisabled :
                                checked ? token.colorPrimary : token.colorBgContainer;
            drawCrispRoundedRect(painter, cbRect,
                                 checked && !node->disabled ? QPen(Qt::NoPen) : QPen(token.colorBorder, token.lineWidth),
                                 fill, token.borderRadiusSM, token.borderRadiusSM);
            if (checked)
            {
                painter->setPen(QPen(node->disabled ? token.colorTextDisabled : token.colorTextLightSolid,
                                     1.8, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
                painter->drawPolyline(QPolygon() << cbRect.topLeft() + QPoint(4, 8)
                                               << cbRect.topLeft() + QPoint(7, 11)
                                               << cbRect.topLeft() + QPoint(12, 5));
            }
            else if (node->halfChecked)
                painter->fillRect(cbRect.adjusted(4, 4, -4, -4), token.colorPrimary);
        }

        x = labelX + token.paddingXS;
        if (iconSpace)
        {
            const QRect iconRect(x, y + (contentH - IconSize) / 2, IconSize, IconSize);
            node->icon.paint(painter, iconRect, Qt::AlignCenter, node->disabled ? QIcon::Disabled : QIcon::Normal);
            x += iconSpace;
        }
        painter->setPen(node->disabled ? token.colorTextDisabled
                                       : node->highlighted ? token.colorPrimary : token.colorText);
        const QRect textRect(x, y, qMax(0, viewWidth - x), contentH);
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                          painter->fontMetrics().elidedText(node->title, Qt::ElideRight, textRect.width()));
    }

    painter->restore();
}
