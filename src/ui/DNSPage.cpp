#include "include/ui/DNSPage.h"

#include "include/global/Configs.hpp"
#include "include/ui/setting/dialog_basic_settings.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>

// DNS query logging isn't exposed by the core, so this page shows the active DNS
// configuration (read from SettingsRepo) and links to the existing settings dialog.
// ponytail: snapshot at construction; DNS config changes need a relaunch to reflect.
static void dnsRow(QFormLayout *form, const QString &label, const QString &value) {
    auto *l = new QLabel(label);
    l->setObjectName("DnsLabel");
    auto *v = new QLabel(value.isEmpty() ? "-" : value);
    v->setObjectName("DnsValue");
    form->addRow(l, v);
}

DNSPage::DNSPage(QWidget *parent) : QWidget(parent) {
    setObjectName("DNSPage");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 8, 20, 16);
    layout->setSpacing(8);

    auto *title = new QLabel("DNS");
    title->setObjectName("PageTitle");
    layout->addWidget(title);

    auto *card = new QFrame();
    card->setObjectName("DNSPlaceholder");
    card->setAttribute(Qt::WA_StyledBackground, true);
    auto *form = new QFormLayout(card);
    form->setContentsMargins(20, 16, 20, 16);
    form->setSpacing(8);

    auto *s = Configs::dataManager->settingsRepo.get();
    dnsRow(form, "Remote DNS", s->remote_dns);
    dnsRow(form, "Remote Strategy", s->remote_dns_strategy);
    dnsRow(form, "Direct DNS", s->direct_dns);
    dnsRow(form, "Direct Strategy", s->direct_dns_strategy);
    dnsRow(form, "Cache", s->dns_disable_cache ? "Disabled" : QString::number(s->dns_cache_capacity));
    dnsRow(form, "DNS Routing", s->enable_dns_routing ? "On" : "Off");
    dnsRow(form, "DNS Server", s->enable_dns_server ? QString("Port %1").arg(s->dns_server_listen_port) : "Off");
    layout->addWidget(card);

    auto *edit = new QPushButton("Edit DNS Settings...");
    edit->setObjectName("EditButton");
    connect(edit, &QPushButton::clicked, this, [this] {
        auto *dlg = new DialogBasicSettings(this);
        connect(dlg, &QDialog::finished, dlg, &QObject::deleteLater);
        dlg->show();
    });
    layout->addWidget(edit, 0, Qt::AlignLeft);

    layout->addStretch();
}
