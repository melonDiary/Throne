#include "include/ui/pages/ActivityPage.h"

#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "include/global/Utils.hpp"
#include "include/ui/cards/Card.h"
#include "include/ui/cards/MetricCard.h"
#include "include/ui/cards/NetworkInfoCard.h"
#include "include/ui/widgets/Sparkline.h"

ActivityPage::ActivityPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto* grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    m_networkInfo = new NetworkInfoCard(this);
    m_latency = new MetricCard(tr("Latency"), this);
    m_upload = new MetricCard(tr("Upload"), this);
    m_download = new MetricCard(tr("Download"), this);
    m_connections = new MetricCard(tr("Connections"), this);
    m_total = new MetricCard(tr("Total Traffic"), this);

    m_trafficChart = new Card(tr("Traffic"), this);
    m_trafficSpark = new Sparkline(m_trafficChart);
    m_trafficSpark->setMinimumHeight(96);
    m_trafficChart->setBody(m_trafficSpark);

    m_latency->setValue(tr("—"));
    m_latency->setSubtitle(tr("Not measured"));
    m_upload->setValue(tr("0 B/s"));
    m_download->setValue(tr("0 B/s"));
    m_connections->setValue(QStringLiteral("0"));
    m_connections->setSubtitle(tr("Active"));
    m_total->setValue(tr("0 B"));
    m_total->setSubtitle(tr("Session"));

    grid->addWidget(m_networkInfo, 0, 0, 1, 2);
    grid->addWidget(m_latency,     0, 2, 1, 1);
    grid->addWidget(m_upload,      1, 0, 1, 1);
    grid->addWidget(m_download,    1, 1, 1, 1);
    grid->addWidget(m_connections, 1, 2, 1, 1);
    grid->addWidget(m_trafficChart, 2, 0, 1, 3);
    grid->addWidget(m_total,        3, 0, 1, 3);

    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);

    root->addLayout(grid);
    root->addStretch(1);
}

void ActivityPage::onTrafficTick(int proxyDl, int proxyUp, int directDl, int directUp) {
    const int up = proxyUp + directUp;
    const int down = proxyDl + directDl;
    m_upload->setValue(ReadableSize(up) + tr("/s"));
    m_upload->setSubtitle(tr("Proxy %1/s  Direct %2/s").arg(ReadableSize(proxyUp), ReadableSize(directUp)));
    m_download->setValue(ReadableSize(down) + tr("/s"));
    m_download->setSubtitle(tr("Proxy %1/s  Direct %2/s").arg(ReadableSize(proxyDl), ReadableSize(directDl)));

    m_totalUpBytes += up;
    m_totalDownBytes += down;
    m_total->setValue(tr("%1 ↑  %2 ↓").arg(ReadableSize(m_totalUpBytes), ReadableSize(m_totalDownBytes)));

    if (m_trafficSpark) m_trafficSpark->push(down, up);
}

void ActivityPage::onConnectionCountChanged(int total) {
    m_connections->setValue(QString::number(total));
}

void ActivityPage::onRunningProfileChanged(const QString& name) {
    m_networkInfo->setActiveProfileName(name);
}

void ActivityPage::onOutboundModeChanged(const QString& mode) {
    m_networkInfo->setOutboundMode(mode);
}

void ActivityPage::onExternalIpChanged(const QString& ip, const QString& country) {
    m_networkInfo->setExternalIp(ip, country);
}
