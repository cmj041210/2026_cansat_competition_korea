#include <QApplication>
#include <QSurfaceFormat>
#include <QtWebEngineCore/QWebEngineProfile>
#include "MainWindow.h"

#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>

int main(int argc, char *argv[]) {
    // 로그 파일 (플랫폼 독립적 경로)
    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(logDir);
    static QFile logFile(logDir + "/cansat_gs.log");
    logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);

    qInstallMessageHandler([](QtMsgType type, const QMessageLogContext&, const QString& msg){
        if (!logFile.isOpen())
            return;
        QTextStream ts(&logFile);
        ts << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz ")
           << msg << "\n";
        ts.flush();
    });

    QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);

    QSurfaceFormat fmt;
    fmt.setVersion(2, 1);
    fmt.setProfile(QSurfaceFormat::CompatibilityProfile);
    fmt.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(fmt);

    qputenv("QTWEBENGINE_DISABLE_SANDBOX", "1");
    // GPU 가속: 환경에 따라 주석 해제
    // qputenv("QTWEBENGINE_CHROMIUM_FLAGS", "--disable-gpu --disable-software-rasterizer");

    QApplication app(argc, argv);
    app.setApplicationName("Cansat Ground Station");
    app.setOrganizationName("CansatTeam");

    // 글로벌 다크 테마 스타일시트 로드
    {
        QFile qssFile(QCoreApplication::applicationDirPath() + "/assets/darktheme.qss");
        if (qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            app.setStyleSheet(qssFile.readAll());
            qssFile.close();
        }
    }

    MainWindow w;
    w.show();

    return app.exec();
}
