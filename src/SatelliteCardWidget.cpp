#include "SatelliteCardWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>

SatelliteCardWidget::SatelliteCardWidget(const QString& satId, const QColor& color, QWidget* parent)
    : QFrame(parent), m_satId(satId), m_color(color)
{
    setupUI();
}

void SatelliteCardWidget::setupUI() {
    setFrameShape(QFrame::StyledPanel);
    setStyleSheet(QString(
        "SatelliteCardWidget {"
        "  background: #1e2538;"
        "  border: 1px solid %1;"
        "  border-radius: 6px;"
        "}"
    ).arg(m_color.name()));

    setMinimumWidth(140);
    setMinimumHeight(170);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto* mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(10, 8, 10, 8);
    mainLay->setSpacing(5);

    // ── Header row: icon + title + dots ──
    auto* headerRow = new QHBoxLayout;
    headerRow->setSpacing(6);

    m_titleLabel = new QLabel(m_satId);
    m_titleLabel->setStyleSheet(QString(
        "font-size: 16px; font-weight: bold; color: %1;"
    ).arg(m_color.name()));
    headerRow->addWidget(m_titleLabel);

    headerRow->addStretch();

    m_statusDots = new QLabel(QString::fromUtf8("● ●"));
    m_statusDots->setStyleSheet(QString("color: %1; font-size: 10px;").arg(m_color.name()));
    headerRow->addWidget(m_statusDots);

    mainLay->addLayout(headerRow);

    // ── Status line ──
    m_statusLine = new QLabel(QString::fromUtf8("● Disconnected"));
    m_statusLine->setStyleSheet("color: #78909c; font-size: 12px;");
    mainLay->addWidget(m_statusLine);

    m_pingLine = new QLabel("Ping: -- sec ago");
    m_pingLine->setStyleSheet("color: #b0bec5; font-family: 'Consolas','Courier New',monospace; font-size: 12px;");
    mainLay->addWidget(m_pingLine);

    // ── Telemetry grid ──
    const QString keyStyle =
        "color: #78909c; font-family: 'Consolas','Courier New',monospace; font-size: 11px;";
    const QString valueStyle =
        "color: #cfd8dc; font-family: 'Consolas','Courier New',monospace; font-size: 12px;";

    auto* grid = new QGridLayout;
    grid->setContentsMargins(0, 2, 0, 0);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(4);

    auto makeKey = [&](const QString& text) {
        auto* label = new QLabel(text);
        label->setStyleSheet(keyStyle);
        return label;
    };
    auto makeValue = [&]() {
        auto* label = new QLabel("--");
        label->setStyleSheet(valueStyle);
        label->setMinimumWidth(42);
        label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        return label;
    };

    m_altValue = makeValue();
    m_vspValue = makeValue();
    m_battValue = makeValue();
    m_currValue = makeValue();
    m_gpsValue = makeValue();
    m_hdopValue = makeValue();

    grid->addWidget(makeKey("Alt"),  0, 0);
    grid->addWidget(m_altValue,      0, 1);
    grid->addWidget(makeKey("VSp"),  1, 0);
    grid->addWidget(m_vspValue,      1, 1);
    grid->addWidget(makeKey("Batt"), 2, 0);
    grid->addWidget(m_battValue,     2, 1);
    grid->addWidget(makeKey("Curr"), 3, 0);
    grid->addWidget(m_currValue,     3, 1);
    grid->addWidget(makeKey("GPS"),  4, 0);
    grid->addWidget(m_gpsValue,      4, 1);
    grid->addWidget(makeKey("HDOP"), 5, 0);
    grid->addWidget(m_hdopValue,     5, 1);
    grid->setColumnStretch(1, 1);
    mainLay->addLayout(grid);

    mainLay->addStretch(1);
}

void SatelliteCardWidget::update(const SatTelemetry& t) {
    // Status line
    m_statusLine->setText(linkStatusText(t.link, t.staleSec));
    m_statusLine->setStyleSheet(QString("color: %1; font-size: 12px;").arg(linkStatusColor(t.link)));
    m_pingLine->setText(QString("Ping: %1 sec ago").arg(t.pingSecAgo, 0, 'f', 1));

    // Status dots color
    QString dotColor = (t.link == LinkStatus::Connected) ? "#69f0ae" :
                       (t.link == LinkStatus::LowBattery) ? "#ffc107" :
                       (t.link == LinkStatus::Stale) ? "#ffc107" : "#78909c";
    m_statusDots->setStyleSheet(QString("color: %1; font-size: 10px;").arg(dotColor));

    if (!t.hasTelemetry) {
        m_altValue->setText("test");
        m_vspValue->setText("test");
        m_battValue->setText("test");
        m_currValue->setText("test");
        m_gpsValue->setText("test");
        m_hdopValue->setText("test");
        return;
    }

    m_altValue->setText(QString("%1 m").arg(t.alt, 0, 'f', 1));
    m_vspValue->setText(QString("%1 m/s").arg(t.vSpeed, 0, 'f', 1));
    m_battValue->setText(QString("%1 V").arg(t.battV, 0, 'f', 2));
    m_currValue->setText(QString("%1 mA").arg(t.currMA, 0, 'f', 0));
    m_gpsValue->setText(QString("%1").arg(t.gpsFix));
    m_hdopValue->setText(QString("%1").arg(t.hdop, 0, 'f', 1));
}

QString SatelliteCardWidget::linkStatusText(LinkStatus s, double staleSec) const {
    switch (s) {
    case LinkStatus::Connected:    return QString::fromUtf8("● Connected");
    case LinkStatus::LowBattery:   return QString::fromUtf8("⚠ Low Battery");
    case LinkStatus::Stale:        return QString::fromUtf8("■ Stale (%1s)").arg(staleSec, 0, 'f', 1);
    case LinkStatus::Disconnected: return QString::fromUtf8("● Disconnected");
    }
    return {};
}

QString SatelliteCardWidget::linkStatusColor(LinkStatus s) const {
    switch (s) {
    case LinkStatus::Connected:    return "#4fc3f7";
    case LinkStatus::LowBattery:  return "#ffc107";
    case LinkStatus::Stale:        return "#ffc107";
    case LinkStatus::Disconnected: return "#78909c";
    }
    return "#78909c";
}
