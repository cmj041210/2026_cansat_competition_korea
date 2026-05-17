#include "EventLogWidget.h"
#include <QHBoxLayout>
#include <QScrollBar>

EventLogWidget::EventLogWidget(QWidget* parent) : QFrame(parent) {
    setFrameShape(QFrame::StyledPanel);
    setStyleSheet(
        "EventLogWidget {"
        "  background: #1a1f2e;"
        "  border: 1px solid #2a3040;"
        "  border-radius: 6px;"
        "}"
    );

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(8, 6, 8, 6);
    outer->setSpacing(4);

    // Title row
    auto* titleRow = new QHBoxLayout;
    auto* titleLbl = new QLabel("Serial Log");
    titleLbl->setStyleSheet("color: #ffffff; font-weight: bold; font-size: 13px;");
    titleRow->addWidget(titleLbl);
    titleRow->addStretch();
    outer->addLayout(titleRow);

    // Scroll area for log entries
    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QWidget#logContainer { background: transparent; }"
    );

    auto* container = new QWidget;
    container->setObjectName("logContainer");
    m_listLayout = new QVBoxLayout(container);
    m_listLayout->setContentsMargins(0, 0, 0, 0);
    m_listLayout->setSpacing(2);
    m_listLayout->addStretch();

    m_scroll->setWidget(container);
    outer->addWidget(m_scroll, 1);
}

void EventLogWidget::addEvent(const EventEntry& e) {
    // Insert before the stretch item
    int idx = m_listLayout->count() - 1; // before stretch

    auto* row = new QLabel(QString(
        "<span style='color:#78909c;'>%1</span>  |  "
        "<span style='color:%2; font-weight:bold;'>%3</span> %4")
        .arg(e.time.toString("hh:mm:ss"))
        .arg(e.satColor.name())
        .arg(e.satId)
        .arg(e.message));
    row->setStyleSheet("color: #cfd8dc; font-family: 'Consolas','Courier New',monospace; font-size: 11px;");
    row->setTextFormat(Qt::RichText);

    m_listLayout->insertWidget(idx, row);

    // Trim old entries
    while (m_listLayout->count() - 1 > m_maxEntries) {
        auto* item = m_listLayout->takeAt(0);
        if (item && item->widget()) {
            delete item->widget();
        }
        delete item;
    }

    // Scroll to bottom
    m_scroll->verticalScrollBar()->setValue(m_scroll->verticalScrollBar()->maximum());
}

void EventLogWidget::clear() {
    while (m_listLayout->count() > 1) { // keep the stretch
        auto* item = m_listLayout->takeAt(0);
        if (item && item->widget()) delete item->widget();
        delete item;
    }
}
