#include "AttitudeWindow.h"
#include <QDebug>
#include <cmath>

AttitudeWindow::AttitudeWindow(QWindow* parent) : QOpenGLWindow(NoPartialUpdate, parent) {}

void AttitudeWindow::setRPY(double rollDeg, double pitchDeg, double yawDeg) {
    m_roll = rollDeg;
    m_pitch = pitchDeg;
    m_yaw = yawDeg;
    update();
}

void AttitudeWindow::setBodyColor(const QColor& c) {
    m_bodyR = c.redF();
    m_bodyG = c.greenF();
    m_bodyB = c.blueF();
    update();
}

void AttitudeWindow::setLabel(const QString& label) {
    m_label = label;
}

void AttitudeWindow::initializeGL() {
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    // 어두운 배경 (UI 테마에 맞춤)
    glClearColor(0.08f, 0.10f, 0.16f, 1.0f);
}

void AttitudeWindow::resizeGL(int w, int h) {
    const int side = qMax(1, qMin(w, h));
    const int x = (w - side) / 2;
    const int y = (h - side) / 2;
    glViewport(x, y, side, side);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    const double zNear = 1.0;
    const double zFar  = 100.0;
    const double fovY  = 45.0;

    const double top = zNear * std::tan(fovY * 3.141592653589793 / 360.0);
    const double bottom = -top;
    const double right = top;
    const double left  = -right;

    glFrustum(left, right, bottom, top, zNear, zFar);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void AttitudeWindow::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslated(0.0, 0.0, -4.8);

    // Isometric-like view
    glRotated(-35.263, 1.0, 0.0, 0.0);
    glRotated(45.0, 0.0, 1.0, 0.0);
    glRotated(-90, 1, 0, 0);

    drawAxes(2.0);

    glPushMatrix();
    glRotated(m_yaw,   0.0, 0.0, 1.0);
    glRotated(m_pitch, 0.0, 1.0, 0.0);
    glRotated(m_roll,  1.0, 0.0, 0.0);

    drawBodyWire();
    drawBodyAxes(1.25);
    glPopMatrix();
}

void AttitudeWindow::drawAxes(double L) {
    glDisable(GL_LIGHTING);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    // x (red, dimmed)
    glColor3f(0.5f, 0.2f, 0.2f);
    glVertex3f(0, 0, 0); glVertex3f(L, 0, 0);
    // y (green, dimmed)
    glColor3f(0.2f, 0.5f, 0.2f);
    glVertex3f(0, 0, 0); glVertex3f(0, L, 0);
    // z (blue, dimmed)
    glColor3f(0.2f, 0.2f, 0.5f);
    glVertex3f(0, 0, 0); glVertex3f(0, 0, L);
    glEnd();
    glLineWidth(1.0f);
}

void AttitudeWindow::drawBodyAxes(double L) {
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glColor3f(1, 0.3f, 0.3f);
    glVertex3f(0, 0, 0); glVertex3f(L, 0, 0);
    glColor3f(0.3f, 1, 0.3f);
    glVertex3f(0, 0, 0); glVertex3f(0, L, 0);
    glColor3f(0.3f, 0.3f, 1);
    glVertex3f(0, 0, 0); glVertex3f(0, 0, L);
    glEnd();
    glLineWidth(1.0f);
}

void AttitudeWindow::drawBodyWire() {
    // 군집 캔위성 형상: 세 위성이 동일한 낮은 원통형 본체로 보이도록 표시한다.
    const double radius = 0.58;
    const double halfH  = 0.34;
    const int segments  = 32;

    glDisable(GL_LIGHTING);

    // 반투명 원통 본체
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);

    glColor4f(m_bodyR, m_bodyG, m_bodyB, 0.25f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const double angle = 2.0 * 3.141592653589793 * i / segments;
        const double cx = radius * std::cos(angle);
        const double cy = radius * std::sin(angle);
        glVertex3d(cx, cy, -halfH);
        glVertex3d(cx, cy,  halfH);
    }
    glEnd();

    glColor4f(m_bodyR * 1.15f, m_bodyG * 1.15f, m_bodyB * 1.15f, 0.32f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3d(0, 0, halfH);
    for (int i = 0; i <= segments; ++i) {
        const double angle = 2.0 * 3.141592653589793 * i / segments;
        glVertex3d(radius * std::cos(angle), radius * std::sin(angle), halfH);
    }
    glEnd();

    glColor4f(m_bodyR * 0.7f, m_bodyG * 0.7f, m_bodyB * 0.7f, 0.24f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3d(0, 0, -halfH);
    for (int i = segments; i >= 0; --i) {
        const double angle = 2.0 * 3.141592653589793 * i / segments;
        glVertex3d(radius * std::cos(angle), radius * std::sin(angle), -halfH);
    }
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);

    // 와이어프레임
    glLineWidth(2.0f);
    glColor3f(m_bodyR, m_bodyG, m_bodyB);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        const double angle = 2.0 * 3.141592653589793 * i / segments;
        glVertex3d(radius * std::cos(angle), radius * std::sin(angle), halfH);
    }
    glEnd();

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        const double angle = 2.0 * 3.141592653589793 * i / segments;
        glVertex3d(radius * std::cos(angle), radius * std::sin(angle), -halfH);
    }
    glEnd();

    glBegin(GL_LINES);
    for (int i = 0; i < 8; ++i) {
        const double angle = 2.0 * 3.141592653589793 * i / 8;
        const double cx = radius * std::cos(angle);
        const double cy = radius * std::sin(angle);
        glVertex3d(cx, cy, -halfH);
        glVertex3d(cx, cy,  halfH);
    }
    glEnd();

    // 본체 상단의 짧은 안테나 마커
    glColor3f(1.0f, 0.5f, 0.0f);
    glBegin(GL_LINES);
    glVertex3d(0.0, 0.0, halfH);
    glVertex3d(0.0, 0.0, halfH + 0.24);
    glEnd();

    glLineWidth(1.0f);
}
