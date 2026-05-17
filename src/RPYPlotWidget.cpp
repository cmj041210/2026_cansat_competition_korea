#include "RPYPlotWidget.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPainter>
#include <QtGlobal>

RPYPlotWidget::RPYPlotWidget(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    m_roll  = makePlot("Roll (deg)");
    m_pitch = makePlot("Pitch (deg)");
    m_yaw   = makePlot("Yaw (deg)");

    root->addWidget(m_roll.view, 1);
    root->addWidget(m_pitch.view, 1);
    root->addWidget(m_yaw.view, 1);

    refreshAxes();
}

void RPYPlotWidget::setWindowSize(int points) {
    m_maxPoints = qMax(10, points);
    refreshAxes();
}

void RPYPlotWidget::setYRange(double minY, double maxY) {
    m_yMin = minY; m_yMax = maxY;
    m_autoScale = false;
    refreshAxes();
}

void RPYPlotWidget::setAutoScale(bool on) {
    m_autoScale = on;
    refreshAxes();
}

RPYPlotWidget::Plot RPYPlotWidget::makePlot(const QString& title) {
    Plot p;
    p.title = title;

    p.chart = new QChart();
    p.chart->legend()->setVisible(true);
    p.chart->legend()->setAlignment(Qt::AlignRight);
    p.chart->legend()->setFont(QFont("Consolas", 8));
    p.chart->legend()->setLabelColor(QColor("#b0bec5"));
    p.chart->setTitle(title);
    p.chart->setMargins(QMargins(4, 4, 4, 4));

    // ★ 다크 테마 차트 배경
    p.chart->setBackgroundBrush(QBrush(QColor("#111827")));
    p.chart->setTitleBrush(QBrush(QColor("#cfd8dc")));
    p.chart->setPlotAreaBackgroundBrush(QBrush(QColor("#0d1117")));
    p.chart->setPlotAreaBackgroundVisible(true);

    p.axisX = new QValueAxis();
    p.axisY = new QValueAxis();
    p.axisX->setTitleText("t (s)");
    p.axisY->setTitleText("deg");
    p.axisX->setLabelFormat("%.1f");
    p.axisX->setTickCount(4);
    p.axisX->setMinorTickCount(0);
    p.axisY->setLabelFormat("%.1f");
    p.axisY->setTickCount(3);
    p.axisY->setMinorTickCount(0);

    // 축 스타일
    p.axisX->setLabelsColor(QColor("#78909c"));
    p.axisY->setLabelsColor(QColor("#78909c"));
    p.axisX->setTitleBrush(QBrush(QColor("#78909c")));
    p.axisY->setTitleBrush(QBrush(QColor("#78909c")));
    p.axisX->setGridLineColor(QColor("#1a2030"));
    p.axisY->setGridLineColor(QColor("#1a2030"));
    p.axisX->setLabelsFont(QFont("Consolas", 8));
    p.axisY->setLabelsFont(QFont("Consolas", 8));

    p.chart->addAxis(p.axisX, Qt::AlignBottom);
    p.chart->addAxis(p.axisY, Qt::AlignLeft);

    // ★ 위성별 3개 시리즈 생성
    for (int i = 0; i < NUM_SATS; ++i) {
        p.series[i] = new QLineSeries();
        p.series[i]->setName(m_satNames[i]);

        QPen pen(m_satColors[i]);
        pen.setWidth(2);
        p.series[i]->setPen(pen);

        p.chart->addSeries(p.series[i]);
        p.series[i]->attachAxis(p.axisX);
        p.series[i]->attachAxis(p.axisY);
    }

    p.view = new QChartView(p.chart);
    p.view->setRenderHint(QPainter::Antialiasing);
    p.view->setMinimumSize(220, 145);
    p.view->setMaximumHeight(175);
    p.view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    return p;
}

void RPYPlotWidget::refreshAxes() {
    const double tMax = m_t;
    const double tMin = qMax(0.0, tMax - m_dt * m_maxPoints);

    auto apply = [&](Plot& p) {
        p.axisX->setRange(tMin, tMax <= tMin ? (tMin + 1.0) : tMax);

        if (m_autoScale) {
            // ★ 현재 버퍼에서 min/max 계산
            double lo = 1e9, hi = -1e9;
            for (int s = 0; s < NUM_SATS; ++s) {
                for (const auto& pt : p.buffer[s]) {
                    if (pt.y() < lo) lo = pt.y();
                    if (pt.y() > hi) hi = pt.y();
                }
            }
            if (lo >= hi) { lo = -10; hi = 10; }
            double margin = (hi - lo) * 0.15;
            if (margin < 2.0) margin = 2.0;
            p.axisY->setRange(lo - margin, hi + margin);
        } else {
            p.axisY->setRange(m_yMin, m_yMax);
        }
    };

    apply(m_roll);
    apply(m_pitch);
    apply(m_yaw);
}

void RPYPlotWidget::pushPoint(Plot& p, int satIdx, const QPointF& pt, int maxPoints) {
    if (satIdx < 0 || satIdx >= NUM_SATS) return;

    p.buffer[satIdx].push_back(pt);
    if (p.buffer[satIdx].size() > maxPoints) {
        p.buffer[satIdx].erase(
            p.buffer[satIdx].begin(),
            p.buffer[satIdx].begin() + (p.buffer[satIdx].size() - maxPoints)
        );
    }
    p.series[satIdx]->replace(p.buffer[satIdx]);
}

void RPYPlotWidget::appendRPY3(
    double rA, double pA, double yA,
    double rB, double pB, double yB,
    double rC, double pC, double yC)
{
    m_t += m_dt;
    QPointF tPt(m_t, 0);

    // SAT-A (idx 0)
    pushPoint(m_roll,  0, QPointF(m_t, rA), m_maxPoints);
    pushPoint(m_pitch, 0, QPointF(m_t, pA), m_maxPoints);
    pushPoint(m_yaw,   0, QPointF(m_t, yA), m_maxPoints);

    // SAT-B (idx 1)
    pushPoint(m_roll,  1, QPointF(m_t, rB), m_maxPoints);
    pushPoint(m_pitch, 1, QPointF(m_t, pB), m_maxPoints);
    pushPoint(m_yaw,   1, QPointF(m_t, yB), m_maxPoints);

    // SAT-C (idx 2)
    pushPoint(m_roll,  2, QPointF(m_t, rC), m_maxPoints);
    pushPoint(m_pitch, 2, QPointF(m_t, pC), m_maxPoints);
    pushPoint(m_yaw,   2, QPointF(m_t, yC), m_maxPoints);

    refreshAxes();
}

// 기존 호환 (SAT-A만)
void RPYPlotWidget::appendRPY(double rollDeg, double pitchDeg, double yawDeg) {
    appendRPY3(rollDeg, pitchDeg, yawDeg, 0, 0, 0, 0, 0, 0);
}
