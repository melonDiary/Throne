#include "include/ui/cards/NetworkInfoCard.h"

#include <QFormLayout>
#include <QLabel>

namespace {
QLabel* makeValueLabel(const QString& initial, QWidget* parent) {
    auto* l = new QLabel(initial, parent);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return l;
}
}

NetworkInfoCard::NetworkInfoCard(QWidget* parent) : Card(tr("Network"), parent) {
    auto* form = new QWidget(this);
    auto* layout = new QFormLayout(form);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(12);
    layout->setVerticalSpacing(6);
    layout->setLabelAlignment(Qt::AlignLeft);

    m_networkValue = makeValueLabel(tr("—"), form);
    m_profileValue = makeValueLabel(tr("—"), form);
    m_modeValue = makeValueLabel(tr("—"), form);
    m_ipValue = makeValueLabel(tr("—"), form);

    layout->addRow(tr("Network"), m_networkValue);
    layout->addRow(tr("Active profile"), m_profileValue);
    layout->addRow(tr("Outbound mode"), m_modeValue);
    layout->addRow(tr("External IP"), m_ipValue);

    setBody(form);
}

void NetworkInfoCard::setNetworkName(const QString& name) {
    m_networkValue->setText(name.isEmpty() ? tr("—") : name);
}

void NetworkInfoCard::setActiveProfileName(const QString& name) {
    m_profileValue->setText(name.isEmpty() ? tr("—") : name);
}

void NetworkInfoCard::setOutboundMode(const QString& mode) {
    m_modeValue->setText(mode.isEmpty() ? tr("—") : mode);
}

void NetworkInfoCard::setExternalIp(const QString& ip, const QString& country) {
    if (ip.isEmpty()) {
        m_ipValue->setText(tr("—"));
    } else if (country.isEmpty()) {
        m_ipValue->setText(ip);
    } else {
        m_ipValue->setText(QString("%1 (%2)").arg(ip, country));
    }
}
