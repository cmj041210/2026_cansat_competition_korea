#pragma once
#include <QMainWindow>
#include <QFileSystemWatcher>
#include <QByteArray>
#include <QElapsedTimer>
#include "SatelliteData.h"

class QTimer;
class QTabWidget;
class QLabel;
class QComboBox;
class QPushButton;
class QSocketNotifier;
class AttitudeWindow;
class MapWidget;
class RPYPlotWidget;
class StatusBarWidget;
class SatelliteCardWidget;
class FormationStatusWidget;
class EventLogWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onTick();
    void onSerialReadyRead();
    void onRefreshSerialPorts();
    void onSerialPortSelected(int index);

private:
    // ── 상단 상태바 ──
    StatusBarWidget* m_statusBar = nullptr;

    // ── 메인 화면 탭: Satellite / Mapping ──
    QTabWidget* m_missionTabs = nullptr;

    // ── Satellite 화면 좌측: Formation + 지도 ──
    MapWidget*             m_map       = nullptr;
    FormationStatusWidget* m_formation = nullptr;

    // ── Satellite 화면 중앙: 위성 카드 + RPY 그래프 ──
    SatelliteCardWidget* m_cards[3] = {};

    // ── 우측: 3D 자세 x3 + RPY 수치 + EventLog ──
    AttitudeWindow* m_attWin[3] = {};
    QWidget*        m_attContainer[3] = {};
    QLabel*         m_rpyLabels[3] = {};   // RPY 텍스트 표시
    EventLogWidget* m_eventLog = nullptr;

    // ── RPYPlot (Plots 탭 내부 또는 별도) ──
    RPYPlotWidget* m_rpyPlot = nullptr;

    // ── 데이터 ──
    SatTelemetry  m_sat[3];
    FormationInfo m_formInfo;

    // ── 타이머 ──
    QTimer* m_timer = nullptr;

    // ── LoRa Mesh Serial ──
    int m_serialFd = -1;
    QSocketNotifier* m_serialNotifier = nullptr;
    QByteArray   m_serialBuffer;
    QElapsedTimer m_meshClock;
    qint64 m_lastPingMs[3] = {-1, -1, -1};
    QComboBox* m_serialPortCombo = nullptr;
    QPushButton* m_serialRefreshButton = nullptr;

    QFileSystemWatcher* m_styleWatcher = nullptr; 

    // ── 헬퍼 ──
    void buildUI();
    QWidget* buildSerialPortBar();
    QWidget* buildSatellitePage();
    QWidget* buildMappingPage();
    QWidget* buildLeftPanel();
    QWidget* buildCenterPanel();
    QWidget* buildRightPanel();
    void initLoRaMeshTestState();
    void appendInitialSerialLog();
    void setupSerialPort();
    QStringList findSerialPorts() const;
    void refreshSerialPortList(bool openSelected);
    void openSelectedSerialPort();
    bool openSerialPort(const QString& portPath);
    void closeSerialPort();
    void handleSerialLine(const QString& line);
    bool parseTelemetryLine(const QString& line);
    void markSatPing(int satIdx);
    int satIndexFromToken(const QString& token) const;
    int satIndexFromLine(const QString& line) const;
    void appendSerialLog(const QString& tag, const QColor& color, const QString& message);
    void pushToUI();
};
