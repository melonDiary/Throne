#include "include/ui/pages/PolicyPage.h"

#include "include/database/DatabaseManager.h"
#include "include/database/GroupsRepo.h"
#include "include/database/PolicyGroupsRepo.h"
#include "include/database/ProfilesRepo.h"
#include "include/database/SettingsRepo.h"
#include "include/database/entities/Group.h"
#include "include/database/entities/PolicyGroup.h"
#include "include/database/entities/Profile.h"
#include "include/global/Configs.hpp"
#include "include/ui/cards/AddCard.h"
#include "include/ui/cards/PolicyGroupCard.h"
#include "include/ui/cards/ProxyCard.h"
#include "include/ui/dialog/dialog_edit_policy_group.h"
#include "include/ui/shell/PillToggle.h"
#include "include/ui/widgets/FlowLayout.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QTabWidget>
#include <QVBoxLayout>

PolicyPage::PolicyPage(QTabWidget* groupTabs, QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 8, 12, 8);
    root->setSpacing(8);

    auto* topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->setSpacing(8);

    m_manageGroupsButton = new QPushButton(tr("Manage Groups"), this);
    m_updateSubscriptionButton = new QPushButton(tr("Update Subscription"), this);

    topRow->addWidget(m_manageGroupsButton);
    topRow->addWidget(m_updateSubscriptionButton);
    topRow->addStretch(1);

    root->addLayout(topRow);

    // Routing mode pill bar: Direct | Global | Rule.
    m_pillDirect = new PillToggle(tr("Direct"), this);
    m_pillGlobal = new PillToggle(tr("Global"), this);
    m_pillRule = new PillToggle(tr("Rule"), this);
    m_pillDirect->setCheckable(true);
    m_pillGlobal->setCheckable(true);
    m_pillRule->setCheckable(true);

    auto* pillRow = new QHBoxLayout();
    pillRow->setContentsMargins(0, 0, 0, 0);
    pillRow->setSpacing(6);
    pillRow->addStretch(1);
    pillRow->addWidget(m_pillDirect);
    pillRow->addWidget(m_pillGlobal);
    pillRow->addWidget(m_pillRule);
    pillRow->addStretch(1);
    root->addLayout(pillRow);

    auto modeClicked = [this](const QString& mode) {
        setRoutingModeUI(mode);
        if (Configs::dataManager->settingsRepo->routing_mode != mode) {
            Configs::dataManager->settingsRepo->routing_mode = mode;
            Configs::dataManager->settingsRepo->Save();
        }
        emit routingModeChanged(mode);
    };
    connect(m_pillDirect, &QPushButton::clicked, this, [=]() { modeClicked("direct"); });
    connect(m_pillGlobal, &QPushButton::clicked, this, [=]() { modeClicked("global"); });
    connect(m_pillRule, &QPushButton::clicked, this, [=]() { modeClicked("rule"); });

    setRoutingModeUI(Configs::dataManager->settingsRepo->routing_mode);

    if (groupTabs) {
        root->addWidget(groupTabs, 1);
        connect(groupTabs, &QTabWidget::currentChanged, this, [this](int) {
            reloadProxies();
            reloadPolicyGroups();
        });
    }

    // Proxies section: title + scrollable flow layout of ProxyCard + "+" card.
    auto* proxiesTitle = new QLabel(tr("Proxies"), this);
    proxiesTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: palette(text);");
    root->addWidget(proxiesTitle);

    auto* proxiesScroll = new QScrollArea(this);
    proxiesScroll->setWidgetResizable(true);
    proxiesScroll->setFrameShape(QFrame::NoFrame);
    m_proxiesContainer = new QWidget(proxiesScroll);
    m_proxiesFlow = new FlowLayout(m_proxiesContainer, 0, 8, 8);
    m_proxiesContainer->setLayout(m_proxiesFlow);
    proxiesScroll->setWidget(m_proxiesContainer);
    root->addWidget(proxiesScroll, 2);

    // Policy groups section: title + scrollable flow layout of PolicyGroupCard + "+" card.
    auto* sectionTitle = new QLabel(tr("Policy Groups"), this);
    sectionTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: palette(text);");
    root->addWidget(sectionTitle);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    m_policyGroupsContainer = new QWidget(scroll);
    m_policyGroupsFlow = new FlowLayout(m_policyGroupsContainer, 0, 8, 8);
    m_policyGroupsContainer->setLayout(m_policyGroupsFlow);
    scroll->setWidget(m_policyGroupsContainer);
    root->addWidget(scroll, 3);

    reloadProxies();
    reloadPolicyGroups();
}

