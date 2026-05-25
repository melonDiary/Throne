#include "include/ui/pages/RulesPage.h"

#include "include/database/DatabaseManager.h"
#include "include/database/ImportedRulesRepo.h"
#include "include/database/PolicyGroupsRepo.h"
#include "include/database/RoutesRepo.h"
#include "include/database/SettingsRepo.h"
#include "include/database/entities/ImportedRule.h"
#include "include/database/entities/PolicyGroup.h"
#include "include/database/entities/RouteProfile.h"
#include "include/database/entities/RouteRule.h"
#include "include/global/Configs.hpp"
#include "include/ui/setting/RouteItem.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QShowEvent>
#include <QVBoxLayout>

namespace {
constexpr int kRowKindRouteRule = 0;
constexpr int kRowKindImportedRule = 1;

constexpr int kRoleRowKind = Qt::UserRole + 1;
constexpr int kRoleEntityId = Qt::UserRole + 2; // ruleIdx for RouteRule, id for ImportedRule

QString policyLabelForOutbound(int outboundID) {
    using namespace Configs;
    if (outboundID == proxyID) return "PROXY";
    if (outboundID == directID) return "DIRECT";
    if (outboundID == blockID) return "REJECT";
    if (outboundID <= -1000) {
        int pgId = -outboundID - 1000;
        if (auto pg = dataManager->policyGroupsRepo->GetPolicyGroup(pgId)) return pg->name;
        return QString("pg-%1").arg(pgId);
    }
    return QString::number(outboundID);
}

QString summarizeRuleValue(const Configs::RouteRule& rule) {
    QStringList parts;
    auto addList = [&](const QString& key, const QList<QString>& v) {
        if (!v.isEmpty()) parts << QString("%1:%2").arg(key).arg(v.size());
    };
    addList("domain", rule.domain);
    addList("suffix", rule.domain_suffix);
    addList("keyword", rule.domain_keyword);
    addList("regex", rule.domain_regex);
    addList("ip", rule.ip_cidr);
    addList("src_ip", rule.source_ip_cidr);
    addList("port", rule.port);
    addList("port_range", rule.port_range);
    addList("process", rule.process_name);
    addList("path", rule.process_path);
    addList("rule_set", rule.rule_set);
    if (!rule.network.isEmpty()) parts << ("net:" + rule.network);
    if (!rule.protocol.isEmpty()) parts << ("proto:" + rule.protocol);
    if (parts.isEmpty()) return QString();
    return parts.join(", ");
}

QString simpleRuleValueSummary(const Configs::RouteRule& rule) {
    if (!rule.domain_suffix.isEmpty()) {
        if (rule.domain_suffix.size() == 1) return rule.domain_suffix.first();
        return QString("%1 (+%2)").arg(rule.domain_suffix.first()).arg(rule.domain_suffix.size() - 1);
    }
    if (!rule.ip_cidr.isEmpty()) {
        if (rule.ip_cidr.size() == 1) return rule.ip_cidr.first();
        return QString("%1 (+%2)").arg(rule.ip_cidr.first()).arg(rule.ip_cidr.size() - 1);
    }
    if (!rule.process_name.isEmpty()) {
        if (rule.process_name.size() == 1) return rule.process_name.first();
        return QString("%1 (+%2)").arg(rule.process_name.first()).arg(rule.process_name.size() - 1);
    }
    if (!rule.process_path.isEmpty()) {
        if (rule.process_path.size() == 1) return rule.process_path.first();
        return QString("%1 (+%2)").arg(rule.process_path.first()).arg(rule.process_path.size() - 1);
    }
    return QString();
}

QString simpleRuleTypeLabel(int type) {
    using namespace Configs;
    switch (type) {
        case simpleAddressProxy:
        case simpleAddressBypass:
        case simpleAddressBlock:
            return "ADDRESS";
        case simpleProcessNameProxy:
        case simpleProcessNameBypass:
        case simpleProcessNameBlock:
            return "PROCESS-NAME";
        case simpleProcessPathProxy:
        case simpleProcessPathBypass:
        case simpleProcessPathBlock:
            return "PROCESS-PATH";
        default:
            return "RULE";
    }
}
} // namespace

