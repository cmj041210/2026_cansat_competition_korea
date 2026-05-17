#include "MainWindow.h"
#include "StatusBarWidget.h"
#include "SatelliteCardWidget.h"
#include "FormationStatusWidget.h"
#include "EventLogWidget.h"
#include "AttitudeWindow.h"
#include "MapWidget.h"
#include "RPYPlotWidget.h"

#include <QSplitter>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QComboBox>
#include <QTimer>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QApplication>
#include <QFileSystemWatcher>
#include <QDir>
#include <QLayout>
#include <QSocketNotifier>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

// ── 위성 색상 정의 ──
static const QColor SAT_COLORS[3] = {
    QColor("#4fc3f7"),  // SAT-A: 파랑
    QColor("#ffa726"),  // SAT-B: 주황
    QColor("#66bb6a")   // SAT-C: 초록
};
static const QString SAT_NAMES[3] = { "SAT-A", "SAT-B", "SAT-C" };

// ── 패널 타이틀 감싸기 헬퍼 ──
static QWidget* wrapPanel(const QString& title, QWidget* body) {
    auto* w = new QWidget;
    auto* layout = new QVBoxLayout(w);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(4);

    auto* lbl = new QLabel(title);
    lbl->setStyleSheet("color: #ffffff; font-weight: 600; font-size: 13px;");
    layout->addWidget(lbl, 0);

    layout->addWidget(body, 1);
    body->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    return w;
}

// ─────────────────────────────────────────────
//  생성자
// ─────────────────────────────────────────────
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Cansat Ground Station — Cluster Mission");
    resize(1400, 900);

    // 전체 다크 테마
    setStyleSheet(
        "QMainWindow { background: #0d1117; }"
        "QSplitter { background: #0d1117; }"
        "QSplitter::handle { background: #1a2030; width: 2px; }"
        "QTabWidget::pane { border: 1px solid #2a3040; background: #111827; }"
        "QTabBar::tab {"
        "  background: #1a2030; color: #78909c; padding: 6px 16px;"
        "  border: 1px solid #2a3040; border-bottom: none; border-radius: 4px 4px 0 0;"
        "}"
        "QTabBar::tab:selected { background: #111827; color: #ffffff; }"
    );

    // 위성 기본 데이터 초기화
    for (int i = 0; i < 3; ++i) {
        m_sat[i].id    = SAT_NAMES[i];
        m_sat[i].color = SAT_COLORS[i];
    }

    buildUI();
    initLoRaMeshTestState();
    appendInitialSerialLog();
    setupSerialPort();
    pushToUI();

    // Timer (10 Hz)
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::onTick);
    m_timer->start(100);

    // ★ QSS 핫 리로드 — 스타일시트 수정하면 빌드 없이 즉시 반영
    m_styleWatcher = new QFileSystemWatcher(this);
    QString qssPath = QCoreApplication::applicationDirPath() + "/assets/darktheme.qss";
    m_styleWatcher->addPath(qssPath);
    connect(m_styleWatcher, &QFileSystemWatcher::fileChanged, this, [this, qssPath]() {
        QFile f(qssPath);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qApp->setStyleSheet(f.readAll());
            f.close();
            qDebug() << "[HOT RELOAD] QSS reloaded";
        }
        // 일부 에디터가 파일을 삭제 후 재생성하므로 다시 watch
        if (!m_styleWatcher->files().contains(qssPath))
            m_styleWatcher->addPath(qssPath);
    });
}

MainWindow::~MainWindow() {
    closeSerialPort();
}

// ─────────────────────────────────────────────
//  UI 구축
// ─────────────────────────────────────────────
void MainWindow::buildUI() {
    auto* centralWidget = new QWidget;
    auto* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 상단 상태바
    m_statusBar = new StatusBarWidget;
    m_statusBar->setRecording(true, "log_20240424");
    mainLayout->addWidget(m_statusBar);
    if (auto* statusLayout = m_statusBar->layout()) {
        statusLayout->addWidget(buildSerialPortBar());
    }

    m_missionTabs = new QTabWidget;
    m_missionTabs->setObjectName("MissionTabs");
    m_missionTabs->addTab(buildSatellitePage(), "Satellite");
    m_missionTabs->addTab(buildMappingPage(), "Mapping");
    mainLayout->addWidget(m_missionTabs, 1);

    setCentralWidget(centralWidget);
}

