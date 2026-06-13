#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>

class SpeedWidget;

class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(QWidget *parent = nullptr);

    void updateTraffic(int proxyDl, int proxyUp, int directDl, int directUp);
    void updateStatus(const QString &runningProfile, bool isConnected);
    void updateSpModes(bool systemProxyOn, bool vpnOn);
    void updateConnectionCount(int count, int processes = 0, int devices = 0);
    void updateLatency(int internetMs, int routerMs = -1, int dnsMs = -1, int proxyMs = -1);
    void updateExternalIp(const QString &ip);
    void updateTotalTraffic(qint64 directBytes, qint64 proxyBytes);

    SpeedWidget* speedChart() const { return m_speedChart; }

signals:
    void navigateToLogs();
    void toggleSystemProxy();
    void toggleVpn();

private:
    // Status bar
    QPushButton *m_eventLabel = nullptr;
    QLabel *m_systemProxyDot = nullptr;
    QLabel *m_enhancedModeDot = nullptr;
    QWidget *m_spPill = nullptr;
    QWidget *m_emPill = nullptr;

    // Info row
    QLabel *m_networkValue = nullptr;
    QLabel *m_profileValue = nullptr;
    QLabel *m_outboundValue = nullptr;
    QLabel *m_externalIpValue = nullptr;

    // Latency card
    QLabel *m_latencyValue = nullptr;
    QLabel *m_routerValue = nullptr;
    QLabel *m_dnsValue = nullptr;
    QLabel *m_proxyLatencyValue = nullptr;

    // Speed cards
    QLabel *m_uploadValue = nullptr;
    QLabel *m_downloadValue = nullptr;
    SpeedWidget *m_uploadChart = nullptr;
    SpeedWidget *m_downloadChart = nullptr;

    // Active connections
    QLabel *m_connectionsValue = nullptr;
    QLabel *m_processesValue = nullptr;
    QLabel *m_devicesValue = nullptr;

    // Traffic chart
    SpeedWidget *m_speedChart = nullptr;

    // Total traffic
    QLabel *m_totalTrafficValue = nullptr;
    QLabel *m_directTrafficValue = nullptr;
    QLabel *m_proxyTrafficValue = nullptr;

    // Client list
    QWidget *m_clientListWidget = nullptr;

    void buildUI();
    QWidget* createStatusBar();
    QWidget* createInfoRow();
    QWidget* createLatencyCard();
    QWidget* createSpeedCards();
    QWidget* createConnectionsCard();
    QWidget* createTrafficChartCard();
    QWidget* createTotalTrafficCard();
    QWidget* createClientListCard();
    QWidget* createCard(const QString &title);

    static QString formatSpeed(int bytesPerSec);
    static QString formatBytes(qint64 bytes);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
};
