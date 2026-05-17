#pragma once
#include <QFrame>
#include <QLabel>
#include "SatelliteData.h"

class FormationStatusWidget : public QFrame {
    Q_OBJECT
public:
    explicit FormationStatusWidget(QWidget* parent = nullptr);
    void update(const FormationInfo& info);

private:
    QLabel* m_dist     = nullptr;
    QLabel* m_centroid = nullptr;
    QLabel* m_sync     = nullptr;
};
