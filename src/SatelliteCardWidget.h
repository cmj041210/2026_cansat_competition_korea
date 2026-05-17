#pragma once
#include <QFrame>
#include <QLabel>
#include "SatelliteData.h"

class SatelliteCardWidget : public QFrame {
    Q_OBJECT
public:
    explicit SatelliteCardWidget(const QString& satId, const QColor& color, QWidget* parent = nullptr);

    void update(const SatTelemetry& t);

private:
    QString m_satId;
    QColor  m_color;

    // Header
    QLabel* m_titleLabel  = nullptr;
    QLabel* m_statusDots  = nullptr;

    // Status line
    QLabel* m_statusLine  = nullptr;
    QLabel* m_pingLine    = nullptr;

    // Telemetry values
    QLabel* m_altValue    = nullptr;
    QLabel* m_vspValue    = nullptr;
    QLabel* m_battValue   = nullptr;
    QLabel* m_currValue   = nullptr;
    QLabel* m_gpsValue    = nullptr;
    QLabel* m_hdopValue   = nullptr;

    void setupUI();
    QString linkStatusText(LinkStatus s, double staleSec) const;
    QString linkStatusColor(LinkStatus s) const;
};