QWidget* MainWindow::buildSerialPortBar() {
    auto* bar = new QWidget;
    bar->setFixedHeight(28);
    bar->setStyleSheet(
        "QWidget { background: transparent; }"
        "QLabel { color: #b0bec5; font-size: 12px; }"
        "QComboBox {"
        "  background: #141b2b; color: #dbe7ee; border: 1px solid #2a3040;"
        "  border-radius: 4px; padding: 2px 8px;"
        "}"
        "QPushButton {"
        "  background: #24304d; color: #dbe7ee; border: 1px solid #3a4565;"
        "  border-radius: 4px; padding: 2px 10px;"
        "}"
        "QPushButton:hover { background: #304068; }"
    );

    auto* lay = new QHBoxLayout(bar);
    lay->setContentsMargins(0, 2, 0, 2);
    lay->setSpacing(8);

    auto* label = new QLabel("Serial Port");
    lay->addWidget(label);

    m_serialPortCombo = new QComboBox;
    m_serialPortCombo->setMinimumWidth(220);
    m_serialPortCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    lay->addWidget(m_serialPortCombo);

    m_serialRefreshButton = new QPushButton("Refresh");
    lay->addWidget(m_serialRefreshButton);

    connect(m_serialRefreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshSerialPorts);
    connect(m_serialPortCombo, QOverload<int>::of(&QComboBox::activated),
            this, &MainWindow::onSerialPortSelected);

    return bar;
}

QWidget* MainWindow::buildSatellitePage() {
    auto* splitter = new QSplitter(Qt::Horizontal);

    splitter->addWidget(buildLeftPanel());
    splitter->addWidget(buildCenterPanel());
    splitter->addWidget(buildRightPanel());

    splitter->widget(0)->setMinimumWidth(280);
    splitter->widget(1)->setMinimumWidth(320);
    splitter->widget(2)->setMinimumWidth(280);
    splitter->setChildrenCollapsible(false);
    
    splitter->setStretchFactor(0, 3);  // 지도 넓게
    splitter->setStretchFactor(1, 4);  // 중앙 텔레메트리/가로 그래프
    splitter->setStretchFactor(2, 3);  // 우측 자세+로그
    splitter->setSizes({520, 700, 520});

    return splitter;
}

