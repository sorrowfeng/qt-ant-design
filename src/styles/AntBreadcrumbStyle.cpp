#include "AntBreadcrumbStyle.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

#include "styles/AntPalette.h"
#include "widgets/AntBreadcrumb.h"
#include "widgets/AntDropdown.h"
#include "widgets/AntIcon.h"

AntBreadcrumbStyle::AntBreadcrumbStyle(QStyle* style)
    : AntStyleBase(style)
{
    connectThemeUpdate<AntBreadcrumb>();
}

void AntBreadcrumbStyle::polish(QWidget* widget)
{
    AntStyleBase::polish(widget);
    installPaintFilter<AntBreadcrumb>(widget);
}

void AntBreadcrumbStyle::unpolish(QWidget* widget)
{
    removePaintFilter<AntBreadcrumb>(widget);
    AntStyleBase::unpolish(widget);
}

void AntBreadcrumbStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == QStyle::PE_Widget && qobject_cast<const AntBreadcrumb*>(widget))
    {
        drawBreadcrumb(option, painter, widget);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AntBreadcrumbStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

bool AntBreadcrumbStyle::drawWidget(QWidget* widget, QPaintEvent* event)
{
    auto* breadcrumb = qobject_cast<AntBreadcrumb*>(widget);
    if (!breadcrumb)
    {
        return false;
    }

    QStyleOption option;
    option.initFrom(breadcrumb);
    option.rect = breadcrumb->rect();
    QPainter painter(breadcrumb);
    drawPrimitive(QStyle::PE_Widget, &option, &painter, breadcrumb);

    return true;
}

void AntBreadcrumbStyle::drawBreadcrumb(const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const auto* breadcrumb = qobject_cast<const AntBreadcrumb*>(widget);
    if (!breadcrumb || !painter || !option)
    {
        return;
    }

    const auto& token = antTheme->tokens();
    breadcrumb->ensureBreadcrumbLayoutCache();

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const QFont textFont = AntStyleBase::withPixelSize(painter->font(), token.fontSize);
    painter->setFont(textFont);

    const int count = breadcrumb->count();
    const QString separator = breadcrumb->separator();
    QFontMetrics fm(textFont);
    const int separatorWidth = fm.horizontalAdvance(separator) + token.marginXS * 2;
    const int h = option->rect.height();

    for (int i = 0; i < count; ++i)
    {
        const AntBreadcrumbItem item = breadcrumb->itemAt(i);
        const QRect rect = i < breadcrumb->m_cachedItemRects.size()
            ? breadcrumb->m_cachedItemRects.at(i)
            : QRect();

        if (item.separatorOnly)
        {
            const QString sep = item.separator.isEmpty() ? separator : item.separator;
            painter->setPen(token.colorTextTertiary);
            painter->drawText(rect, Qt::AlignCenter, sep);
            continue;
        }

        const auto* dropdown = breadcrumb->itemDropdown(i);
        const bool active = breadcrumb->m_hoveredIndex == i || (dropdown && dropdown->isOpen())
            || (breadcrumb->hasFocus() && breadcrumb->m_keyboardIndex == i);
        const QColor color = breadcrumb->itemColor(item, i, active);
        if (active)
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(token.colorFillTertiary);
            painter->drawRoundedRect(rect.adjusted(-token.paddingXXS, 0, token.paddingXXS, 0),
                                     token.borderRadiusSM, token.borderRadiusSM);
        }
        const auto drawIcon = [&](const QString& name, int x, int size) {
            const qreal dpr = painter->device()->devicePixelRatioF();
            auto icon = AntIcon::renderPixmap(name, qRound(size * dpr), color);
            icon.setDevicePixelRatio(dpr);
            painter->drawPixmap(x, (rect.height() - size) / 2, icon);
        };

        painter->setPen(color);
        int tx = rect.left();
        if (!item.iconName.isEmpty())
        {
            drawIcon(item.iconName, tx, token.fontSize);
            tx += token.fontSize + token.paddingXXS;
        }
        else if (!item.iconText.isEmpty())
        {
            painter->drawText(QRect(tx, rect.top(), 18, rect.height()), Qt::AlignCenter, item.iconText.left(2));
            tx += 18 + token.marginXS / 2;
        }
        if (!item.title.isEmpty())
            painter->drawText(QRect(tx, rect.top(), rect.right() + 1 - tx, rect.height()),
                              Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                              item.title);
        if (!item.menuItems.isEmpty())
            drawIcon(QStringLiteral("DownOutlined"), rect.right() + 1 - token.fontSizeSM, token.fontSizeSM);

        if (i < count - 1)
        {
            const AntBreadcrumbItem next = breadcrumb->itemAt(i + 1);
            if (!next.separatorOnly)
            {
                const int x = rect.right() + 1;
                const QRect sepRect(x, 0, separatorWidth, h);
                painter->setPen(token.colorTextTertiary);
                painter->drawText(sepRect, Qt::AlignCenter, separator);
            }
        }
    }

    painter->restore();
}
