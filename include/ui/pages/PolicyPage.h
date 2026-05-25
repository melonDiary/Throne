#pragma once

#include <QWidget>

class QHBoxLayout;
class QPushButton;
class QTabWidget;
class QVBoxLayout;
class PolicyGroupCard;
class ProxyCard;

class FlowLayout;

class PolicyPage : public QWidget {
    Q_OBJECT
public:
    explicit PolicyPage(QTabWidget* groupTabs, QWidget* parent = nullptr);

    QPushButton* manageGroupsButton() const { return m_manageGroupsButton; }
    QPushButton* updateSubscriptionButton() const { return m_updateSubscriptionButton; }

    // Refresh cards from DB. Called by mainwindow after group change
    // or subscription refresh.
    void reloadProxies();
    void reloadPolicyGroups();

    // Sync the pill toggles with the current routing_mode value (without emitting).
    void syncRoutingMode(const QString& mode);

signals:
    void routingModeChanged(const QString& mode);
    void requestAddSubscription();
    void requestAddFromClipboard();
    void requestAddManualProfile();
    void requestTestLatency(int profileId);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void setRoutingModeUI(const QString& mode);
    void showAddProxyMenu(QWidget* anchor);

    QPushButton* m_manageGroupsButton = nullptr;
    QPushButton* m_updateSubscriptionButton = nullptr;
    QPushButton* m_pillDirect = nullptr;
    QPushButton* m_pillGlobal = nullptr;
    QPushButton* m_pillRule = nullptr;
    QWidget* m_proxiesContainer = nullptr;
    FlowLayout* m_proxiesFlow = nullptr;
    QWidget* m_policyGroupsContainer = nullptr;
    FlowLayout* m_policyGroupsFlow = nullptr;
};
