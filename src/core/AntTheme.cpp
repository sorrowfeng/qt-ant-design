#include "AntTheme.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

#include "styles/AntPalette.h"

namespace
{
QColor blendOnBackground(const QColor& foreground, const QColor& background, qreal opacity)
{
    return AntPalette::mix(background, foreground, opacity);
}

QColor tokenShadow(Ant::ThemeMode mode)
{
    return mode == Ant::ThemeMode::Dark ? QColor(255, 255, 255, 51) : QColor(0, 0, 0);
}
}

AntTheme* AntTheme::instance()
{
    static AntTheme theme;
    return &theme;
}

AntTheme::AntTheme(QObject* parent)
    : QObject(parent),
      m_lightTokens(createTokens(Ant::ThemeMode::Default)),
      m_darkTokens(createTokens(Ant::ThemeMode::Dark))
{
    Ant::registerMetaTypes();
}

Ant::ThemeMode AntTheme::themeMode() const
{
    return m_themeMode;
}

const AntThemeTokens& AntTheme::tokens() const
{
    return tokens(m_themeMode);
}

const AntThemeTokens& AntTheme::tokens(Ant::ThemeMode mode) const
{
    return mode == Ant::ThemeMode::Dark ? m_darkTokens : m_lightTokens;
}

QColor AntTheme::primaryColor() const { return tokens().colorPrimary; }
QColor AntTheme::primaryHoverColor() const { return tokens().colorPrimaryHover; }
QColor AntTheme::primaryActiveColor() const { return tokens().colorPrimaryActive; }
QColor AntTheme::successColor() const { return tokens().colorSuccess; }
QColor AntTheme::warningColor() const { return tokens().colorWarning; }
QColor AntTheme::errorColor() const { return tokens().colorError; }
QColor AntTheme::linkColor() const { return tokens().colorLink; }
QColor AntTheme::textColor() const { return tokens().colorText; }
QColor AntTheme::secondaryTextColor() const { return tokens().colorTextSecondary; }
QColor AntTheme::disabledTextColor() const { return tokens().colorTextDisabled; }
QColor AntTheme::placeholderTextColor() const { return tokens().colorTextPlaceholder; }
QColor AntTheme::backgroundColor() const { return tokens().colorBgBase; }
QColor AntTheme::layoutBackgroundColor() const { return tokens().colorBgLayout; }
QColor AntTheme::containerColor() const { return tokens().colorBgContainer; }
QColor AntTheme::elevatedColor() const { return tokens().colorBgElevated; }
QColor AntTheme::borderColor() const { return tokens().colorBorder; }
QColor AntTheme::secondaryBorderColor() const { return tokens().colorBorderSecondary; }
QColor AntTheme::disabledBackgroundColor() const { return tokens().colorBgContainerDisabled; }

int AntTheme::fontSize() const { return tokens().fontSize; }
int AntTheme::smallFontSize() const { return tokens().fontSizeSM; }
int AntTheme::largeFontSize() const { return tokens().fontSizeLG; }
int AntTheme::borderRadius() const { return tokens().borderRadius; }
int AntTheme::smallBorderRadius() const { return tokens().borderRadiusSM; }
int AntTheme::largeBorderRadius() const { return tokens().borderRadiusLG; }
int AntTheme::spacingUnit() const { return tokens().sizeUnit; }

void AntTheme::applyConfiguration(Ant::ThemeMode mode,
                                  const QColor& primaryColor,
                                  int fontSize,
                                  int borderRadius,
                                  Ant::ThemeDensity density)
{
    const int normalizedFontSize = qBound(1, fontSize, Ant::MaximumThemeFontSize);
    const int normalizedBorderRadius = qBound(0, borderRadius, Ant::MaximumThemeBorderRadius);
    const bool modeChanged = m_themeMode != mode;
    const bool tokensChanged = m_primaryColorOverride != primaryColor ||
                               m_fontSizeOverride != normalizedFontSize ||
                               m_borderRadiusOverride != normalizedBorderRadius ||
                               m_densityOverride != density;
    if (!modeChanged && !tokensChanged)
    {
        return;
    }

    Q_EMIT themeAboutToChange();
    if (modeChanged)
    {
        Q_EMIT themeModeAboutToChange(mode);
    }

    m_primaryColorOverride = primaryColor;
    m_fontSizeOverride = normalizedFontSize;
    m_borderRadiusOverride = normalizedBorderRadius;
    m_densityOverride = density;
    if (tokensChanged)
    {
        rebuildTokens();
    }
    m_themeMode = mode;

    if (modeChanged)
    {
        Q_EMIT themeModeChanged(m_themeMode);
    }
    Q_EMIT themeChanged();
}