QWidget* MainWindow::buildMappingPage() {
    auto* page = new QWidget;
    auto* root = new QHBoxLayout(page);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(8);

    auto* leftPanel = new QFrame;
    leftPanel->setObjectName("MappingSidePanel");
    leftPanel->setStyleSheet(
        "QFrame#MappingSidePanel { background: #141b2b; border: 1px solid #2a3040; border-radius: 6px; }"
        "QLabel { color: #cfd8dc; }"
        "QPushButton { background: #24304d; color: #dbe7ee; border: 1px solid #3a4565; border-radius: 4px; padding: 7px 10px; }"
        "QPushButton:hover { background: #304068; }"
    );
    leftPanel->setMinimumWidth(280);
    leftPanel->setMaximumWidth(360);
    auto* leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(14, 12, 14, 12);
    leftLay->setSpacing(10);

    auto* mappingTitle = new QLabel("Mapping Control");
    mappingTitle->setStyleSheet("font-size: 16px; font-weight: 700; color: #ffffff;");
    leftLay->addWidget(mappingTitle);

    const QString infoStyle =
        "background: #0d1117; border: 1px solid #24304d; border-radius: 4px;"
        "padding: 8px; font-family: 'Consolas','Courier New',monospace; font-size: 12px;";

    auto* missionInfo = new QLabel(
        "Mode: Standby\n"
        "Input: SAT-A/B/C camera stream\n"
        "Pose source: GNSS + IMU + UWB\n"
        "Output: sparse point cloud");
    missionInfo->setStyleSheet(infoStyle);
    leftLay->addWidget(missionInfo);

    auto* btnStart = new QPushButton("Start Mapping");
    auto* btnPause = new QPushButton("Pause");
    auto* btnExport = new QPushButton("Export Map");
    leftLay->addWidget(btnStart);
    leftLay->addWidget(btnPause);
    leftLay->addWidget(btnExport);

    auto* quality = new QLabel(
        "Coverage:  0.0 %\n"
        "Keyframes: 0\n"
        "Points:    0\n"
        "Loop:      Waiting");
    quality->setStyleSheet(infoStyle);
    leftLay->addWidget(quality);
    leftLay->addStretch();

    auto* workArea = new QWidget;
    auto* workLay = new QVBoxLayout(workArea);
    workLay->setContentsMargins(0, 0, 0, 0);
    workLay->setSpacing(8);

    auto* mapViewport = new QFrame;
    mapViewport->setObjectName("MappingViewport");
    mapViewport->setStyleSheet(
        "QFrame#MappingViewport { background: #080d14; border: 1px solid #2a3040; border-radius: 6px; }"
        "QLabel { color: #b0bec5; }"
    );
    auto* viewportLay = new QVBoxLayout(mapViewport);
    viewportLay->setContentsMargins(18, 16, 18, 16);
    viewportLay->setSpacing(8);

    auto* viewportTitle = new QLabel("3D Mapping Workspace");
    viewportTitle->setStyleSheet("font-size: 18px; font-weight: 700; color: #ffffff;");
    viewportLay->addWidget(viewportTitle);

    auto* viewportBody = new QLabel("Point cloud / textured reconstruction viewport");
    viewportBody->setAlignment(Qt::AlignCenter);
    viewportBody->setStyleSheet(
        "background: #0b111c; border: 1px dashed #3a4565; border-radius: 6px;"
        "font-size: 15px; color: #78909c;"
    );
    viewportLay->addWidget(viewportBody, 1);
    workLay->addWidget(mapViewport, 4);

    auto* bottomGrid = new QWidget;
    auto* grid = new QGridLayout(bottomGrid);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(8);

    auto makeMappingBox = [](const QString& title, const QString& value) {
        auto* box = new QFrame;
        box->setStyleSheet(
            "QFrame { background: #141b2b; border: 1px solid #2a3040; border-radius: 6px; }"
            "QLabel { color: #cfd8dc; }"
        );
        auto* lay = new QVBoxLayout(box);
        lay->setContentsMargins(12, 10, 12, 10);
        auto* t = new QLabel(title);
        t->setStyleSheet("font-size: 12px; color: #78909c;");
        auto* v = new QLabel(value);
        v->setStyleSheet("font-size: 18px; font-weight: 700; color: #ffffff;");
        lay->addWidget(t);
        lay->addWidget(v);
        return box;
    };

    grid->addWidget(makeMappingBox("Baseline", "A-B 186.7 m"), 0, 0);
    grid->addWidget(makeMappingBox("Image Sync", "0.6 s max"), 0, 1);
    grid->addWidget(makeMappingBox("Pose Quality", "Waiting"), 0, 2);
    grid->addWidget(makeMappingBox("Map Scale", "1.00 x"), 0, 3);
    workLay->addWidget(bottomGrid, 1);

    root->addWidget(leftPanel);
    root->addWidget(workArea, 1);
    return page;
}

// ── 좌측: 지도 + Formation ──
QWidget* MainWindow::buildLeftPanel() {
    auto* panel = new QWidget;
    auto* lay = new QVBoxLayout(panel);
    lay->setContentsMargins(4, 4, 4, 4);
    lay->setSpacing(4);

    m_formation = new FormationStatusWidget;
    lay->addWidget(m_formation, 1);

    m_map = new MapWidget;
    lay->addWidget(wrapPanel("Map", m_map), 4);

    return panel;
}

