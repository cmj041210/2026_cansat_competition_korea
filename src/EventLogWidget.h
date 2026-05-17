#pragma once
#include <QFrame>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QVector>
#include "SatelliteData.h"

class EventLogWidget : public QFrame {
    Q_OBJECT
public:
    explicit EventLogWidget(QWidget* parent = nullptr);
    void addEvent(const EventEntry& e);
    void clear();

private:
    QVBoxLayout* m_listLayout = nullptr;
    QScrollArea* m_scroll     = nullptr;
    int m_maxEntries = 100;
};
