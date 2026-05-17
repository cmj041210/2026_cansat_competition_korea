#pragma once
#include <QWidget>

class QWebEngineView;

class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(QWidget* parent = nullptr);

    // 각 위성 위치 갱신 (idx: 0=A, 1=B, 2=C)
    void setSatPosition(int idx, double lat, double lon);

    // 지도 카메라를 특정 위성에 Follow
    void followSat(int idx);

    // Drop Zone 마커 설정
    void setDropZone(double lat, double lon);

    // Ground Station 마커 설정
    void setGroundStation(double lat, double lon);

private:
    QWebEngineView* m_view = nullptr;
    bool m_loaded = false;

    // 캐시 (로딩 전 호출 대비)
    double m_satLat[3] = {0, 0, 0};
    double m_satLon[3] = {0, 0, 0};

    void runJS(const QString& js);
    void flushCached();
};