// ── 중앙: 위성 카드 + RPY 그래프 ──
QWidget* MainWindow::buildCenterPanel() {
    auto* panel = new QWidget;
    auto* lay = new QVBoxLayout(panel);
    lay->setContentsMargins(4, 4, 4, 4);
    lay->setSpacing(6);

    auto* cardsRow = new QHBoxLayout;
    cardsRow->setSpacing(6);
    for (int i = 0; i < 3; ++i) {
        m_cards[i] = new SatelliteCardWidget(SAT_NAMES[i], SAT_COLORS[i]);
        cardsRow->addWidget(m_cards[i], 1);
    }

    auto* cardsWidget = new QWidget;
    cardsWidget->setLayout(cardsRow);
    lay->addWidget(wrapPanel("Satellite Telemetry", cardsWidget), 1);

    m_rpyPlot = new RPYPlotWidget;
    m_rpyPlot->setWindowSize(200);
    auto* rpyPanel = wrapPanel("RPY Timeline", m_rpyPlot);
    rpyPanel->setMinimumHeight(470);
    lay->addWidget(rpyPanel, 2);

    return panel;
}

// ── 우측: 3D 자세 x3 + RPY 값 + Event Log ──
QWidget* MainWindow::buildRightPanel() {
    auto* panel = new QWidget;
    auto* lay = new QVBoxLayout(panel);
    lay->setContentsMargins(4, 4, 4, 4);
    lay->setSpacing(6);

    // 3D 큐브 3개 가로 배치
    auto* cubeRow = new QHBoxLayout;
    cubeRow->setSpacing(6);

    for (int i = 0; i < 3; ++i) {
        auto* colLay = new QVBoxLayout;
        colLay->setSpacing(2);

        m_attWin[i] = new AttitudeWindow;
        m_attWin[i]->setBodyColor(SAT_COLORS[i]);
        m_attWin[i]->setLabel(SAT_NAMES[i]);

        auto* glContainer = QWidget::createWindowContainer(m_attWin[i]);
        glContainer->setMinimumSize(100, 100);
        glContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        m_attContainer[i] = new QWidget;
        auto* aLay = new QVBoxLayout(m_attContainer[i]);
        aLay->setContentsMargins(0, 0, 0, 0);
        aLay->addWidget(glContainer);
        m_attContainer[i]->setMinimumSize(100, 100);

        colLay->addWidget(m_attContainer[i], 1);

        // 위성 이름 라벨
        auto* nameLbl = new QLabel(SAT_NAMES[i]);
        nameLbl->setAlignment(Qt::AlignCenter);
        nameLbl->setStyleSheet(QString("color: %1; font-weight: bold; font-size: 13px;")
            .arg(SAT_COLORS[i].name()));
        colLay->addWidget(nameLbl);

        cubeRow->addLayout(colLay, 1);
    }

    auto* cubeWrapper = new QWidget;
    cubeWrapper->setLayout(cubeRow);
    lay->addWidget(wrapPanel("Attitude (3D)", cubeWrapper), 3);

    // RPY 수치 표시 (위성별 3행)
    auto* rpyRow = new QHBoxLayout;
    rpyRow->setSpacing(10);

    for (int i = 0; i < 3; ++i) {
        m_rpyLabels[i] = new QLabel("R: 0.0°\nP: 0.0°\nY: 0.0°");
        m_rpyLabels[i]->setStyleSheet(QString(
            "color: %1; font-family: 'Consolas','Courier New',monospace; font-size: 11px;"
            "line-height: 125%;"
        ).arg(SAT_COLORS[i].name()));
        m_rpyLabels[i]->setAlignment(Qt::AlignCenter);
        m_rpyLabels[i]->setMinimumHeight(48);
        rpyRow->addWidget(m_rpyLabels[i], 1);
    }
    auto* rpyWidget = new QWidget;
    rpyWidget->setLayout(rpyRow);
    lay->addWidget(rpyWidget, 0);

    // Event Log
    m_eventLog = new EventLogWidget;
    lay->addWidget(m_eventLog, 2);

    return panel;
}

// ─────────────────────────────────────────────
//  Tick (10 Hz)
// ─────────────────────────────────────────────
void MainWindow::onTick() {
    for (int i = 0; i < 3; ++i) {
        if (m_lastPingMs[i] < 0) {
            m_sat[i].pingSecAgo = 0.0;
            continue;
        }

        const double ageSec = (m_meshClock.elapsed() - m_lastPingMs[i]) / 1000.0;
        m_sat[i].pingSecAgo = ageSec;
        m_sat[i].link = (ageSec <= 20.0) ? LinkStatus::Connected : LinkStatus::Stale;
        m_sat[i].staleSec = (ageSec <= 20.0) ? 0.0 : ageSec;
    }

    pushToUI();
}