void PolicyPage::reloadProxies() {
    if (!m_proxiesFlow) return;

    while (auto* item = m_proxiesFlow->takeAt(0)) {
        if (auto* w = item->widget()) w->deleteLater();
        delete item;
    }

    int gid = Configs::dataManager->settingsRepo->current_group;
    QList<int> ids;
    if (gid >= 0) {
        if (auto g = Configs::dataManager->groupsRepo->GetGroup(gid)) ids = g->Profiles();
    }
    auto profiles = ids.isEmpty()
        ? QList<std::shared_ptr<Configs::Profile>>()
        : Configs::dataManager->profilesRepo->GetProfileBatch(ids);

    for (const auto& p : profiles) {
        if (!p) continue;
        auto* card = new ProxyCard(p, m_proxiesContainer);
        connect(card, &ProxyCard::requestTestLatency, this, &PolicyPage::requestTestLatency);
        m_proxiesFlow->addWidget(card);
    }

    auto* addCard = new AddCard(tr("Add proxy"), m_proxiesContainer);
    connect(addCard, &AddCard::clicked, this, [this, addCard]() { showAddProxyMenu(addCard); });
    m_proxiesFlow->addWidget(addCard);
}

void PolicyPage::reloadPolicyGroups() {
    if (!m_policyGroupsFlow) return;

    while (auto* item = m_policyGroupsFlow->takeAt(0)) {
        if (auto* w = item->widget()) w->deleteLater();
        delete item;
    }

    int gid = Configs::dataManager->settingsRepo->current_group;
    auto groups = (gid >= 0)
        ? Configs::dataManager->policyGroupsRepo->GetPolicyGroupsByGid(gid)
        : Configs::dataManager->policyGroupsRepo->GetAllPolicyGroups();

    // Always include user-created policy groups (gid=-1), regardless of which
    // subscription tab is currently active.
    if (gid >= 0) {
        auto userGroups = Configs::dataManager->policyGroupsRepo->GetPolicyGroupsByGid(-1);
        groups.append(userGroups);
    }

    for (const auto& pg : groups) {
        if (!pg) continue;
        auto* card = new PolicyGroupCard(pg, m_policyGroupsContainer);
        connect(card, &PolicyGroupCard::requestSelectMember, this, [this, card](int pgId) {
            auto pg = Configs::dataManager->policyGroupsRepo->GetPolicyGroup(pgId);
            if (!pg || pg->members.isEmpty()) return;
            QMenu menu(this);
            for (int i = 0; i < pg->members.size(); ++i) {
                const auto& m = pg->members[i];
                QString label;
                if (m.kind == Configs::PolicyMember::Profile) {
                    if (auto p = Configs::dataManager->profilesRepo->GetProfile(m.id)) label = p->name;
                } else {
                    if (auto g = Configs::dataManager->policyGroupsRepo->GetPolicyGroup(m.id)) label = g->name;
                }
                if (label.isEmpty()) label = QString("#%1").arg(i);
                auto* act = menu.addAction(label);
                if (i == pg->selected_member_idx) {
                    act->setCheckable(true);
                    act->setChecked(true);
                }
                connect(act, &QAction::triggered, this, [pg, i, card]() {
                    pg->selected_member_idx = i;
                    Configs::dataManager->policyGroupsRepo->Save(pg);
                    card->refresh();
                });
            }
            menu.exec(QCursor::pos());
        });
        m_policyGroupsFlow->addWidget(card);
    }

    auto* addCard = new AddCard(tr("Add policy group"), m_policyGroupsContainer);
    connect(addCard, &AddCard::clicked, this, [this]() {
        auto pg = Configs::dataManager->policyGroupsRepo->NewPolicyGroup();
        pg->gid = -1;
        DialogEditPolicyGroup dialog(pg, this);
        if (dialog.exec() == QDialog::Accepted) {
            Configs::dataManager->policyGroupsRepo->AddPolicyGroup(pg);
            reloadPolicyGroups();
        }
    });
    m_policyGroupsFlow->addWidget(addCard);
}

void PolicyPage::syncRoutingMode(const QString& mode) {
    setRoutingModeUI(mode);
}

void PolicyPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    reloadProxies();
    reloadPolicyGroups();
}

void PolicyPage::setRoutingModeUI(const QString& mode) {
    if (m_pillDirect) m_pillDirect->setChecked(mode == "direct");
    if (m_pillGlobal) m_pillGlobal->setChecked(mode == "global");
    if (m_pillRule) m_pillRule->setChecked(mode == "rule");
}

void PolicyPage::showAddProxyMenu(QWidget* anchor) {
    QMenu menu(this);
    auto* subAction = menu.addAction(tr("Add subscription URL"));
    auto* clipAction = menu.addAction(tr("Add from clipboard"));
    auto* manualAction = menu.addAction(tr("Add proxy manually"));
    connect(subAction, &QAction::triggered, this, &PolicyPage::requestAddSubscription);
    connect(clipAction, &QAction::triggered, this, &PolicyPage::requestAddFromClipboard);
    connect(manualAction, &QAction::triggered, this, &PolicyPage::requestAddManualProfile);
    QPoint pos = anchor ? anchor->mapToGlobal(QPoint(0, anchor->height())) : QCursor::pos();
    menu.exec(pos);
}
