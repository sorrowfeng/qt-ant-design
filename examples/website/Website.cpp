#include "Website.h"

#include "core/AntTheme.h"
#include "styles/AntPalette.h"
#include "widgets/AntBorderBeam.h"
#include "widgets/AntButton.h"
#include "widgets/AntScrollArea.h"
#include "widgets/AntSegmented.h"
#include "widgets/AntStackedWidget.h"
#include "widgets/AntWidget.h"

#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QShortcut>
#include <QVBoxLayout>

namespace
{
// The panels include a transparent 16 px gutter for their floating cards.
class Components : public AntWidget
{
public:
    explicit Components(QWidget* parent)
        : AntWidget(parent)
    {
        setObjectName("components");
        setMinimumSize(519, 692);
        auto* glow = new AntWidget(this);
        glow->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto* layout = new QGridLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(glow, 0, 0);
        auto* highlight = new AntWidget(this);
        highlight->setAttribute(Qt::WA_TransparentForMouseEvents);
        layout->addWidget(highlight, 0, 0);
        const auto background = [this, glow, highlight] {
            const bool dark = currentTheme() == Ant::ThemeMode::Dark;
            QRadialGradient spot(.04, .04, .4);
            spot.setCoordinateMode(QGradient::ObjectBoundingMode);
            spot.setColorAt(0, dark ? QColor("#10232a") : QColor("#edfafd"));
            spot.setColorAt(.44, tokens().colorBgContainer);
            setBackgroundBrush(spot);
            QRadialGradient second(.9, .04, .25);
            second.setCoordinateMode(QGradient::ObjectBoundingMode);
            second.setColorAt(0, QColor(0, 184, 212, 18));
            second.setColorAt(1, Qt::transparent);
            glow->setBackgroundBrush(second);
            QRadialGradient center(.395, .33, .14);
            center.setCoordinateMode(QGradient::ObjectBoundingMode);
            center.setColorAt(0, QColor(0, 184, 212, 14));
            center.setColorAt(1, Qt::transparent);
            highlight->setBackgroundBrush(center);
        };
        connect(antTheme, &AntTheme::themeChanged, this, background);
        background();

        m_left = createControlsPanel(this);
        m_center = createAccountCenter(this);
        m_right = createAccountRight(this);
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        AntWidget::resizeEvent(event);
        // Keep the native control sizes at smaller widths. Reflow whole groups.
        const int columns = width() >= 1290 ? 3 : width() >= 984 ? 2 : 1;
        const int left = (width() - (columns == 3 ? 1288 : columns == 2 ? 954 : 489)) / 2;
        const int rows = 4 - columns;
        const int top = qMax(16, (height() - rows * 660) / 2);
        m_left->setGeometry(left, top, 489, 660);
        m_center->setGeometry(columns == 1 ? left : left + 469, columns == 1 ? top + 660 : top, 485, 660);
        m_right->setGeometry(columns == 3 ? left + 934 : (width() - 352) / 2,
                             top + (rows - 1) * 660, 352, 660);
        // Transparent shadow gutters must not intercept a neighbour's clicks.
        m_center->setMask(QRegion(m_center->rect().adjusted(4, 0, 0, 0)));
        m_right->setMask(QRegion(m_right->rect().adjusted(4, 0, 0, 0)));
        setMinimumHeight(rows * 660 + 32);
    }
private:
    QWidget* m_left;
    QWidget* m_center;
    QWidget* m_right;
};
} // namespace

