#pragma once
#include <QString>
#include <QColor>
#include <QVector>
#include <QPointF>
#include <QDateTime>

// ── 위성 상태 열거형 ──
enum class LinkStatus { Connected, LowBattery, Stale, Disconnected };
enum class MissionPhase { Boot, Ascent, Descent, Landed, Recovery };

// ── 단일 위성 텔레메트리 구조체 ──
struct SatTelemetry {
    // Identity
    QString id;          // "SAT-A", "SAT-B", "SAT-C"
    QColor  color;       // 파랑, 주황, 초록

    // Link
    LinkStatus link = LinkStatus::Disconnected;
    int    rssi_dBm = -100;
    double staleSec = 0.0;
    double pingSecAgo = 0.0;
    bool   hasTelemetry = false;

    // IMU / Attitude
    double roll  = 0.0;
    double pitch = 0.0;
    double yaw   = 0.0;
    double qw = 1, qx = 0, qy = 0, qz = 0;

    // GPS
    double lat = 0.0, lon = 0.0, alt = 0.0;
    double vSpeed = 0.0;        // vertical speed m/s
    double hSpeed = 0.0;        // horizontal speed m/s
    int    gpsFix = 0;          // # satellites
    double hdop   = 99.0;
    bool   hasGpsFix = false;

    // ENV
    double temp = 0.0;          // °C
    double humidity = 0.0;      // %
    double pressure = 0.0;      // hPa

    // Power
    double battV   = 0.0;
    double currMA  = 0.0;

    // State
    MissionPhase phase = MissionPhase::Boot;

    // GPS trail (최근 N개 좌표)
    QVector<QPointF> trail;     // (lon, lat)
};

// ── Formation 계산 결과 ──
struct FormationInfo {
    double distAB = 0, distAC = 0, distBC = 0;
    double centroidLat = 0, centroidLon = 0;
    double syncDtA = 0, syncDtB = 0, syncDtC = 0;
};

// ── 이벤트 로그 항목 ──
struct EventEntry {
    QDateTime   time;
    QString     satId;
    QColor      satColor;
    QString     message;
};
