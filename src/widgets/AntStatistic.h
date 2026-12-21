#pragma once

#include "core/QtAntDesignExport.h"

#include <QPointer>
#include <QWidget>
#include <functional>

class QPaintEvent;
class QTimer;

class QT_ANT_DESIGN_EXPORT AntStatistic : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(int precision READ precision WRITE setPrecision NOTIFY precisionChanged)
    Q_PROPERTY(QString groupSeparator READ groupSeparator WRITE setGroupSeparator NOTIFY groupSeparatorChanged)
    Q_PROPERTY(QString prefix READ prefix WRITE setPrefix NOTIFY prefixChanged)
    Q_PROPERTY(QString suffix READ suffix WRITE setSuffix NOTIFY suffixChanged)
    Q_PROPERTY(qint64 timerValueMs READ timerValueMs NOTIFY timerValueChanged)
    Q_PROPERTY(bool countdownMode READ isCountdownMode WRITE setCountdownMode NOTIFY countdownModeChanged)
    Q_PROPERTY(QString countdownFormat READ countdownFormat WRITE setCountdownFormat NOTIFY countdownFormatChanged)

public:
    enum class TimerType { Plain, Countdown, Countup };
    Q_ENUM(TimerType)

    explicit AntStatistic(QWidget* parent = nullptr);
    explicit AntStatistic(const QString& title, QWidget* parent = nullptr);

    QString title() const;
    void setTitle(const QString& title);

    double value() const;
    void setValue(double value);

    int precision() const;
    void setPrecision(int precision);

    QString groupSeparator() const;
    void setGroupSeparator(const QString& separator);

    QString prefix() const;
    void setPrefix(const QString& prefix);

    QString suffix() const;
    void setSuffix(const QString& suffix);

    void setValueWidget(QWidget* widget);
    QString formattedValue() const;
    // Formats the grouped, precision-adjusted value in plain (non-timer) mode.
    using Formatter = std::function<QString(const QString&)>;
    void setFormatter(Formatter formatter);

    // The timer API takes an absolute Unix timestamp in milliseconds. The
    // existing setValue()/setCountdownMode() pair continues to use seconds.
    void setTimer(TimerType type, qint64 timestampMs);
    TimerType timerType() const { return m_timerType; }
    qint64 timerTimestampMs() const { return m_timerTimestampMs; }
    qint64 timerValueMs() const { return m_timerValueMs; }
    void clearTimer();

    bool isCountdownMode() const;
    void setCountdownMode(bool countdown);
    QString countdownFormat() const;
    void setCountdownFormat(const QString& format);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void titleChanged(const QString& title);
    void valueChanged(double value);
    void precisionChanged(int precision);
    void groupSeparatorChanged(const QString& separator);
    void prefixChanged(const QString& prefix);
    void suffixChanged(const QString& suffix);
    void countdownModeChanged(bool countdown);
    void countdownFormatChanged(const QString& format);
    void timerTypeChanged(TimerType type);
    void timerValueChanged(qint64 milliseconds);
    void countdownFinished();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    friend class AntStatisticStyle;
    struct Metrics
    {
        int padding = 16;
        int titleFontSize = 14;
        int valueFontSize = 24;
        int prefixFontSize = 16;
        int suffixFontSize = 14;
        int spacing = 4;
    };

    Metrics metrics() const;
    QRect titleRect() const;
    QRect valueRect() const;
    QString formatValueForCurrentState() const;
    bool refreshFormattedValue();
    void syncValueWidgetGeometry();
    void configureTimer(TimerType type, qint64 timestampMs);
    void refreshTimer(bool tick);

    QString m_title;
    double m_value = 0.0;
    int m_precision = 0;
    QString m_groupSeparator = QStringLiteral(",");
    QString m_prefix;
    QString m_suffix;
    QPointer<QWidget> m_valueWidget;
    TimerType m_timerType = TimerType::Plain;
    qint64 m_timerTimestampMs = 0;
    qint64 m_timerValueMs = 0;
    QString m_countdownFormat = QStringLiteral("HH:mm:ss");
    QString m_formattedValue;
    Formatter m_formatter;
    QTimer* m_countdownTimer = nullptr;
};
