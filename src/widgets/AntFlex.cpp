#include "AntFlex.h"

#include "private/AntFlowLayout.h"

#include <QBoxLayout>
#include <utility>

AntFlex::AntFlex(QWidget* parent)
    : QWidget(parent)
{
    rebuildLayout();
}

bool AntFlex::vertical() const { return m_vertical; }
void AntFlex::setVertical(bool v)
{
    if (m_vertical == v) return;
    m_vertical = v;
    rebuildLayout();
    Q_EMIT verticalChanged(m_vertical);
}

int AntFlex::gap() const { return m_gap; }
void AntFlex::setGap(int px)
{
    px = qMax(0, px);
    if (m_gap == px) return;
    m_gap = px;
    if (m_layout)
    {
        m_layout->setSpacing(px);
        m_layout->invalidate();
    }
    Q_EMIT gapChanged(m_gap);
}

bool AntFlex::wrap() const { return m_wrap; }
void AntFlex::setWrap(bool w)
{
    if (m_wrap == w) return;
    m_wrap = w;
    rebuildLayout();
    Q_EMIT wrapChanged(m_wrap);
}

void AntFlex::addWidget(QWidget* widget)
{
    if (!widget)
    {
        return;
    }
    m_layout->addWidget(widget);
}

void AntFlex::addStretch()
{
    if (auto* box = qobject_cast<QBoxLayout*>(m_layout))
    {
        box->setAlignment({});
        box->addStretch();
    }
    else
        m_layout->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));
}

void AntFlex::rebuildLayout()
{
    // The old layout is authoritative. It already forgot removed widgets
    // and records the exact positions of any stretches.
    QList<QWidget*> entries;
    if (m_layout)
    {
        while (auto* item = m_layout->takeAt(0))
        {
            entries.append(item->widget());
            delete item;
        }
        delete m_layout;
    }

    if (!m_vertical && m_wrap)
        m_layout = new AntFlowLayout(this);
    else
    {
        m_layout = new QBoxLayout(m_vertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight, this);
        m_layout->setAlignment(m_vertical ? Qt::AlignTop : Qt::AlignLeft);
    }
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(m_gap);
    for (auto* widget : std::as_const(entries))
    {
        if (widget)
            addWidget(widget);
        else
            addStretch();
    }
}
