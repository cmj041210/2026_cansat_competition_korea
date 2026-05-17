#include "StatusBarWidget.h"
#include <QHBoxLayout>
#include <QTime>

StatusBarWidget::StatusBarWidget(QWidget* parent) : QWidget(parent) {
    setFixedHeight(32);
    setStyleSheet(
        "StatusBarWidget { background: #1a1f2e; border-bottom: 1px solid #2a3040; }"
        "QLabel { color: #b0bec5; font-family: 'Consolas','Courier New',monospace; font-size: 12px; }"
    );

    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(12, 0, 12, 0);
    lay->setSpacing(20);

    m_timer = new QLabel("T+ 00:00:00");
    m_timer->setStyleSheet("color: #ffffff; font-weight: bold;");
    lay->addWidget(m_timer);

    m_rssi = new QLabel("RSSI: A --dB  B --dB  C --dB");
    lay->addWidget(m_rssi);

    m_alarm = new QLabel("Alarm: 0 / 0 / 0");
    lay->addWidget(m_alarm);

    lay->addStretch();

    m_rec = new QLabel();
    m_rec->setStyleSheet("color: #ff5252; font-weight: bold;");
    lay->addWidget(m_rec);

    m_mode = new QLabel("MODE: LIVE");
    m_mode->setStyleSheet("color: #69f0ae; font-weight: bold;");
    lay->addWidget(m_mode);

    m_elapsed.start();
}

void StatusBarWidget::updateFromTelemetry(const SatTelemetry sat[3]) {
    // Timer
    qint64 ms = m_elapsed.elapsed();
    int sec = (int)(ms / 1000) % 60;
    int min = (int)(ms / 60000) % 60;
    int hr  = (int)(ms / 3600000);
    m_timer->setText(QString("T+ %1:%2:%3")
        .arg(hr,  2, 10, QChar('0'))
        .arg(min, 2, 10, QChar('0'))
        .arg(sec, 2, 10, QChar('0')));

    // RSSI
    m_rssi->setText(QString("RSSI: A %1dB  B %2dB  C %3dB")
        .arg(sat[0].rssi_dBm, 4).arg(sat[1].rssi_dBm, 4).arg(sat[2].rssi_dBm, 4));

    refresh();
}

void StatusBarWidget::setRecording(bool on, const QString& filename) {
    m_recording = on;
    m_recFile = filename;
    refresh();
}

void StatusBarWidget::setMode(const QString& mode) {
    m_modeStr = mode;
    refresh();
}

void StatusBarWidget::setAlarmCounts(int crit, int warn, int info) {
    m_alarmCrit = crit; m_alarmWarn = warn; m_alarmInfo = info;
    refresh();
}

void StatusBarWidget::refresh() {
    // Alarm
    m_alarm->setText(QString("Alarm: %1 / %2 / %3")
        .arg(m_alarmCrit).arg(m_alarmWarn).arg(m_alarmInfo));
    if (m_alarmCrit > 0)
        m_alarm->setStyleSheet("color: #ff5252;");
    else if (m_alarmWarn > 0)
        m_alarm->setStyleSheet("color: #ffc107;");
    else
        m_alarm->setStyleSheet("color: #b0bec5;");

    // Rec
    if (m_recording)
        m_rec->setText(QString::fromUtf8("● REC: ") + m_recFile);
    else
        m_rec->setText("");

    // Mode
    m_mode->setText("MODE: " + m_modeStr);
    if (m_modeStr == "LIVE")
        m_mode->setStyleSheet("color: #69f0ae; font-weight: bold;");
    else
        m_mode->setStyleSheet("color: #ffc107; font-weight: bold;");
}
