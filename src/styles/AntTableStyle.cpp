#include "AntTableStyle.h"

#include <QEvent>
#include <QtMath>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include "core/AntLocale.h"
#include "core/AntStyleBase.h"
#include "styles/AntIconPainter.h"
#include "styles/AntPalette.h"
#include "widgets/AntTable.h"

AntTableStyle::AntTableStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntTable>();
}

void AntTableStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntTable>(widget);
}

void AntTableStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntTable>(widget);
    AntStyleBase::unpolish(widget);
}

void AntTableStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntTable*>(widget))
    {
        drawTable(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntTableStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntTableStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* table = qobject_cast<AntTable*>(widget);
    if (!table)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(table);
    option.rect = table->rect();
    QPainter painter(table);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, table);

    return true;
}

namespace
{
void drawCheckbox(QPainter* painter, const QRect& rect, bool checked, bool partial,
                  const QColor& borderColor, const QColor& fillColor, const QColor& checkColor)
{
    painter->save();
    const int r = antTheme->tokens().borderRadiusSM;

    if (checked)
    {
        AntStyleBase::drawCrispRoundedRect(painter, rect, Qt::NoPen, fillColor, r, r);
    }
    else
    {
        AntStyleBase::drawCrispRoundedRect(painter, rect, QPen(borderColor, 1), Qt::NoBrush, r, r);
    }

    if (checked)
    {
        painter->setPen(QPen(checkColor, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const int cx = rect.center().x();
        const int cy = rect.center().y();
        painter->drawLine(QPoint(cx - 4, cy), QPoint(cx - 1, cy + 3));
        painter->drawLine(QPoint(cx - 1, cy + 3), QPoint(cx + 4, cy - 3));
    }
    else if (partial)
    {
        painter->fillRect(rect.adjusted(4, 4, -4, -4), fillColor);
    }

    painter->restore();
}

void drawRadio(QPainter* painter, const QRect& rect, bool checked,
               const QColor& borderColor, const QColor& fillColor, const QColor& dotColor)
{
    painter->save();
    const QRect circleRect(rect.left(), rect.top(), 16, 16);

    if (checked)
    {
        painter->setPen(QPen(fillColor, 2));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(circleRect);
        const QRect inner = circleRect.adjusted(4, 4, -4, -4);
        painter->setPen(Qt::NoPen);
        painter->setBrush(dotColor);
        painter->drawEllipse(inner);
    }
    else
    {
        painter->setPen(QPen(borderColor, 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(circleRect.adjusted(0, 0, -1, -1));
    }

    painter->restore();
}

Qt::AlignmentFlag alignFlag(Ant::TableColumnAlign align)
{
    switch (align)
    {
    case Ant::TableColumnAlign::Center:
        return Qt::AlignHCenter;
    case Ant::TableColumnAlign::Right:
        return Qt::AlignRight;
    default:
        return Qt::AlignLeft;
    }
}

} // namespace

void AntTableStyle::drawTable(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* table = qobject_cast<const AntTable*>(widget);
    if (!table || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    const auto m = table->metrics();
    const auto columns = table->columnLayout();
    const bool hasSelection = table->rowSelection() != Ant::TableSelectionMode::None;
    const int selW = hasSelection ? m.selectionColWidth : 0;
    const int bHeight = table->bodyHeight();
    const bool hasPagination = table->rowCount() > table->pageSize();
    const int totalH = m.headerHeight + bHeight;
    const int scrollOffset = table->scrollY();
    const int hoveredRow = table->hoveredRow();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    // ─── Background ───
    painter->setPen(Qt::NoPen);
    painter->setBrush(token.colorBgContainer);
    painter->drawRect(option->rect);

    const int start = table->pageStartIndex();
    const int end = table->pageEndIndex();
    const auto bodyRect = table->tableBodyRect();
    const int pad = m.cellHPadding;
    const int line = token.lineWidth;
    const int w = option->rect.width();
    const QFont bodyFont = withPixelSize(painter->font(), m.fontSize, QFont::Normal);
    const QFont headerFont = withPixelSize(bodyFont, m.fontSize, QFont::DemiBold);
    const auto separator = [&](int x, int y, int h) {
        if (x < w)
            painter->fillRect(QRect(x - line, y, line, h), token.colorBorderSecondary);
    };
    const auto text = [&](const QRect& cell, const QString& value, Qt::Alignment align, const QColor& color) {
        if (cell.width() <= 0)
            return;
        painter->setPen(color);
        painter->drawText(cell, align | Qt::AlignVCenter | Qt::TextSingleLine,
                          painter->fontMetrics().elidedText(value, Qt::ElideRight, cell.width()));
    };
    const auto marker = [&](int y, int height) {
        return QRect((selW - 16) / 2, y + (height - 16) / 2, 16, 16);
    };
    const QRect header(0, 0, w, m.headerHeight);
    painter->save();
    painter->setClipRect(header);
    painter->setBrush(token.colorFillQuaternary);
    painter->drawRoundedRect(header.adjusted(0, 0, 0, token.borderRadiusLG), token.borderRadiusLG, token.borderRadiusLG);
    painter->setFont(headerFont);
    if (table->rowSelection() == Ant::TableSelectionMode::Checkbox)
    {
        const auto selection = table->pageSelection();
        drawCheckbox(painter, marker(0, m.headerHeight), selection.state == Qt::Checked, selection.state == Qt::PartiallyChecked,
                     selection.enabled ? token.colorBorder : token.colorBorderDisabled,
                     token.colorPrimary, token.colorTextLightSolid);
    }
    const int sepH = table->isBordered() ? m.headerHeight : qRound(token.fontSize * token.lineHeight);
    if (hasSelection)
        separator(selW, (m.headerHeight - sepH) / 2, sepH);
    if (table->m_hasDetails)
        separator(table->prefixWidth(), (m.headerHeight - sepH) / 2, sepH);
    for (const auto& layout : columns)
    {
        if (layout.clip.isEmpty())
            continue;
        const auto& col = table->m_columns.at(layout.index);
        const QString key = col.key.isEmpty() ? col.dataIndex : col.key;
        const QRect cell = layout.rect;
        const bool sorted = col.sorter && table->currentSortColumn() == key
                            && table->sortOrder() != Ant::TableSortOrder::None;
        painter->save();
        painter->setClipRect(layout.clip);
        if (layout.index == table->m_hoveredHeader && table->m_hoveredFilter)
        {
            const int side = layout.filter.width();
            QRect hit(0, 0, side, side);
            hit.moveCenter(layout.filter.center());
            drawCrispRoundedRect(painter, hit, Qt::NoPen, token.colorFillSecondary,
                                 token.borderRadiusSM, token.borderRadiusSM);
        }
        else if (sorted || layout.index == table->m_hoveredHeader)
            painter->fillRect(cell, token.colorFillQuaternary);
        int right = cell.right() + 1 - pad;
        if (!layout.filter.isEmpty())
        {
            const int size = token.fontSizeSM;
            const qreal dpr = painter->device()->devicePixelRatioF();
            const QColor color = table->columnFilter(key).isEmpty() ? token.colorTextDisabled : token.colorPrimary;
            auto filter = AntIcon::renderPixmap(QStringLiteral("FilterFilled"), qCeil(size * dpr), color);
            filter.setDevicePixelRatio(dpr);
            painter->drawPixmap(layout.filter.center() - QPoint(size / 2, size / 2), filter);
            right = layout.filter.left();
        }
        if (col.sorter)
        {
            const int x = right - 6, y = cell.center().y();
            painter->setPen(Qt::NoPen);
            for (int dir : {-1, 1})
            {
                const bool active = sorted && (table->sortOrder() == Ant::TableSortOrder::Ascending) == (dir < 0);
                painter->setBrush(active ? token.colorPrimary : token.colorTextDisabled);
                painter->drawPolygon(QPolygon() << QPoint(x - 4, y + dir) << QPoint(x, y + 6 * dir)
                                                << QPoint(x + 4, y + dir));
            }
            right -= token.padding;
        }
        text(QRect(cell.x() + pad, 0, right - cell.x() - pad, m.headerHeight - line),
             col.title, alignFlag(col.align), token.colorText);
        if (cell.right() < bodyRect.right())
            separator(cell.right() + 1, (m.headerHeight - sepH) / 2, sepH);
        painter->restore();
    }
    painter->fillRect(QRect(0, m.headerHeight - line, w, line), token.colorBorderSecondary);
    painter->restore();

    painter->setClipRect(bodyRect);
    painter->setFont(bodyFont);
    const int focusRow = table->hasFocus() ? table->currentRowIndex() : -1;
    for (int i = table->rowForOffset(scrollOffset); i < end; ++i)
    {
        const int y = m.headerHeight + int(table->rowOffset(i) - scrollOffset);
        if (y >= bodyRect.bottom() + 1)
            break;
        const int h = m.rowHeight;
        const auto& row = table->m_rows.at(table->sourceRowIndex(i));
        const auto fg = row.disabled ? token.colorTextDisabled : token.colorText;
        const QRect band(0, y, w, h);
        if (row.selected)
            painter->fillRect(band, i == hoveredRow ? AntPalette::mix(token.colorPrimaryBg, token.colorPrimary, 0.10) : token.colorPrimaryBg);
        else if (i == hoveredRow && !row.disabled)
            painter->fillRect(band, token.colorFillQuaternary);
        if (hasSelection)
        {
            const auto border = row.disabled ? token.colorBorderDisabled : token.colorBorder;
            const auto fill = row.disabled ? token.colorTextDisabled : token.colorPrimary;
            if (table->rowSelection() == Ant::TableSelectionMode::Checkbox)
                drawCheckbox(painter, marker(y, h), row.selected, false, border, fill, token.colorTextLightSolid);
            else
                drawRadio(painter, marker(y, h), row.selected, border, fill, token.colorTextLightSolid);
            if (table->isBordered())
                separator(selW, y, h);
        }
        if (!row.expandedText.isEmpty())
        {
            const QRect toggle(selW + (m.selectionColWidth - 16) / 2, y + (h - 16) / 2, 16, 16);
            drawCrispRoundedRect(painter, toggle, QPen(token.colorBorder, line), token.colorBgContainer,
                                 token.borderRadiusSM, token.borderRadiusSM);
            painter->fillRect(toggle.adjusted(4, 7, -4, -8), fg);
            if (!row.expanded)
                painter->fillRect(toggle.adjusted(7, 4, -8, -4), fg);
        }
        if (table->m_hasDetails && table->isBordered())
            separator(table->prefixWidth(), y, h);
        for (const auto& layout : columns)
        {
            if (layout.clip.isEmpty())
                continue;
            const auto& col = table->m_columns.at(layout.index);
            const QRect cell(layout.rect.x(), y, layout.rect.width(), h);
            painter->save();
            painter->setClipRect(QRect(layout.clip.x(), y, layout.clip.width(), h), Qt::IntersectClip);
            if (!row.selected && i != hoveredRow && table->sortOrder() != Ant::TableSortOrder::None
                && (col.key.isEmpty() ? col.dataIndex : col.key) == table->currentSortColumn())
                painter->fillRect(cell, token.colorFillQuaternary);
            if (!col.cellWidgetFactory)
            {
                if (col.strong)
                    painter->setFont(headerFont);
                text(cell.adjusted(pad, 0, -pad, -line), row.data.value(col.dataIndex).toString(), alignFlag(col.align), fg);
            }
            if (table->isBordered())
                separator(cell.right() + 1, y, h);
            if (i == focusRow && layout.index == table->currentColumnIndex())
                drawCrispRoundedRect(painter, cell.adjusted(1, 1, -1, -1), QPen(token.colorPrimary, line),
                                     Qt::NoBrush, token.borderRadiusSM, token.borderRadiusSM);
            painter->restore();
        }
        painter->fillRect(QRect(0, y + h - line, w, line), token.colorBorderSecondary);
        if (table->isRowExpanded(i))
        {
            const QRect detail(0, y + h, w, h);
            painter->fillRect(detail, token.colorFillQuaternary);
            text(detail.adjusted(table->prefixWidth() + pad, 0, -pad, 0), row.expandedText, Qt::AlignLeft, fg);
            painter->fillRect(QRect(0, y + 2 * h - line, w, line), token.colorBorderSecondary);
        }
    }

    // Empty state
    if (table->rowCount() == 0 && !table->isLoading())
    {
        const int imgW = 96;
        const int imgH = 60;
        const int centerX = bodyRect.center().x();
        const int centerY = bodyRect.center().y() - 14;
        const QRectF imgRect(centerX - imgW / 2.0, centerY - imgH / 2.0, imgW, imgH);

        AntStyleBase::drawEmptyIllustration(painter, imgRect, true, true);

        const QFont descFont = AntStyleBase::withPixelSize(painter->font(), token.fontSize);
        painter->setFont(descFont);
        painter->setPen(token.colorTextSecondary);
        const QRect descRect(0, centerY + imgH / 2 + 8, option->rect.width(), token.fontSize + 8);
        painter->drawText(descRect, Qt::AlignHCenter | Qt::AlignTop, antLocale->text(QStringLiteral("Table.emptyText")));
    }

    painter->setClipping(false);

    // ─── Pagination ───
    if (hasPagination)
    {
        const int paginationTop = table->height() - 48;
        const QRect paginationRect(0, paginationTop, option->rect.width(), 48);

        // Pagination background
        painter->setPen(Qt::NoPen);
        painter->setBrush(token.colorBgContainer);
        painter->drawRect(paginationRect);

        // Top border
        painter->setPen(QPen(token.colorBorderSecondary, token.lineWidth));
        painter->drawLine(paginationRect.topLeft(), paginationRect.topRight());

        // "Showing X-Y of Z" text
        const QFont pageFont = AntStyleBase::withPixelSize(painter->font(), m.fontSizeSM, QFont::Normal);
        painter->setFont(pageFont);

        const int startRow = start + 1;
        const int endRow = qMin(end, table->rowCount());
        const int totalRows = table->rowCount();
        const QString pageText = antLocale->text(QStringLiteral("Table.summary"))
                                     .arg(startRow)
                                     .arg(endRow)
                                     .arg(totalRows);

        painter->setPen(token.colorTextSecondary);
        const auto buttons = table->pageButtons();
        const int summaryWidth = buttons.isEmpty() ? paginationRect.width() - 32 : buttons.first().rect.left() - 28;
        if (summaryWidth >= QFontMetrics(pageFont).horizontalAdvance(pageText))
            painter->drawText(QRect(16, paginationTop, summaryWidth, 48), Qt::AlignVCenter | Qt::AlignLeft, pageText);

        for (const auto& button : buttons)
        {
            const QRect btnRect = button.rect;
            const bool isCurrent = !button.jump && button.page == table->currentPage();
            if (isCurrent)
            {
                drawCrispRoundedRect(painter, btnRect, QPen(token.colorPrimary, line), Qt::NoBrush,
                                     token.borderRadius, token.borderRadius);
            }
            const QFont btnFont = AntStyleBase::withPixelSize(painter->font(), m.fontSizeSM, isCurrent ? QFont::DemiBold : QFont::Normal);
            painter->setFont(btnFont);
            painter->setPen(isCurrent ? token.colorPrimary : token.colorText);
            painter->drawText(btnRect, Qt::AlignCenter, button.jump ? QStringLiteral("…") : QString::number(button.page));
        }
    }

    // ─── Loading overlay ───
    if (table->isLoading())
    {
        const QRect overlayRect(0, 0, option->rect.width(), m.headerHeight + bHeight);
        QColor mask = token.colorBgContainer;
        mask.setAlphaF(0.65);
        painter->fillRect(overlayRect, mask);
        QRect spinner(0, 0, token.controlHeight, token.controlHeight);
        spinner.moveCenter(overlayRect.center());
        AntSpinner::drawArc(painter, spinner, token.colorPrimary, table->m_spinner.angle(), 240, 3);
    }

    // ─── Outer border ───
    if (table->isBordered())
    {
        painter->setPen(QPen(token.colorBorderSecondary, token.lineWidth));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(0, 0, option->rect.width() - 1, totalH - 1);
    }

    painter->restore();
}
