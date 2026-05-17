#pragma once
#include <QOpenGLWindow>
#include <QOpenGLFunctions_2_1>
#include <QColor>

class AttitudeWindow : public QOpenGLWindow, protected QOpenGLFunctions_2_1 {
public:
    explicit AttitudeWindow(QWindow* parent = nullptr);

    void setRPY(double rollDeg, double pitchDeg, double yawDeg);
    void setBodyColor(const QColor& c);
    void setLabel(const QString& label);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

private:
    double m_roll = 0.0;
    double m_pitch = 0.0;
    double m_yaw = 0.0;

    float m_bodyR = 0.2f, m_bodyG = 0.4f, m_bodyB = 0.9f;
    QString m_label;

    void drawAxes(double L);
    void drawBodyAxes(double L);
    void drawBodyWire();
};