QWidget* createPreview(bool dashboard, QWidget* parent)
{
    auto* preview = new AntWidget(parent);
    auto* outer = new QVBoxLayout(preview);
    outer->setSizeConstraint(QLayout::SetMinimumSize);
    outer->setContentsMargins(18, 18, dashboard ? 18 : 20, 18);
    auto* glass = new AntWidget(preview);
    glass->setCornerRadius(18);
    outer->addWidget(glass);
    auto* border = new QGridLayout(glass);
    border->setContentsMargins(6, dashboard ? 6 : 8, 6, dashboard ? 11 : 10);
    auto* panel = new AntWidget(glass);
    if (dashboard)
        panel->setMinimumWidth(1096);
    panel->setCornerRadius(14);
    panel->setClipChildren(true);
    border->addWidget(panel, 0, 0);
    // The shadow is a sibling. Animated controls never need an offscreen effect.
    auto* shadow = new AntWidget(glass);
    shadow->setCornerRadius(14);
    shadow->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* effect = new QGraphicsDropShadowEffect(shadow);
    effect->setBlurRadius(18);
    effect->setOffset(0, 4);
    effect->setColor(QColor(0, 0, 0, 30));
    shadow->setGraphicsEffect(effect);
    border->addWidget(shadow, 0, 0);
    shadow->lower();
    if (!dashboard)
    {
        auto* beam = new AntBorderBeam(glass);
        beam->setAttribute(Qt::WA_TransparentForMouseEvents);
        beam->setBorderRadius(16);
        beam->setBeamLength(104);
        beam->setDuration(6000);
        border->addWidget(beam, 0, 0);
    }
    auto* surface = new QVBoxLayout(panel);
    surface->setContentsMargins(0, 0, 0, 0);
    surface->addWidget(dashboard ? createDashboard(panel) : new Components(panel));
    const auto refresh = [glass, shadow, panel, dashboard] {
        const auto& t = glass->tokens();
        glass->setBackgroundBrush(dashboard && antTheme->isDarkMode()
                                      ? AntPalette::mix(t.colorBgElevated, t.colorPrimary, 0.035)
                                      : t.colorBgLayout);
        shadow->setBackgroundBrush(t.colorBgContainer);
        panel->setBackgroundBrush(t.colorBgContainer);
    };
    QObject::connect(antTheme, &AntTheme::themeChanged, glass, refresh);
    refresh();
    preview->setFocus(Qt::OtherFocusReason);
    return preview;
}

QWidget* createWebsite(bool dashboard)
{
    auto* window = new AntWidget;
    window->setWindowTitle("Ant Design · Qt Widgets");
    window->setMinimumSize(600, 450);
    auto* layout = new QVBoxLayout(window);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto* bar = new QHBoxLayout;
    bar->setContentsMargins(18, 8, 18, 0);
    auto* pages = new AntSegmented(window);
    pages->setObjectName("pages");
    pages->setOptions({{"components", "Components"}, {"dashboard", "Dashboard"}});
    pages->setFixedSize(248, 32);
    pages->setBlock(true);
    pages->setShape(Ant::SegmentedShape::Round);
    bar->addStretch();
    bar->addWidget(pages);
    bar->addStretch();
    auto* mode = new AntButton(window);
    mode->setObjectName("theme");
    mode->setButtonShape(Ant::ButtonShape::Circle);
    mode->setAccessibleName("Switch theme");
    bar->addWidget(mode);
    layout->addLayout(bar);
    const auto theme = [window, mode] {
        window->setBackgroundBrush(window->tokens().colorBgContainer);
        mode->setButtonIconName(window->currentTheme() == Ant::ThemeMode::Dark ? "SunOutlined" : "MoonOutlined");
    };
    theme();
    QObject::connect(antTheme, &AntTheme::themeChanged, window, theme);
    QObject::connect(mode, &AntButton::clicked, window, [window] {
        antTheme->setThemeMode(window->currentTheme() == Ant::ThemeMode::Dark
            ? Ant::ThemeMode::Default : Ant::ThemeMode::Dark);
    });

    auto* stack = new AntStackedWidget(window);
    stack->setVariant(Ant::Variant::Borderless);
    layout->addWidget(stack, 1);
    for (int i = 0; i < 2; ++i)
    {
        auto* scroll = new AntScrollArea(stack);
        scroll->setMouseDragScrollEnabled(false);
        scroll->setWidget(createPreview(i == 1, scroll));
        stack->addWidget(scroll);
        auto* shortcut = new QShortcut(QKeySequence(QString("Ctrl+%1").arg(i + 1)), window);
        QObject::connect(shortcut, &QShortcut::activated, pages, [pages, i] { pages->setCurrentIndex(i); });
    }
    QObject::connect(pages, &AntSegmented::currentIndexChanged, stack, &AntStackedWidget::setCurrentIndex);
    pages->setCurrentIndex(dashboard ? 1 : 0);
    return window;
}