RulesPage::RulesPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 8, 12, 8);
    root->setSpacing(8);

    auto* header = new QVBoxLayout();
    header->setSpacing(2);
    auto* title = new QLabel(tr("Rules"), this);
    title->setStyleSheet("font-size: 18px; font-weight: 600;");
    auto* subtitle = new QLabel(tr("Rules are evaluated top-to-bottom; the first match wins."), this);
    subtitle->setStyleSheet("color: rgba(0,0,0,0.45);");
    header->addWidget(title);
    header->addWidget(subtitle);

    auto* searchRow = new QHBoxLayout();
    searchRow->setContentsMargins(0, 0, 0, 0);
    searchRow->setSpacing(8);
    searchRow->addLayout(header, 1);
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search"));
    m_search->setClearButtonEnabled(true);
    m_search->setFixedWidth(220);
    searchRow->addWidget(m_search);

    root->addLayout(searchRow);

    m_model = new QStandardItemModel(0, 5, this);
    m_model->setHorizontalHeaderLabels({tr(""), tr("ID"), tr("Type"), tr("Value"), tr("Policy")});

    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);

    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    root->addWidget(m_table, 1);

    auto* btnRow = new QHBoxLayout();
    btnRow->setContentsMargins(0, 0, 0, 0);
    btnRow->setSpacing(8);
    m_addBtn = new QPushButton(tr("+"), this);
    m_removeBtn = new QPushButton(tr("−"), this);
    m_resetCountersBtn = new QPushButton(tr("Reset Counters"), this);
    btnRow->addWidget(m_addBtn);
    btnRow->addWidget(m_removeBtn);
    btnRow->addStretch(1);
    btnRow->addWidget(m_resetCountersBtn);
    root->addLayout(btnRow);

    connect(m_search, &QLineEdit::textChanged, m_proxy, &QSortFilterProxyModel::setFilterFixedString);
    connect(m_addBtn, &QPushButton::clicked, this, &RulesPage::onAddClicked);
    connect(m_removeBtn, &QPushButton::clicked, this, &RulesPage::onRemoveClicked);
    connect(m_resetCountersBtn, &QPushButton::clicked, this, &RulesPage::onResetCountersClicked);
    connect(m_model, &QStandardItemModel::itemChanged, this, &RulesPage::onItemChanged);

    reload();
}

void RulesPage::reload() {
    m_loading = true;
    m_model->removeRows(0, m_model->rowCount());

    auto activeRouteId = Configs::dataManager->settingsRepo->current_route_id;
    auto chain = Configs::dataManager->routesRepo->GetRouteProfile(activeRouteId);
    if (chain) {
        for (int i = 0; i < chain->Rules.size(); ++i) {
            const auto& rulePtr = chain->Rules[i];
            if (!rulePtr) continue;
            const auto& rule = *rulePtr;

            QString idLabel = QString("r%1").arg(i);
            QString typeLabel;
            QString valueLabel;
            if (rule.type == Configs::custom) {
                typeLabel = rule.name.isEmpty() ? tr("custom") : rule.name;
                valueLabel = summarizeRuleValue(rule);
            } else {
                typeLabel = simpleRuleTypeLabel(rule.type);
                valueLabel = simpleRuleValueSummary(rule);
            }
            QString policy = policyLabelForOutbound(rule.outboundID);

            auto* enableItem = new QStandardItem();
            enableItem->setCheckable(true);
            enableItem->setCheckState(rule.enabled ? Qt::Checked : Qt::Unchecked);
            enableItem->setData(kRowKindRouteRule, kRoleRowKind);
            enableItem->setData(i, kRoleEntityId);
            QList<QStandardItem*> row;
            row << enableItem
                << new QStandardItem(idLabel)
                << new QStandardItem(typeLabel)
                << new QStandardItem(valueLabel)
                << new QStandardItem(policy);
            m_model->appendRow(row);
        }
    }

    auto imported = Configs::dataManager->importedRulesRepo->GetAll();
    for (const auto& impPtr : imported) {
        if (!impPtr) continue;
        const auto& imp = *impPtr;
        auto* enableItem = new QStandardItem();
        enableItem->setCheckable(true);
        enableItem->setCheckState(imp.enabled ? Qt::Checked : Qt::Unchecked);
        enableItem->setData(kRowKindImportedRule, kRoleRowKind);
        enableItem->setData(imp.id, kRoleEntityId);
        QList<QStandardItem*> row;
        row << enableItem
            << new QStandardItem(QString("i%1").arg(imp.id))
            << new QStandardItem(imp.raw_type)
            << new QStandardItem(imp.raw_value)
            << new QStandardItem(imp.policy_name);
        m_model->appendRow(row);
    }

    m_loading = false;
}

