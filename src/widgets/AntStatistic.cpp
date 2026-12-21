#include "AntStatistic.h"

#include <QDateTime>
#include <QFontMetrics>
#include <QPainter>
#include <QResizeEvent>
#include <QTimer>

#include <cmath>
#include <limits>
#include <utility>

#include "core/AntTheme.h"
#include "styles/AntStatisticStyle.h"

namespace
{
qint64 timestampFromSeconds(double value)
{
    const double ms = value * 1000;
    if (std::isnan(ms))
        return 0;
    if (ms >= double(std::numeric_limits<qint64>::max()))
        return std::numeric_limits<qint64>::max();
    if (ms <= double(std::numeric_limits<qint64>::min()))
        return std::numeric_limits<qint64>::min();
    return qRound64(ms);
}

// As in Statistic.Timer, skipped fields accumulate into the next listed unit,
// and bracketed text is literal, e.g. "HH [hours] mm:ss.SSS".
QString formatDuration(qint64 ms, const QString& format)
{
    static const QString names = QStringLiteral("YMDHmsS");
    constexpr qint64 units[] = {31536000000LL, 2592000000LL, 86400000, 3600000, 60000, 1000, 1};
    bool used[7] = {};
    qint64 values[7] = {};
    for (int i = 0; i < format.size(); ++i)
    {
        if (format.at(i) == QLatin1Char('['))
        {
            const int end = format.indexOf(QLatin1Char(']'), i + 1);
            if (end >= 0)
            {
                i = end;
                continue;
            }
        }
        const int index = names.indexOf(format.at(i));
        if (index >= 0)
            used[index] = true;
    }
    for (int i = 0; i < 7; ++i)
    {
        if (used[i])
        {
            values[i] = ms / units[i];
            ms %= units[i];
        }
    }
    QString result;
    for (int i = 0; i < format.size();)
    {
        const QChar ch = format.at(i);
        if (ch == QLatin1Char('['))
        {
            const int end = format.indexOf(QLatin1Char(']'), i + 1);
            if (end >= 0)
            {
                result += format.mid(i + 1, end - i - 1);
                i = end + 1;
                continue;
            }
        }
        const int index = names.indexOf(ch);
        if (index < 0)
        {
            result += ch;
            ++i;
            continue;
        }
        const int start = i++;
        while (i < format.size() && format.at(i) == ch)
            ++i;
        result += QString::number(values[index]).rightJustified(i - start, QLatin1Char('0'));
    }
    return result;
}
}