void AntTheme::setComponentToken(const QString& component, const QString& token, const QVariant& value)
{
    if (component.isEmpty() || token.isEmpty())
    {
        return;
    }
    const QString key = component + QLatin1Char('.') + token;
    const QVariant existing = m_componentTokens.value(key);
    if (existing.isValid() && existing == value)
    {
        return;
    }
    Q_EMIT themeAboutToChange();
    m_componentTokens.insert(key, value);
    Q_EMIT themeChanged();
}

QVariant AntTheme::componentToken(const QString& component, const QString& token) const
{
    return m_componentTokens.value(component + QLatin1Char('.') + token);
}

void AntTheme::clearComponentTokens(const QString& component)
{
    if (component.isEmpty())
    {
        if (m_componentTokens.isEmpty())
        {
            return;
        }
        Q_EMIT themeAboutToChange();
        m_componentTokens.clear();
        Q_EMIT themeChanged();
        return;
    }
    const QString prefix = component + QLatin1Char('.');
    bool removed = false;
    for (auto it = m_componentTokens.begin(); it != m_componentTokens.end();)
    {
        if (it.key().startsWith(prefix))
        {
            it = m_componentTokens.erase(it);
            removed = true;
        }
        else
        {
            ++it;
        }
    }
    if (removed)
    {
        Q_EMIT themeAboutToChange();
        Q_EMIT themeChanged();
    }
}

QStringList AntTheme::componentTokenKeys() const
{
    return m_componentTokens.keys();
}

QColor AntTheme::hoverColor(const QColor& base) const
{
    return AntPalette::hoverColor(base, m_themeMode);
}

QColor AntTheme::activeColor(const QColor& base) const
{
    return AntPalette::activeColor(base, m_themeMode);
}

QColor AntTheme::disabledColor(const QColor& foreground) const
{
    return AntPalette::disabledColor(foreground, tokens().colorBgContainer);
}