void RulesPage::onItemChanged(QStandardItem* item) {
    if (m_loading || !item || item->column() != 0) return;
    int kind = item->data(kRoleRowKind).toInt();
    int entityId = item->data(kRoleEntityId).toInt();
    bool enabled = (item->checkState() == Qt::Checked);

    if (kind == kRowKindRouteRule) {
        auto chain = Configs::dataManager->routesRepo->GetRouteProfile(
            Configs::dataManager->settingsRepo->current_route_id);
        if (!chain) return;
        if (entityId < 0 || entityId >= chain->Rules.size()) return;
        if (auto& r = chain->Rules[entityId]; r) {
            r->enabled = enabled;
            Configs::dataManager->routesRepo->Save(chain);
        }
    } else if (kind == kRowKindImportedRule) {
        Configs::dataManager->importedRulesRepo->SetEnabled(entityId, enabled);
    }
}

void RulesPage::onAddClicked() {
    auto chain = Configs::dataManager->routesRepo->GetRouteProfile(
        Configs::dataManager->settingsRepo->current_route_id);
    if (!chain) {
        QMessageBox::warning(this, tr("Rules"), tr("No active route profile."));
        return;
    }
    auto editor = new RouteItem(this, chain);
    connect(editor, &RouteItem::settingsChanged, this,
            [this](std::shared_ptr<Configs::RouteProfile> updated) {
                if (updated) Configs::dataManager->routesRepo->Save(updated);
                reload();
            });
    editor->setAttribute(Qt::WA_DeleteOnClose);
    editor->show();
}

void RulesPage::onRemoveClicked() {
    auto selected = m_table->selectionModel()->selectedRows();
    if (selected.isEmpty()) return;
    auto sourceIdx = m_proxy->mapToSource(selected.first());
    auto* enableItem = m_model->item(sourceIdx.row(), 0);
    if (!enableItem) return;
    int kind = enableItem->data(kRoleRowKind).toInt();
    int entityId = enableItem->data(kRoleEntityId).toInt();

    if (QMessageBox::question(this, tr("Delete rule"),
                              tr("Remove the selected rule?"),
                              QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    if (kind == kRowKindRouteRule) {
        auto chain = Configs::dataManager->routesRepo->GetRouteProfile(
            Configs::dataManager->settingsRepo->current_route_id);
        if (!chain) return;
        if (entityId < 0 || entityId >= chain->Rules.size()) return;
        chain->Rules.removeAt(entityId);
        Configs::dataManager->routesRepo->Save(chain);
    } else if (kind == kRowKindImportedRule) {
        Configs::dataManager->importedRulesRepo->Delete(entityId);
    }
    reload();
}

void RulesPage::onResetCountersClicked() {
    Configs::dataManager->importedRulesRepo->ResetAllHitCounts();
    reload();
}

void RulesPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    reload();
}
