#include "FormationStatusWidget.h"
#include <QVBoxLayout>

FormationStatusWidget::FormationStatusWidget(QWidget* parent) : QFrame(parent) {
    setFrameShape(QFrame::StyledPanel);
    setStyleSheet(
        "FormationStatusWidget {"
        "  background: #1a1f2e;"
        "  border: 1px solid #2a3040;"
        "  border-radius: 6px;"
        "}"
    );

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 10, 12, 10);
    lay->setSpacing(7);
    setMinimumHeight(130);

    auto* titleLbl = new QLabel(QString::fromUtf8("📡 Formation Status"));
    titleLbl->setStyleSheet("color: #ffffff; font-weight: bold; font-size: 15px;");
    lay->addWidget(titleLbl);

    const QString style = "color: #b0bec5; font-family: 'Consolas','Courier New',monospace; font-size: 13px;";

    m_dist = new QLabel("Dist:  A-B: --m  A-C: --m  B-C: --m");
    m_dist->setStyleSheet(style);
    m_dist->setTextFormat(Qt::RichText);
    lay->addWidget(m_dist);

    m_centroid = new QLabel("Centroid: --° / --°");
    m_centroid->setStyleSheet(style);
    lay->addWidget(m_centroid);

    m_sync = new QLabel(QString::fromUtf8("Sync: Δt: A --s, B --s, C --s"));
    m_sync->setStyleSheet(style);
    m_sync->setTextFormat(Qt::RichText);
    lay->addWidget(m_sync);
}

void FormationStatusWidget::update(const FormationInfo& f) {
    m_dist->setText(QString("Dist:  "
        "<span style='color:#4fc3f7'>A-B:</span> %1 m  "
        "<span style='color:#ffa726'>A-C:</span> %2 m  "
        "<span style='color:#66bb6a'>B-C:</span> %3 m")
        .arg(f.distAB, 6, 'f', 1, QChar(' '))
        .arg(f.distAC, 6, 'f', 1, QChar(' '))
        .arg(f.distBC, 6, 'f', 1, QChar(' ')));

    m_centroid->setText(QString("Centroid: %1° / %2°")
        .arg(f.centroidLat, 0, 'f', 3)
        .arg(f.centroidLon, 0, 'f', 3));

    m_sync->setText(QString("Sync: "
        "<span style='color:#4fc3f7'>A</span> %1s, "
        "<span style='color:#ffa726'>B</span> %2s, "
        "<span style='color:#66bb6a'>C</span> %3s")
        .arg(f.syncDtA, 0, 'f', 1)
        .arg(f.syncDtB, 0, 'f', 1)
        .arg(f.syncDtC, 0, 'f', 1));
}