AntStatistic::AntStatistic(QWidget* parent)
    : QWidget(parent)
{
    installAntStyle<AntStatisticStyle>(this);
    refreshFormattedValue();
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

AntStatistic::AntStatistic(const QString& title, QWidget* parent)
    : AntStatistic(parent)
{
    m_title = title;
}

QString AntStatistic::title() const { return m_title; }

void AntStatistic::setTitle(const QString& title)
{
    if (m_title == title)
    {
        return;
    }
    m_title = title;
    updateGeometry();
    update();
    Q_EMIT titleChanged(m_title);
}

double AntStatistic::value() const { return m_value; }

void AntStatistic::setValue(double value)
{
    if (m_timerType == TimerType::Plain ? qFuzzyCompare(m_value, value) : m_value == value)
    {
        return;
    }
    m_value = value;
    if (m_timerType != TimerType::Plain)
    {
        QPointer<AntStatistic> guard(this);
        configureTimer(m_timerType, timestampFromSeconds(value));
        if (!guard || m_value != value)
            return;
    }
    else
        refreshFormattedValue();
    update();
    Q_EMIT valueChanged(m_value);
}

int AntStatistic::precision() const { return m_precision; }

void AntStatistic::setPrecision(int precision)
{
    const int clamped = qMax(0, precision);
    if (m_precision == clamped)
    {
        return;
    }
    m_precision = clamped;
    refreshFormattedValue();
    updateGeometry();
    update();
    Q_EMIT precisionChanged(m_precision);
}

QString AntStatistic::groupSeparator() const { return m_groupSeparator; }

void AntStatistic::setGroupSeparator(const QString& separator)
{
    if (m_groupSeparator == separator)
    {
        return;
    }
    m_groupSeparator = separator;
    refreshFormattedValue();
    update();
    Q_EMIT groupSeparatorChanged(m_groupSeparator);
}

QString AntStatistic::prefix() const { return m_prefix; }

void AntStatistic::setPrefix(const QString& prefix)
{
    if (m_prefix == prefix)
    {
        return;
    }
    m_prefix = prefix;
    updateGeometry();
    update();
    Q_EMIT prefixChanged(m_prefix);
}

QString AntStatistic::suffix() const { return m_suffix; }

void AntStatistic::setSuffix(const QString& suffix)
{
    if (m_suffix == suffix)
    {
        return;
    }
    m_suffix = suffix;
    updateGeometry();
    update();
    Q_EMIT suffixChanged(m_suffix);
}

void AntStatistic::setValueWidget(QWidget* widget)
{
    if (m_valueWidget == widget)
    {
        return;
    }
    if (m_valueWidget)
    {
        m_valueWidget->setParent(nullptr);
    }
    m_valueWidget = widget;
    if (m_valueWidget)
    {
        m_valueWidget->setParent(this);
        m_valueWidget->show();
    }
    syncValueWidgetGeometry();
    updateGeometry();
    update();
}

QString AntStatistic::formattedValue() const { return m_formattedValue; }

void AntStatistic::setFormatter(Formatter formatter)
{
    m_formatter = std::move(formatter);
    if (refreshFormattedValue())
    {
        updateGeometry();
        update();
    }
}

bool AntStatistic::isCountdownMode() const { return m_timerType == TimerType::Countdown; }

void AntStatistic::setCountdownMode(bool countdown)
{
    if (countdown)
        configureTimer(TimerType::Countdown, timestampFromSeconds(m_value));
    else
        clearTimer();
}

void AntStatistic::setTimer(TimerType type, qint64 timestampMs)
{
    if (type == TimerType::Plain)
    {
        clearTimer();
        return;
    }
    const double seconds = timestampMs / 1000.0;
    const bool valueChangedByTimer = m_value != seconds;
    m_value = seconds;
    QPointer<AntStatistic> guard(this);
    configureTimer(type, timestampMs);
    if (guard && valueChangedByTimer && m_value == seconds)
        Q_EMIT valueChanged(m_value);
}

void AntStatistic::clearTimer()
{
    configureTimer(TimerType::Plain, 0);
}

void AntStatistic::configureTimer(TimerType type, qint64 timestampMs)
{
    if (m_timerType == type && m_timerTimestampMs == timestampMs)
        return;
    const bool wasCountdown = isCountdownMode();
    const bool typeChanged = type != m_timerType;
    m_timerType = type;
    m_timerTimestampMs = timestampMs;
    if (type != TimerType::Plain)
    {
        if (!m_countdownTimer)
        {
            m_countdownTimer = new QTimer(this);
            m_countdownTimer->setTimerType(Qt::PreciseTimer);
            connect(m_countdownTimer, &QTimer::timeout, this, [this]() { refreshTimer(true); });
        }
        m_countdownTimer->start(16);
    }
    else if (m_countdownTimer)
    {
        m_countdownTimer->stop();
    }
    QPointer<AntStatistic> guard(this);
    refreshTimer(false);
    if (!guard || type != m_timerType || timestampMs != m_timerTimestampMs)
        return;
    updateGeometry();
    update();
    if (typeChanged)
        Q_EMIT timerTypeChanged(type);
    if (guard && type == m_timerType && wasCountdown != isCountdownMode())
        Q_EMIT countdownModeChanged(isCountdownMode());
}

void AntStatistic::refreshTimer(bool tick)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 start = isCountdownMode() ? now : m_timerTimestampMs;
    const qint64 end = isCountdownMode() ? m_timerTimestampMs : now;
    const qint64 previous = m_timerValueMs;
    // Subtract as unsigned so even the oldest representable timestamp is safe.
    m_timerValueMs = m_timerType == TimerType::Plain || end <= start ? 0
        : qint64(qMin(quint64(end) - quint64(start), quint64(std::numeric_limits<qint64>::max())));
    const bool finished = tick && isCountdownMode() && m_timerValueMs == 0;
    if (finished)
        m_countdownTimer->stop();
    if (!tick || previous / 1000 != m_timerValueMs / 1000 || m_countdownFormat.contains(QLatin1Char('S')))
    {
        const int previousLength = m_formattedValue.size();
        if (refreshFormattedValue())
        {
            if (previousLength != m_formattedValue.size())
                updateGeometry();
            update();
        }
    }
    if (!finished)
    {
        if (previous != m_timerValueMs)
            Q_EMIT timerValueChanged(m_timerValueMs);
        return;
    }
    QPointer<AntStatistic> guard(this);
    if (previous != m_timerValueMs)
        Q_EMIT timerValueChanged(m_timerValueMs);
    if (guard && isCountdownMode() && !m_countdownTimer->isActive())
        Q_EMIT countdownFinished();
}

QString AntStatistic::countdownFormat() const { return m_countdownFormat; }

