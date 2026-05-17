cmake_minimum_required(VERSION 3.16)
project(CansatGroundStation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ── Qt 모듈 ──
find_package(Qt6 REQUIRED COMPONENTS
    Core Gui Widgets OpenGL OpenGLWidgets Charts WebEngineWidgets
)
# Qt5 fallback
if(NOT Qt6_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS
        Core Gui Widgets OpenGL Charts WebEngineWidgets
    )
endif()

# macOS 최신 SDK에서 제거된 AGL.framework 링크 제거
foreach(_qt_target Qt6::Gui Qt6::OpenGL Qt6::OpenGLWidgets)
    if(TARGET ${_qt_target})
        get_target_property(_libs ${_qt_target} INTERFACE_LINK_LIBRARIES)
        if(_libs)
            string(REPLACE "-framework;AGL" "" _libs "${_libs}")
            string(REPLACE "-framework AGL" "" _libs "${_libs}")
            string(REPLACE ";AGL;" ";" _libs "${_libs}")
            set_target_properties(${_qt_target} PROPERTIES
                INTERFACE_LINK_LIBRARIES "${_libs}"
            )
        endif()
    endif()
endforeach()

# ── 소스 ──
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/StatusBarWidget.cpp
    src/SatelliteCardWidget.cpp
    src/FormationStatusWidget.cpp
    src/EventLogWidget.cpp
    src/AttitudeWindow.cpp
    src/MapWidget.cpp
    src/RPYPlotWidget.cpp
)

set(HEADERS
    src/MainWindow.h
    src/StatusBarWidget.h
    src/SatelliteCardWidget.h
    src/FormationStatusWidget.h
    src/EventLogWidget.h
    src/SatelliteData.h
    src/AttitudeWindow.h
    src/MapWidget.h
    src/RPYPlotWidget.h
)

# ── 실행 파일 ──
add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Core Qt::Gui Qt::Widgets Qt::OpenGL Qt::Charts Qt::WebEngineWidgets
)

# Windows OpenGL
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
endif()

# macOS OpenGL
if(APPLE)
    find_library(OPENGL_FRAMEWORK OpenGL)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${OPENGL_FRAMEWORK})
endif()

# ── assets 복사 (map.html) ──
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMENT "Copying assets/map.html to build directory"
)
