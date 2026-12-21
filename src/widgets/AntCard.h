#pragma once

#include "core/QtAntDesignExport.h"

#include <QFrame>
#include <QPointer>
#include <QRect>
#include <QRectF>
#include <QVector>

#include "core/AntSpinner.h"
#include "core/AntTypes.h"

class QHBoxLayout;
class QLabel;
class QGridLayout;
class QHideEvent;
class QPaintEvent;
class QShowEvent;
class QVBoxLayout;
class AntCardStyle;
class AntTypography;

class QT_ANT_DESIGN_EXPORT AntCard : public QFrame
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(QString extra READ extra WRITE setExtra NOTIFY extraChanged)
    Q_PROPERTY(bool extraClickable READ isExtraClickable WRITE setExtraClickable NOTIFY extraClickableChanged)
    Q_PROPERTY(bool bordered READ isBordered WRITE setBordered NOTIFY borderedChanged)
    Q_PROPERTY(bool elevated READ isElevated WRITE setElevated NOTIFY elevatedChanged)
    Q_PROPERTY(int bodyPadding READ bodyPadding WRITE setBodyPadding NOTIFY bodyPaddingChanged)
    Q_PROPERTY(Ant::Variant variant READ variant WRITE setVariant NOTIFY variantChanged)
    Q_PROPERTY(bool hoverable READ isHoverable WRITE setHoverable NOTIFY hoverableChanged)
    Q_PROPERTY(bool loading READ isLoading WRITE setLoading NOTIFY loadingChanged)
    Q_PROPERTY(Ant::CardSize cardSize READ cardSize WRITE setCardSize NOTIFY cardSizeChanged)

public:
    explicit AntCard(QWidget* parent = nullptr);
    explicit AntCard(const QString& title, QWidget* parent = nullptr);

    QString title() const;
    void setTitle(const QString& title);
    QString extra() const;
    void setExtra(const QString& extra);
    bool isExtraClickable() const;
    void setExtraClickable(bool clickable);
    bool isBordered() const;
    void setBordered(bool bordered);
    bool isElevated() const;
    void setElevated(bool elevated);
    int bodyPadding() const;
    // Pass -1 to restore the card size / theme default.
    void setBodyPadding(int padding);
    // 对应上游 v6 的 variant 语义：Outlined（带边框）/ Borderless（无边框）。
    // bordered 属性保留为兼容别名。
    Ant::Variant variant() const;
    void setVariant(Ant::Variant variant);
    bool isHoverable() const;
    void setHoverable(bool hoverable);
    bool isLoading() const;
    void setLoading(bool loading);
    Ant::CardSize cardSize() const;
    void setCardSize(Ant::CardSize size);

    QWidget* bodyWidget() const;
    QVBoxLayout* bodyLayout() const;
    void setBodyWidget(QWidget* widget);
    void setCoverWidget(QWidget* widget);
    void addActionWidget(QWidget* widget);
    void clearActions();

    // Card.Meta
    void setMetaAvatar(QWidget* avatar);
    void setMetaTitle(const QString& title);
    void setMetaDescription(const QString& description);

    // Card.Grid
    void addGridItem(QWidget* item);
    void clearGridItems();

Q_SIGNALS:
    void titleChanged(const QString& title);
    void extraChanged(const QString& extra);
    void extraClickableChanged(bool clickable);
    void extraClicked();
    void borderedChanged(bool bordered);
    void elevatedChanged(bool elevated);
    void bodyPaddingChanged(int padding);
    void variantChanged(Ant::Variant variant);
    void hoverableChanged(bool hoverable);
    void loadingChanged(bool loading);
    void cardSizeChanged(Ant::CardSize size);

protected:
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(AntEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    friend class AntCardStyle;

    struct CardPaintCache
    {
        bool valid = false;
        QRect widgetRect;
        QRect cardRect;
        bool headerVisible = false;
        bool actionsVisible = false;
        int actionCount = 0;
        int headerSeparatorY = -1;
        int actionsSeparatorY = -1;
        QVector<int> actionSeparatorXs;
        // Card.Grid（对应上游 contain-grid）：网格模式 + 内部 1px 分隔线位置。
        bool gridMode = false;
        QVector<int> gridColumnXs;
        QVector<int> gridRowYs;
        QRectF spinnerRect;
    };

    // 上游 Card.headerHeight / headerHeightSM 组件 token（缺省时按
    // fontSizeLG * lineHeightLG + padding * 2 等公式推导，跟随基础字号与 compact 密度）。
    int cardHeaderHeight() const;
    int cardHeaderHeightSM() const;

    void rebuildChrome();
    void updateTheme();
    void updateLoadingTimer();
    const CardPaintCache& cardPaintCache(const QRect& widgetRect) const;
    void invalidateCardPaintCache() const;
    QRect spinnerDirtyRect() const;
    void requestCardUpdate(const QRect& region, const QString& mode, bool spinnerScoped = false);
    void syncCardPerfCounters() const;

    QVBoxLayout* m_rootLayout = nullptr;
    QWidget* m_header = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_extraLabel = nullptr;
    AntTypography* m_extraLink = nullptr;
    QPointer<QWidget> m_cover;
    QWidget* m_meta = nullptr;
    QHBoxLayout* m_metaLayout = nullptr;
    QWidget* m_metaAvatarContainer = nullptr;
    QVBoxLayout* m_metaTextLayout = nullptr;
    QLabel* m_metaTitleLabel = nullptr;
    QLabel* m_metaDescLabel = nullptr;
    QWidget* m_body = nullptr;
    QVBoxLayout* m_bodyLayout = nullptr;
    QWidget* m_actions = nullptr;
    QHBoxLayout* m_actionsLayout = nullptr;
    QGridLayout* m_gridLayout = nullptr;

    QString m_title;
    QString m_extra;
    bool m_extraClickable = false;
    bool m_bordered = true;
    bool m_elevated = false;
    int m_bodyPadding = -1;
    bool m_hoverable = false;
    bool m_loading = false;
    bool m_hovered = false;
    Ant::CardSize m_cardSize = Ant::CardSize::Default;
    AntSpinner m_spinner;
    mutable CardPaintCache m_paintCache;
    mutable int m_paintCacheBuildCount = 0;
    mutable int m_paintCacheHitCount = 0;
    int m_regionUpdateCount = 0;
    int m_spinnerRegionUpdateCount = 0;
    QString m_lastUpdateMode;
};
