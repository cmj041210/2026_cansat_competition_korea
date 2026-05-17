# Cansat Ground Station — Cluster Mission (3-Satellite)

군집 위성 3기(SAT-A / SAT-B / SAT-C) 실시간 모니터링을 위한 지상국 소프트웨어.

## 프로젝트 구조

```
cansat-gs/
├── CMakeLists.txt              # CMake 빌드 (권장)
├── CansatGroundStation.pro     # qmake 빌드
├── assets/
│   ├── map.html                # Leaflet 지도 (3위성 트레일)
│   └── darktheme.qss           # 글로벌 다크 테마
└── src/
    ├── main.cpp                # 엔트리 포인트
    ├── MainWindow.h/cpp        # 메인 레이아웃 (3-column)
    ├── SatelliteData.h         # 텔레메트리 구조체
    ├── StatusBarWidget.h/cpp   # 상단 상태바
    ├── SatelliteCardWidget.h/cpp # 위성별 카드 위젯
    ├── FormationStatusWidget.h/cpp # Formation 거리/동기 표시
    ├── EventLogWidget.h/cpp    # 이벤트 로그
    ├── AttitudeWindow.h/cpp    # OpenGL 3D 자세 뷰
    ├── MapWidget.h/cpp         # Leaflet 지도 위젯
    └── RPYPlotWidget.h/cpp     # RPY 시계열 그래프
```

## UI 레이아웃

```
┌──────────────────────────────────────────────────────────┐
│  T+ 00:12:34 | RSSI: A-78dB B-82dB C-90dB | MODE: LIVE │  ← StatusBar
├────────────┬─────────────────────┬───────────────────────┤
│            │  Plots | Attitude   │  [SAT-A] [SAT-B]     │
│   MAP      │       | Camera     │  [SAT-C]  ← 3D cubes │
│  (Leaflet) │  ┌────┬────┬────┐  │                       │
│            │  │A   │B   │C   │  │  R:5° P:2° Y:182°    │
│  SAT-A ●   │  │card│card│card│  ├───────────────────────┤
│  SAT-B ●   │  └────┴────┴────┘  │  Event Log            │
│  SAT-C ●   │  ┌────────────────┐│  00:12:30 SAT-B Low.. │
│            │  │ RPY Timeline   ││  00:12:15 SAT-C Link..│
├────────────┤  └────────────────┘│  00:12:05 SAT-C GPS.. │
│ Formation  │                    │                       │
│ A-B: 15.2m │                    │                       │
└────────────┴────────────────────┴───────────────────────┘
```

## 빌드 방법

### 사전 요구사항
- Qt 5.15+ 또는 Qt 6.x
- 필요 모듈: Widgets, OpenGL, Charts, WebEngineWidgets

### CMake 빌드 (권장)
```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/msvc2022_64
cmake --build . --config Release
```

### qmake 빌드
```bash
qmake CansatGroundStation.pro
make        # Linux/macOS
nmake       # Windows (MSVC)
```

### Qt Creator
1. `CansatGroundStation.pro` 또는 `CMakeLists.txt` 열기
2. Kit 선택 (Desktop Qt 6.x)
3. Build & Run

## 현재 상태
- [x] 3-column 다크 UI 레이아웃
- [x] 3위성 텔레메트리 카드
- [x] 3위성 Leaflet 지도 (트레일 + Follow)
- [x] 3개 OpenGL 자세 큐브 (위성별 컬러)
- [x] Formation Status (거리, Centroid, 동기화)
- [x] Event Log
- [x] RPY 시계열 그래프
- [x] 상단 상태바 (Timer, RSSI, Alarm, REC, MODE)
- [ ] 실제 시리얼/소켓 통신 연결
- [ ] Camera 탭 (영상 스트리밍)
- [ ] Console 탭 (시리얼 디버그)
- [ ] 3D 매핑 뷰어
- [ ] 데이터 로깅/재생 (REPLAY 모드)

## 확장 계획
1. **SerialParser**: 시리얼 포트에서 실제 텔레메트리 파싱
2. **VideoWidget**: SD카드 영상 수신 후 재생/3D 매핑
3. **ReplayManager**: 로그 파일 기반 재생 모드
4. **AlertSystem**: 임계값 기반 알람 관리