void MainWindow::onSerialReadyRead() {
    if (m_serialFd < 0) return;

    char buf[512];
    while (true) {
        const ssize_t n = ::read(m_serialFd, buf, sizeof(buf));
        if (n > 0) {
            m_serialBuffer.append(buf, static_cast<int>(n));
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            break;
        if (n < 0)
            appendSerialLog("SERIAL", QColor("#ff5252"), QString("Read error: %1").arg(std::strerror(errno)));
        break;
    }

    while (true) {
        int newlineIdx = m_serialBuffer.indexOf('\n');
        if (newlineIdx < 0)
            newlineIdx = m_serialBuffer.indexOf('\r');
        if (newlineIdx < 0)
            break;

        QByteArray lineBytes = m_serialBuffer.left(newlineIdx);
        m_serialBuffer.remove(0, newlineIdx + 1);

        const QString line = QString::fromUtf8(lineBytes).trimmed();
        if (!line.isEmpty())
            handleSerialLine(line);
    }
}

void MainWindow::onRefreshSerialPorts() {
    refreshSerialPortList(true);
}

void MainWindow::onSerialPortSelected(int index) {
    if (index < 0)
        return;
    openSelectedSerialPort();
}

// ─────────────────────────────────────────────
//  LoRa Mesh 연결 검증용 기본 상태
// ─────────────────────────────────────────────
void MainWindow::initLoRaMeshTestState() {
    m_meshClock.start();

    for (int i = 0; i < 3; ++i) {
        auto& s = m_sat[i];
        s.link = LinkStatus::Disconnected;
        s.staleSec = 0.0;
        s.pingSecAgo = 0.0;
        s.hasTelemetry = false;
        s.rssi_dBm = -100;
        s.roll = 0.0;
        s.pitch = 0.0;
        s.yaw = 0.0;
        s.lat = 0.0;
        s.lon = 0.0;
    }

    m_formInfo = {};
}

void MainWindow::appendInitialSerialLog() {
    if (!m_eventLog) return;

    m_eventLog->clear();
    appendSerialLog("SERIAL", QColor("#b0bec5"), "LoRa mesh serial backend starting");
}

void MainWindow::setupSerialPort() {
    refreshSerialPortList(false);
}

QStringList MainWindow::findSerialPorts() const {
    const QStringList patterns = {
        "cu.usbserial*", "cu.wchusbserial*", "cu.usbmodem*", "cu.SLAB_USBtoUART*",
        "tty.usbserial*", "tty.wchusbserial*", "tty.usbmodem*", "tty.SLAB_USBtoUART*"
    };

    QStringList candidates;
    QDir devDir("/dev");
    for (const QString& pattern : patterns) {
        const auto entries = devDir.entryList({pattern}, QDir::System | QDir::Files, QDir::Name);
        for (const QString& entry : entries)
            candidates << "/dev/" + entry;
    }
    candidates.removeDuplicates();
    candidates.sort();
    return candidates;
}

void MainWindow::refreshSerialPortList(bool openSelected) {
    const QString previous = m_serialPortCombo ? m_serialPortCombo->currentData().toString() : QString();
    const QStringList candidates = findSerialPorts();

    if (m_serialPortCombo) {
        m_serialPortCombo->blockSignals(true);
        m_serialPortCombo->clear();
        for (const QString& port : candidates) {
            m_serialPortCombo->addItem(QFileInfo(port).fileName(), port);
        }

        int selectedIndex = previous.isEmpty() ? 0 : m_serialPortCombo->findData(previous);
        if (selectedIndex < 0)
            selectedIndex = 0;
        if (m_serialPortCombo->count() > 0)
            m_serialPortCombo->setCurrentIndex(selectedIndex);
        m_serialPortCombo->blockSignals(false);
    }

    if (candidates.isEmpty()) {
        closeSerialPort();
        appendSerialLog("SERIAL", QColor("#ffc107"), "No serial ports found");
        return;
    }

    appendSerialLog("SERIAL", QColor("#b0bec5"),
        QString("Found %1 serial port(s)").arg(candidates.size()));

    if (openSelected)
        openSelectedSerialPort();
}

void MainWindow::openSelectedSerialPort() {
    if (!m_serialPortCombo || m_serialPortCombo->currentIndex() < 0) {
        appendSerialLog("SERIAL", QColor("#ffc107"), "No serial port selected");
        return;
    }

    const QString selected = m_serialPortCombo->currentData().toString();
    if (selected.isEmpty()) {
        appendSerialLog("SERIAL", QColor("#ffc107"), "No serial port selected");
        return;
    }

    openSerialPort(selected);
}

bool MainWindow::openSerialPort(const QString& portPath) {
    closeSerialPort();
    m_serialBuffer.clear();

    m_serialFd = ::open(portPath.toUtf8().constData(), O_RDONLY | O_NOCTTY | O_NONBLOCK);
    if (m_serialFd < 0) {
        appendSerialLog("SERIAL", QColor("#ff5252"),
            QString("Open failed: %1 (%2)").arg(portPath, std::strerror(errno)));
        return false;
    }

    termios tty {};
    if (tcgetattr(m_serialFd, &tty) != 0) {
        appendSerialLog("SERIAL", QColor("#ff5252"), QString("tcgetattr failed: %1").arg(std::strerror(errno)));
        ::close(m_serialFd);
        m_serialFd = -1;
        return false;
    }

    cfmakeraw(&tty);
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_cflag &= ~CRTSCTS;

    if (tcsetattr(m_serialFd, TCSANOW, &tty) != 0) {
        appendSerialLog("SERIAL", QColor("#ff5252"), QString("tcsetattr failed: %1").arg(std::strerror(errno)));
        ::close(m_serialFd);
        m_serialFd = -1;
        return false;
    }

    m_serialNotifier = new QSocketNotifier(m_serialFd, QSocketNotifier::Read, this);
    connect(m_serialNotifier, &QSocketNotifier::activated, this, &MainWindow::onSerialReadyRead);

    appendSerialLog("SERIAL", QColor("#69f0ae"), QString("Opened %1 @ 115200").arg(portPath));
    return true;
}

void MainWindow::closeSerialPort() {
    if (m_serialNotifier) {
        m_serialNotifier->setEnabled(false);
        m_serialNotifier->deleteLater();
        m_serialNotifier = nullptr;
    }
    if (m_serialFd >= 0) {
        ::close(m_serialFd);
        m_serialFd = -1;
    }
}

void MainWindow::handleSerialLine(const QString& line) {
    appendSerialLog("RX", QColor("#69f0ae"), line.toHtmlEscaped());

    QString payload = line;
    const int prefixEnd = payload.indexOf(": ");
    if (prefixEnd >= 0)
        payload = payload.mid(prefixEnd + 2).trimmed();

    if (parseTelemetryLine(payload))
        return;

    const int satIdx = satIndexFromLine(payload);
    if (satIdx >= 0) {
        markSatPing(satIdx);
    }
}

bool MainWindow::parseTelemetryLine(const QString& line) {
    // Recommended UART protocol:
    // CSAT,<satNumber>,<alt_m>,<vsp_mps>,<batt_v>,<curr_mA>,<gps_sats>,<hdop>
    // Examples: CSAT,1,123.4,-2.1,3.82,120,10,0.8 or CSAT,A,123.4,-2.1,3.82,120,10,0.8
    const QString normalized = line.trimmed();
    const QStringList parts = normalized.split(',', Qt::KeepEmptyParts);
    if (parts.size() != 8 || parts[0].trimmed().compare("CSAT", Qt::CaseInsensitive) != 0)
        return false;

    const int satIdx = satIndexFromToken(parts[1]);
    if (satIdx < 0) {
        appendSerialLog("PARSE", QColor("#ffc107"), "Invalid satNumber: " + parts[1].toHtmlEscaped());
        return true;
    }

    bool okAlt = false, okVsp = false, okBatt = false, okCurr = false, okGps = false, okHdop = false;
    const double alt = parts[2].trimmed().toDouble(&okAlt);
    const double vsp = parts[3].trimmed().toDouble(&okVsp);
    const double batt = parts[4].trimmed().toDouble(&okBatt);
    const double curr = parts[5].trimmed().toDouble(&okCurr);
    const int gps = parts[6].trimmed().toInt(&okGps);
    const double hdop = parts[7].trimmed().toDouble(&okHdop);

    if (!okAlt || !okVsp || !okBatt || !okCurr || !okGps || !okHdop) {
        appendSerialLog("PARSE", QColor("#ffc107"), "Invalid CSAT telemetry fields");
        return true;
    }

    auto& sat = m_sat[satIdx];
    sat.alt = alt;
    sat.vSpeed = vsp;
    sat.battV = batt;
    sat.currMA = curr;
    sat.gpsFix = gps;
    sat.hdop = hdop;
    sat.hasGpsFix = gps > 0;
    sat.hasTelemetry = true;
    markSatPing(satIdx);

    appendSerialLog("PARSE", SAT_COLORS[satIdx],
        QString("Updated %1 telemetry").arg(SAT_NAMES[satIdx]));
    return true;
}

void MainWindow::markSatPing(int satIdx) {
    if (satIdx < 0 || satIdx >= 3)
        return;

    m_lastPingMs[satIdx] = m_meshClock.elapsed();
    m_sat[satIdx].pingSecAgo = 0.0;
    m_sat[satIdx].link = LinkStatus::Connected;
    m_sat[satIdx].staleSec = 0.0;
}

int MainWindow::satIndexFromToken(const QString& token) const {
    const QString value = token.trimmed().toUpper();
    if (value == "1" || value == "A" || value == "SAT-A" || value == "SATA")
        return 0;
    if (value == "2" || value == "B" || value == "SAT-B" || value == "SATB")
        return 1;
    if (value == "3" || value == "C" || value == "SAT-C" || value == "SATC")
        return 2;
    return -1;
}

int MainWindow::satIndexFromLine(const QString& line) const {
    const QString upper = line.toUpper();
    if (upper.contains("SAT-A") || upper.contains("SATA") || upper.contains("ID:A") || upper.contains("NODE:A"))
        return 0;
    if (upper.contains("SAT-B") || upper.contains("SATB") || upper.contains("ID:B") || upper.contains("NODE:B"))
        return 1;
    if (upper.contains("SAT-C") || upper.contains("SATC") || upper.contains("ID:C") || upper.contains("NODE:C"))
        return 2;
    return -1;
}

void MainWindow::appendSerialLog(const QString& tag, const QColor& color, const QString& message) {
    if (!m_eventLog) return;
    m_eventLog->addEvent({QDateTime::currentDateTime(), tag, color, message});
}

// ─────────────────────────────────────────────
//  데이터 → UI 반영
// ─────────────────────────────────────────────
void MainWindow::pushToUI() {
    // Status bar
    m_statusBar->updateFromTelemetry(m_sat);

    // Satellite cards
    for (int i = 0; i < 3; ++i)
        m_cards[i]->update(m_sat[i]);

    // 3D attitude
    for (int i = 0; i < 3; ++i) {
        if (m_attWin[i])
            m_attWin[i]->setRPY(m_sat[i].roll, m_sat[i].pitch, m_sat[i].yaw);

        m_rpyLabels[i]->setText(QString("R: %1°\nP: %2°\nY: %3°")
            .arg(m_sat[i].roll,  0, 'f', 1)
            .arg(m_sat[i].pitch, 0, 'f', 1)
            .arg(m_sat[i].yaw,   0, 'f', 1));
    }

    // Map
    for (int i = 0; i < 3; ++i)
        if (m_map) m_map->setSatPosition(i, m_sat[i].lat, m_sat[i].lon);

    // Formation
    m_formation->update(m_formInfo);

    // RPY Plot은 실제 IMU 패킷이 붙기 전까지 업데이트하지 않는다.
}
