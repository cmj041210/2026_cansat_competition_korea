#pragma once
#include <QWidget>
#include <QLabel>
#include <QElapsedTimer>
#include "SatelliteData.h"

class StatusBarWidget : public QWidget {
    Q_OBJECT
public:
    explicit StatusBarWidget(QWidget* parent = nullptr);

    void updateFromTelemetry(const SatTelemetry sat[3]);
    void setRecording(bool on, const QString& filename = {});
    void setMode(const QString& mode);         // "LIVE", "REPLAY"
    void setAlarmCounts(int crit, int warn, int info);

private:
    QLabel* m_timer   = nullptr;
    QLabel* m_rssi    = nullptr;
    QLabel* m_alarm   = nullptr;
    QLabel* m_rec     = nullptr;
    QLabel* m_mode    = nullptr;

    QElapsedTimer m_elapsed;
    int m_alarmCrit = 0, m_alarmWarn = 0, m_alarmInfo = 0;
    bool m_recording = false;
    QString m_recFile;
    QString m_modeStr = "LIVE";

    void refresh();
};
