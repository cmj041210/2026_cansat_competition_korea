#pragma once

#include <QWidget>
#include <QVector>
#include <QPointF>
#include <QString>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

class RPYPlotWidget : public QWidget {
    Q_OBJECT
public:
    explicit RPYPlotWidget(QWidget* parent = nullptr);

    void setWindowSize(int points);
    void setYRange(double minY, double maxY);
    void setAutoScale(bool on);

public slots:
    // ★ 위성 3개 RPY를 한번에 받음
    void appendRPY3(
        double rA, double pA, double yA,
        double rB, double pB, double yB,
        double rC, double pC, double yC
    );

    // 기존 호환용 (SAT-A만)
    void appendRPY(double rollDeg, double pitchDeg, double yawDeg);

private:
    // 위성별 색상
    static constexpr int NUM_SATS = 3;
    QColor m_satColors[NUM_SATS] = {
        QColor("#4fc3f7"),  // A
        QColor("#ffa726"),  // B
        QColor("#66bb6a")   // C
    };
    QString m_satNames[NUM_SATS] = { "A", "B", "C" };

    struct Plot {
        QChart*     chart  = nullptr;
        QChartView* view   = nullptr;
        QLineSeries* series[NUM_SATS] = {};   // ★ 위성별 시리즈
        QValueAxis* axisX  = nullptr;
        QValueAxis* axisY  = nullptr;
        QVector<QPointF> buffer[NUM_SATS];    // ★ 위성별 버퍼
        QString     title;
    };

    Plot makePlot(const QString& title);
    void refreshAxes();
    void pushPoint(Plot& p, int satIdx, const QPointF& pt, int maxPoints);

    Plot m_roll;
    Plot m_pitch;
    Plot m_yaw;

    double m_t = 0.0;
    double m_dt = 0.05;
    int    m_maxPoints = 200;
    double m_yMin = -180.0;
    double m_yMax =  180.0;

    bool m_autoScale = true;
};