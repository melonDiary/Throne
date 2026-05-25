#pragma once

#include <QWidget>

class NetworkInfoCard;
class MetricCard;
class Card;
class Sparkline;

class ActivityPage : public QWidget {
    Q_OBJECT
public:
    explicit ActivityPage(QWidget* parent = nullptr);

    NetworkInfoCard* networkInfoCard() const { return m_networkInfo; }

public slots:
    void onTrafficTick(int proxyDl, int proxyUp, int directDl, int directUp);
    void onConnectionCountChanged(int total);
    void onRunningProfileChanged(const QString& name);
    void onOutboundModeChanged(const QString& mode);
    void onExternalIpChanged(const QString& ip, const QString& country);

private:
    NetworkInfoCard* m_networkInfo = nullptr;
    MetricCard* m_latency = nullptr;
    MetricCard* m_upload = nullptr;
    MetricCard* m_download = nullptr;
    MetricCard* m_connections = nullptr;
    Card* m_trafficChart = nullptr;
    Sparkline* m_trafficSpark = nullptr;
    MetricCard* m_total = nullptr;

    qint64 m_totalUpBytes = 0;
    qint64 m_totalDownBytes = 0;
};
