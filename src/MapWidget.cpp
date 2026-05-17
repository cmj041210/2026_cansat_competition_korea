#include "MapWidget.h"

#include <QVBoxLayout>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QDebug>

#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineSettings>

MapWidget::MapWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_view = new QWebEngineView(this);
    layout->addWidget(m_view);

    // exe 위치 기준으로 assets/map.html 로드
    const QString path = QCoreApplication::applicationDirPath() + "/assets/map.html";
    qDebug() << "map path =" << path << "exists=" << QFileInfo::exists(path);

    m_view->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
    m_view->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true);
    m_view->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, true);

    m_view->load(QUrl::fromLocalFile(path));

    connect(m_view, &QWebEngineView::loadFinished, this, [this](bool ok) {
        qDebug() << "Map loadFinished ok=" << ok;
        m_loaded = ok;
        if (m_loaded) flushCached();
    });

    connect(m_view->page(), &QWebEnginePage::renderProcessTerminated,
            this, [](QWebEnginePage::RenderProcessTerminationStatus st, int code) {
        qDebug() << "WebEngine renderProcessTerminated status=" << st << "code=" << code;
    });
}

void MapWidget::setSatPosition(int idx, double lat, double lon) {
    if (idx < 0 || idx > 2) return;
    m_satLat[idx] = lat;
    m_satLon[idx] = lon;

    if (!m_loaded) return;

    runJS(QString("window.updateSat(%1, %2, %3);")
        .arg(idx).arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6));
}

void MapWidget::followSat(int idx) {
    if (idx < 0 || idx > 2) return;
    runJS(QString("window.followSat(%1);").arg(idx));
}

void MapWidget::setDropZone(double lat, double lon) {
    runJS(QString("window.setDropZone(%1, %2);").arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6));
}

void MapWidget::setGroundStation(double lat, double lon) {
    runJS(QString("window.setGroundStation(%1, %2);").arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6));
}

void MapWidget::runJS(const QString& js) {
    if (m_loaded && m_view && m_view->page()) {
        m_view->page()->runJavaScript(js);
    }
}

void MapWidget::flushCached() {
    for (int i = 0; i < 3; ++i) {
        runJS(QString("window.updateSat(%1, %2, %3);")
            .arg(i).arg(m_satLat[i], 0, 'f', 6).arg(m_satLon[i], 0, 'f', 6));
    }
}
