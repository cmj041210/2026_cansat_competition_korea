QT += core gui widgets opengl charts webenginewidgets

CONFIG += c++17
TARGET = CansatGroundStation
TEMPLATE = app

# Windows 전용 (필요시)
win32 {
    LIBS += -lopengl32
}

# macOS 전용
macx {
    LIBS += -framework OpenGL
}

SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/StatusBarWidget.cpp \
    src/SatelliteCardWidget.cpp \
    src/FormationStatusWidget.cpp \
    src/EventLogWidget.cpp \
    src/AttitudeWindow.cpp \
    src/MapWidget.cpp \
    src/RPYPlotWidget.cpp

HEADERS += \
    src/MainWindow.h \
    src/StatusBarWidget.h \
    src/SatelliteCardWidget.h \
    src/FormationStatusWidget.h \
    src/EventLogWidget.h \
    src/SatelliteData.h \
    src/AttitudeWindow.h \
    src/MapWidget.h \
    src/RPYPlotWidget.h

# assets/map.html → 빌드 디렉토리에 복사
win32 {
    QMAKE_POST_LINK += $$quote(xcopy /Y /I $$shell_path($$PWD/assets) $$shell_path($$OUT_PWD/assets))
}
macx {
    QMAKE_POST_LINK += cp -r $$PWD/assets $$OUT_PWD/
}
unix:!macx {
    QMAKE_POST_LINK += cp -r $$PWD/assets $$OUT_PWD/
}
