#include "include/ui/cards/ProxyCard.h"

#include "include/configs/common/Outbound.h"
#include "include/database/entities/Profile.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QVBoxLayout>

ProxyCard::ProxyCard(std::shared_ptr<Configs::Profile> profile, QWidget* parent)
    : Card(profile ? profile->name : QString(), parent), m_profile(std::move(profile)) {
    setFixedSize(180, 96);
    setCursor(Qt::PointingHandCursor);

    if (m_titleLabel) m_titleLabel->hide();

    m_typeBadge = new QLabel(this);
    m_typeBadge->setStyleSheet(
        "color: rgba(0,0,0,0.45);"
        "font-size: 10px;"
        "text-transform: uppercase;"
    );

    m_nameLabel = new QLabel(this);
    m_nameLabel->setStyleSheet("font-weight: 600; font-size: 13px;");
    m_nameLabel->setWordWrap(true);

    m_latencyLabel = new QLabel(this);
    m_latencyLabel->setStyleSheet("font-size: 11px;");

    bodyLayout()->addWidget(m_typeBadge);
    bodyLayout()->addWidget(m_nameLabel);
    bodyLayout()->addStretch(1);
    bodyLayout()->addWidget(m_latencyLabel);

    refresh();
}

int ProxyCard::profileId() const {
    return m_profile ? m_profile->id : -1;
}

void ProxyCard::refresh() {
    if (!m_profile) return;
    QString type;
    if (m_profile->outbound) type = m_profile->outbound->DisplayType();
    m_typeBadge->setText(type);
    m_nameLabel->setText(m_profile->name);

    m_latencyLabel->setText(m_profile->DisplayTestResult());
    QColor c = m_profile->DisplayLatencyColor();
    if (c.isValid()) {
        m_latencyLabel->setStyleSheet(QString("font-size: 11px; color: %1;").arg(c.name()));
    } else {
        m_latencyLabel->setStyleSheet("font-size: 11px; color: palette(mid);");
    }
}

void ProxyCard::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        emit requestTestLatency(profileId());
    }
    Card::mouseReleaseEvent(event);
}
