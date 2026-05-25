#pragma once

#include "include/ui/cards/Card.h"

class QLabel;

class NetworkInfoCard : public Card {
    Q_OBJECT
public:
    explicit NetworkInfoCard(QWidget* parent = nullptr);

public slots:
    void setNetworkName(const QString& name);
    void setActiveProfileName(const QString& name);
    void setOutboundMode(const QString& mode);
    void setExternalIp(const QString& ip, const QString& country);

private:
    QLabel* m_networkValue = nullptr;
    QLabel* m_profileValue = nullptr;
    QLabel* m_modeValue = nullptr;
    QLabel* m_ipValue = nullptr;
};