void AntTheme::drawEffectShadow(QPainter* painter, const QRect& rect, int shadowWidth, int radius, qreal strength) const
{
    if (!painter || shadowWidth <= 0 || rect.isEmpty())
    {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF panelRect(rect);
    const qreal panelRadius = qMax(0, radius);
    const QColor shadowBase = tokens().colorShadow;

    auto paintFeatherLayer = [&](const QRectF& sourceRect,
                                 qreal yOffset,
                                 qreal spread,
                                 qreal maxOpacity,
                                 qreal falloff) {
        if (spread <= 0.0 || maxOpacity <= 0.0)
        {
            return;
        }

        const QRectF layerRect = sourceRect.translated(0.0, yOffset);
        // Subpixel rings at low opacity fall below the rasterizer's 8-bit
        // coverage threshold. Use wider rings for translucent shadow colors.
        const qreal samples = qMax<qreal>(1.0, 4.0 * shadowBase.alphaF());
        const int steps = qMax(1, static_cast<int>(std::ceil(spread * samples)));
        const qreal stepSize = spread / steps;

        for (int step = steps; step > 0; --step)
        {
            const qreal outerDistance = step * stepSize;
            const qreal innerDistance = (step - 1) * stepSize;
            const qreal centerDistance = (outerDistance + innerDistance) * 0.5;
            const qreal proximity = std::clamp(1.0 - centerDistance / spread, 0.0, 1.0);
            const qreal eased = proximity * proximity * proximity * (proximity * (proximity * 6.0 - 15.0) + 10.0);
            const qreal edgeSoftness = qMin<qreal>(4.0, spread * 0.28);
            qreal edgeRamp = 1.0;
            if (edgeSoftness > 0.0)
            {
                const qreal t = std::clamp(centerDistance / edgeSoftness, 0.0, 1.0);
                edgeRamp = t * t * (3.0 - 2.0 * t);
            }
            const qreal opacity =
                std::clamp(maxOpacity * std::pow(eased, falloff) * edgeRamp * strength, 0.0, 0.35);
            if (opacity <= 0.0)
            {
                continue;
            }

            QColor shadow = shadowBase;
            shadow.setAlphaF(shadowBase.alphaF() * opacity);

            QPainterPath outerPath;
            const QRectF outerRect = layerRect.adjusted(-outerDistance,
                                                        -outerDistance,
                                                        outerDistance,
                                                        outerDistance);
            outerPath.addRoundedRect(outerRect,
                                     panelRadius + outerDistance,
                                     panelRadius + outerDistance);

            QPainterPath innerPath;
            if (innerDistance <= 0.0)
            {
                innerPath.addRoundedRect(layerRect, panelRadius, panelRadius);
            }
            else
            {
                const QRectF innerRect = layerRect.adjusted(-innerDistance,
                                                            -innerDistance,
                                                            innerDistance,
                                                            innerDistance);
                innerPath.addRoundedRect(innerRect,
                                         panelRadius + innerDistance,
                                         panelRadius + innerDistance);
            }

            painter->fillPath(outerPath.subtracted(innerPath), shadow);
        }
    };

    const qreal baseWidth = static_cast<qreal>(shadowWidth);
    // Popup panels draw their own border. Keep the feather layers anchored to
    // the panel edge so staggered inner edges do not read as stacked borders.
    paintFeatherLayer(panelRect, 0.0, baseWidth * 1.70, 0.024, 1.65);
    paintFeatherLayer(panelRect, 0.0, baseWidth * 1.10, 0.034, 1.50);
    paintFeatherLayer(panelRect, 0.0, baseWidth * 0.55, 0.030, 1.20);

    if (shadowWidth <= 2)
    {
        paintFeatherLayer(panelRect, 0.0, baseWidth, 0.08, 1.0);
    }
    painter->restore();
}

void AntTheme::setThemeMode(Ant::ThemeMode mode)
{
    applyConfiguration(mode,
                       m_primaryColorOverride,
                       m_fontSizeOverride,
                       m_borderRadiusOverride,
                       m_densityOverride);
}

void AntTheme::toggleThemeMode()
{
    setThemeMode(m_themeMode == Ant::ThemeMode::Dark ? Ant::ThemeMode::Default : Ant::ThemeMode::Dark);
}

AntThemeTokens AntTheme::createTokens(Ant::ThemeMode mode)
{
    AntThemeTokens t;
    const bool dark = mode == Ant::ThemeMode::Dark;

    if (dark)
    {
        t.colorPrimaryBg = QColor("#15325b");
        t.colorPrimaryBgHover = QColor("#15417e");
        t.colorPrimaryBorder = QColor("#15325b");
        t.colorPrimaryBorderHover = QColor("#15417e");
        t.colorPrimaryHover = QColor("#3c89e8");
        t.colorPrimary = QColor("#1668dc");
        t.colorPrimaryActive = QColor("#1554ad");

        t.colorSuccessBg = QColor("#162312");
        t.colorSuccessBorder = QColor("#274916");
        t.colorSuccessHover = QColor("#306317");
        t.colorSuccess = QColor("#49aa19");
        t.colorSuccessActive = QColor("#3c8618");

        t.colorWarningBg = QColor("#2b2111");
        t.colorWarningBorder = QColor("#594214");
        t.colorWarningBgHover = QColor("#443111");
        t.colorWarningHover = QColor("#7c5914");
        t.colorWarning = QColor("#d89614");
        t.colorWarningActive = QColor("#aa7714");

        t.colorErrorBg = QColor("#2c1618");
        t.colorErrorBorder = QColor("#5b2526");
        t.colorErrorBgHover = QColor("#451d1f");
        t.colorErrorBorderHover = QColor("#7e2e2f");
        t.colorErrorHover = QColor("#e86e6b");
        t.colorError = QColor("#dc4446");
        t.colorErrorActive = QColor("#ad393a");
    }
    else
    {
        t.colorPrimaryBg = QColor("#e6f4ff");
        t.colorPrimaryBgHover = QColor("#bae0ff");
        t.colorPrimaryBorder = QColor("#91caff");
        t.colorPrimaryBorderHover = QColor("#69b1ff");
        t.colorPrimaryHover = QColor("#4096ff");
        t.colorPrimary = QColor("#1677ff");
        t.colorPrimaryActive = QColor("#0958d9");

        t.colorSuccessBg = QColor("#f6ffed");
        t.colorSuccessBorder = QColor("#b7eb8f");
        t.colorSuccessHover = QColor("#95de64");
        t.colorSuccess = QColor("#52c41a");
        t.colorSuccessActive = QColor("#389e0d");

        t.colorWarningBg = QColor("#fffbe6");
        t.colorWarningBorder = QColor("#ffe58f");
        t.colorWarningBgHover = QColor("#fff1b8");
        t.colorWarningHover = QColor("#ffd666");
        t.colorWarning = QColor("#faad14");
        t.colorWarningActive = QColor("#d48806");

        t.colorErrorBg = QColor("#fff2f0");
        t.colorErrorBorder = QColor("#ffccc7");
        t.colorErrorBgHover = QColor("#fff1f0");
        t.colorErrorBorderHover = QColor("#ffa39e");
        t.colorErrorHover = QColor("#ff7875");
        t.colorError = QColor("#ff4d4f");
        t.colorErrorActive = QColor("#d9363e");
    }

    t.colorLink = t.colorPrimary;
    t.colorInfo = t.colorPrimary;
    t.colorInfoBg = dark ? QColor("#111a2c") : t.colorPrimaryBg;
    t.colorInfoBorder = t.colorPrimaryBorder;
    t.colorLinkHover = t.colorPrimaryHover;
    t.colorLinkActive = t.colorPrimaryActive;

    const QColor bgBase = dark ? QColor("#000000") : QColor("#ffffff");
    const QColor textBase = dark ? QColor("#ffffff") : QColor("#000000");

    t.colorBgBase = bgBase;
    t.colorPrimaryLoading = AntPalette::mix(bgBase, t.colorPrimary, 0.65);
    t.colorPrimaryLoadingHover = AntPalette::mix(bgBase, t.colorPrimaryHover, 0.65);
    t.colorPrimaryLoadingActive = AntPalette::mix(bgBase, t.colorPrimaryActive, 0.65);
    t.colorTextLightSolid = QColor("#ffffff");
    t.colorText = blendOnBackground(textBase, bgBase, dark ? 0.85 : 0.88);
    t.colorTextSecondary = blendOnBackground(textBase, bgBase, 0.65);
    t.colorTextTertiary = blendOnBackground(textBase, bgBase, 0.45);
    t.colorTextDisabled = blendOnBackground(textBase, bgBase, 0.25);
    t.colorTextPlaceholder = t.colorTextDisabled;

    const QColor fillBase = dark ? QColor("#141414") : bgBase;
    // CSS neutral fills are composited with 8-bit alpha. Rounding at the end
    // instead shifts dark idle/hover colors in opposite directions.
    const auto fill = [&](qreal opacity) {
        return blendOnBackground(textBase, fillBase, qRound(255 * opacity) / 255.0);
    };
    t.colorFill = fill(dark ? 0.18 : 0.15);
    t.colorFillSecondary = fill(dark ? 0.12 : 0.06);
    t.colorFillTertiary = fill(dark ? 0.08 : 0.04);
    t.colorFillQuaternary = fill(dark ? 0.04 : 0.02);

    if (dark)
    {
        t.colorBgLayout = QColor("#000000");
        t.colorBgContainer = QColor("#141414");
        t.colorBgElevated = QColor("#1f1f1f");
        t.colorBgContainerDisabled = QColor("#262626");
        t.colorBorder = QColor("#424242");
        t.colorBorderSecondary = QColor("#303030");
        t.colorBorderDisabled = QColor("#424242");
        t.colorSplit = QColor("#303030");
    }
    else
    {
        t.colorBgLayout = QColor("#f5f5f5");
        t.colorBgContainer = QColor("#ffffff");
        t.colorBgElevated = QColor("#ffffff");
        t.colorBgContainerDisabled = QColor("#f5f5f5");
        t.colorBorder = QColor("#d9d9d9");
        t.colorBorderSecondary = QColor("#f0f0f0");
        t.colorBorderDisabled = QColor("#d9d9d9");
        t.colorSplit = QColor("#f0f0f0");
    }

    t.colorShadow = tokenShadow(mode);
    t.colorRateStar = dark ? QColor(212, 177, 6) : QColor(250, 219, 20);

    // Dark menu background: MenuTheme::Dark renders dark regardless of the
    // global theme mode, so the same value applies to both token sets.
    t.colorBgMenuDark = QColor(0, 21, 41);
    t.colorBgMenuDarkItemHover = QColor(17, 34, 51);
    // Scrim masks are identical in light and dark modes (antd colorBgMask).
    t.colorBgMask = QColor(0, 0, 0, 115);
    t.colorBgMaskHeavy = QColor(0, 0, 0, 190);
    // Typography <mark> highlight: antd gold-2 in light, dark-gold in dark.
    t.colorMarkBg = QColor("#ffe58f");

    return t;
}

void AntTheme::applyTokenOverrides(AntThemeTokens& tokens,
                                   Ant::ThemeMode mode,
                                   const QColor& primaryColor,
                                   int fontSize,
                                   int borderRadius,
                                   Ant::ThemeDensity density)
{
    if (primaryColor.isValid())
    {
        tokens.colorPrimary = primaryColor;
        tokens.colorPrimaryHover = AntPalette::hoverColor(primaryColor, mode);
        tokens.colorPrimaryActive = AntPalette::activeColor(primaryColor, mode);
        tokens.colorPrimaryBorder = AntPalette::borderColor(primaryColor, mode);
        const auto primaryPalette = AntPalette::generate(primaryColor, mode);
        tokens.colorPrimaryBorderHover = primaryPalette.at(mode == Ant::ThemeMode::Dark ? 4 : 3);
        tokens.colorPrimaryBgHover = primaryPalette.at(mode == Ant::ThemeMode::Dark ? 4 : 1);
        tokens.colorPrimaryBg = mode == Ant::ThemeMode::Dark
            ? tokens.colorPrimaryBorder : AntPalette::backgroundColor(primaryColor, mode);
        tokens.colorLink = tokens.colorPrimary;
        tokens.colorLinkHover = tokens.colorPrimaryHover;
        tokens.colorLinkActive = tokens.colorPrimaryActive;
        tokens.colorPrimaryLoading = AntPalette::mix(tokens.colorBgBase, tokens.colorPrimary, 0.65);
        tokens.colorPrimaryLoadingHover = AntPalette::mix(tokens.colorBgBase, tokens.colorPrimaryHover, 0.65);
        tokens.colorPrimaryLoadingActive = AntPalette::mix(tokens.colorBgBase, tokens.colorPrimaryActive, 0.65);
    }

    tokens.fontSize = fontSize;
    tokens.fontSizeSM = qMax(1, fontSize - 2);
    tokens.fontSizeLG = fontSize + 2;
    tokens.fontSizeXL = fontSize + 6;

    tokens.borderRadius = borderRadius;
    tokens.borderRadiusSM = qMax(0, borderRadius - 2);
    tokens.borderRadiusLG = borderRadius + 2;
    tokens.borderRadiusXS = qMax(0, borderRadius - 4);

    if (density == Ant::ThemeDensity::Compact)
    {
        // 对应上游 compactAlgorithm：控件高度 -4，间距系 token 收缩到 75%。
        tokens.controlHeight = qMax(20, tokens.controlHeight - 4);
        tokens.controlHeightSM = qMax(16, tokens.controlHeightSM - 4);
        tokens.controlHeightLG = qMax(24, tokens.controlHeightLG - 4);

        auto scale = [](int v) { return qMax(2, qRound(v * 0.75)); };
        tokens.paddingXS = scale(tokens.paddingXS);
        tokens.paddingSM = scale(tokens.paddingSM);
        tokens.padding = scale(tokens.padding);
        tokens.paddingMD = scale(tokens.paddingMD);
        tokens.paddingLG = scale(tokens.paddingLG);
        tokens.paddingXL = scale(tokens.paddingXL);
        tokens.marginXS = scale(tokens.marginXS);
        tokens.marginSM = scale(tokens.marginSM);
        tokens.margin = scale(tokens.margin);
        tokens.marginLG = scale(tokens.marginLG);
    }
}

void AntTheme::rebuildTokens()
{
    m_lightTokens = createTokens(Ant::ThemeMode::Default);
    m_darkTokens = createTokens(Ant::ThemeMode::Dark);
    applyTokenOverrides(m_lightTokens,
                        Ant::ThemeMode::Default,
                        m_primaryColorOverride,
                        m_fontSizeOverride,
                        m_borderRadiusOverride,
                        m_densityOverride);
    applyTokenOverrides(m_darkTokens,
                        Ant::ThemeMode::Dark,
                        m_primaryColorOverride,
                        m_fontSizeOverride,
                        m_borderRadiusOverride,
                        m_densityOverride);
}