void AntStatistic::setCountdownFormat(const QString& format)
{
    if (m_countdownFormat == format)
    {
        return;
    }
    m_countdownFormat = format;
    const bool changed = refreshFormattedValue();
    if (m_timerType != TimerType::Plain && changed)
    {
        update();
    }
    updateGeometry();
    Q_EMIT countdownFormatChanged(m_countdownFormat);
}

QSize AntStatistic::sizeHint() const
{
    const Metrics m = metrics();
    const auto& token = antTheme->tokens();

    QFont titleFont = font();
    titleFont.setPixelSize(m.titleFontSize);
    QFontMetrics titleFm(titleFont);

    QFont valueFont = font();
    valueFont.setPixelSize(m.valueFontSize);
    QFontMetrics valueFm(valueFont);

    int width = m.padding * 2;

    const QString formatted = formattedValue();
    int valueWidth = valueFm.horizontalAdvance(formatted);
    if (!m_prefix.isEmpty())
    {
        QFont prefixFont = font();
        prefixFont.setPixelSize(m.prefixFontSize);
        valueWidth += QFontMetrics(prefixFont).horizontalAdvance(m_prefix) + m.spacing;
    }
    if (!m_suffix.isEmpty())
    {
        QFont suffixFont = font();
        suffixFont.setPixelSize(m.suffixFontSize);
        valueWidth += m.spacing + QFontMetrics(suffixFont).horizontalAdvance(m_suffix);
    }

    width += qMax(titleFm.horizontalAdvance(m_title), valueWidth);

    int height = m.padding;
    if (!m_title.isEmpty())
    {
        height += qRound(m.titleFontSize * token.lineHeight) + m.spacing;
    }
    height += qRound(m.valueFontSize * token.lineHeight);
    height += m.padding;

    return QSize(qMax(120, width), height);
}

QSize AntStatistic::minimumSizeHint() const
{
    return QSize(80, sizeHint().height());
}

void AntStatistic::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
}

void AntStatistic::resizeEvent(QResizeEvent* event)
{
    syncValueWidgetGeometry();
    QWidget::resizeEvent(event);
}

AntStatistic::Metrics AntStatistic::metrics() const
{
    Metrics m;
    const auto& token = antTheme->tokens();
    m.padding = 0;
    m.titleFontSize = token.fontSize;
    m.valueFontSize = token.fontSize + 10;
    m.spacing = token.paddingXXS;
    m.prefixFontSize = m.valueFontSize;
    m.suffixFontSize = m.valueFontSize;
    return m;
}

QRect AntStatistic::titleRect() const
{
    const Metrics m = metrics();
    return QRect(m.padding, m.padding, width() - m.padding * 2,
                 qRound(m.titleFontSize * antTheme->tokens().lineHeight));
}

QRect AntStatistic::valueRect() const
{
    const Metrics m = metrics();
    const int top = m.padding + (m_title.isEmpty() ? 0 : titleRect().height() + m.spacing);
    return QRect(m.padding, top, width() - m.padding * 2,
                 qRound(m.valueFontSize * antTheme->tokens().lineHeight));
}

QString AntStatistic::formatValueForCurrentState() const
{
    if (m_timerType != TimerType::Plain)
        return formatDuration(m_timerValueMs, m_countdownFormat);

    QString numStr;

    if (m_precision > 0)
    {
        numStr = QString::number(m_value, 'f', m_precision);
    }
    else
    {
        numStr = QString::number(std::trunc(m_value), 'f', 0);
    }

    if (m_groupSeparator.isEmpty())
    {
        return numStr;
    }

    int dotIdx = numStr.indexOf('.');
    QString intPart = dotIdx >= 0 ? numStr.left(dotIdx) : numStr;
    QString fracPart = dotIdx >= 0 ? numStr.mid(dotIdx) : QString();

    bool negative = intPart.startsWith('-');
    if (negative)
    {
        intPart.remove(0, 1);
    }

    for (int i = intPart.size() - 3; i > 0; i -= 3)
    {
        intPart.insert(i, m_groupSeparator);
    }

    if (negative)
    {
        intPart.prepend('-');
    }

    return intPart + fracPart;
}

bool AntStatistic::refreshFormattedValue()
{
    QString nextValue = formatValueForCurrentState();
    if (m_formatter && m_timerType == TimerType::Plain)
        nextValue = m_formatter(nextValue);
    if (m_formattedValue == nextValue)
    {
        return false;
    }
    m_formattedValue = nextValue;
    return true;
}

void AntStatistic::syncValueWidgetGeometry()
{
    if (m_valueWidget)
    {
        const QRect vr = valueRect();
        const QSize sz = m_valueWidget->sizeHint();
        m_valueWidget->setGeometry(QRect(vr.left(), vr.top(), sz.width(), sz.height()));
        m_valueWidget->show();
    }
}
