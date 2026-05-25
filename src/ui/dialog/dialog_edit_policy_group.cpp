#include "include/ui/dialog/dialog_edit_policy_group.h"

#include "include/database/DatabaseManager.h"
#include "include/database/PolicyGroupsRepo.h"
#include "include/database/ProfilesRepo.h"
#include "include/database/entities/PolicyGroup.h"
#include "include/global/Configs.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {
constexpr int RoleKind = Qt::UserRole + 1;
constexpr int RoleId = Qt::UserRole + 2;

QString typeLabel(const QString& type) {
    if (type == "select") return QObject::tr("Manual select");
    if (type == "url-test") return QObject::tr("Auto by latency");
    if (type == "fallback") return QObject::tr("Fallback");
    if (type == "load-balance") return QObject::tr("Load balance");
    if (type == "smart") return QObject::tr("Smart");
    return type;
}
}

DialogEditPolicyGroup::DialogEditPolicyGroup(std::shared_ptr<Configs::PolicyGroup> pg, QWidget* parent)
    : QDialog(parent), m_pg(std::move(pg)) {
    setWindowTitle(tr("Edit Policy Group"));
    setMinimumSize(520, 480);

    auto* root = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    m_nameEdit = new QLineEdit(this);
    m_typeCombo = new QComboBox(this);
    const QStringList types = {"select", "url-test", "fallback", "load-balance", "smart"};
    for (const auto& t : types) m_typeCombo->addItem(typeLabel(t), t);

    m_testUrlEdit = new QLineEdit(this);
    m_testUrlEdit->setPlaceholderText("http://www.gstatic.com/generate_204");

    m_intervalSpin = new QSpinBox(this);
    m_intervalSpin->setRange(0, 86400);
    m_intervalSpin->setSuffix(tr(" s"));

    form->addRow(tr("Name"), m_nameEdit);
    form->addRow(tr("Type"), m_typeCombo);
    form->addRow(tr("Test URL"), m_testUrlEdit);
    form->addRow(tr("Test Interval"), m_intervalSpin);
    root->addLayout(form);

    auto* membersLabel = new QLabel(tr("Members"), this);
    membersLabel->setStyleSheet("font-weight: 600;");
    root->addWidget(membersLabel);

    auto* listsRow = new QHBoxLayout();
    m_availableList = new QListWidget(this);
    m_selectedList = new QListWidget(this);
    m_availableList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_selectedList->setSelectionMode(QAbstractItemView::ExtendedSelection);

    auto* btnCol = new QVBoxLayout();
    auto* addBtn = new QPushButton(tr("Add →"), this);
    auto* removeBtn = new QPushButton(tr("← Remove"), this);
    auto* upBtn = new QPushButton(tr("Up"), this);
    auto* downBtn = new QPushButton(tr("Down"), this);
    btnCol->addStretch(1);
    btnCol->addWidget(addBtn);
    btnCol->addWidget(removeBtn);
    btnCol->addSpacing(8);
    btnCol->addWidget(upBtn);
    btnCol->addWidget(downBtn);
    btnCol->addStretch(1);

    listsRow->addWidget(m_availableList, 1);
    listsRow->addLayout(btnCol);
    listsRow->addWidget(m_selectedList, 1);
    root->addLayout(listsRow, 1);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttonBox);

    connect(addBtn, &QPushButton::clicked, this, [this]() { moveSelected(m_availableList, m_selectedList); });
    connect(removeBtn, &QPushButton::clicked, this, [this]() { moveSelected(m_selectedList, m_availableList); });
    connect(upBtn, &QPushButton::clicked, this, [this]() {
        int row = m_selectedList->currentRow();
        if (row > 0) {
            auto* item = m_selectedList->takeItem(row);
            m_selectedList->insertItem(row - 1, item);
            m_selectedList->setCurrentRow(row - 1);
        }
    });
    connect(downBtn, &QPushButton::clicked, this, [this]() {
        int row = m_selectedList->currentRow();
        if (row >= 0 && row < m_selectedList->count() - 1) {
            auto* item = m_selectedList->takeItem(row);
            m_selectedList->insertItem(row + 1, item);
            m_selectedList->setCurrentRow(row + 1);
        }
    });

    if (m_pg) {
        m_nameEdit->setText(m_pg->name);
        int idx = m_typeCombo->findData(m_pg->type);
        if (idx >= 0) m_typeCombo->setCurrentIndex(idx);
        m_testUrlEdit->setText(m_pg->test_url);
        m_intervalSpin->setValue(m_pg->test_interval);
    }

    populateAvailable();
}

void DialogEditPolicyGroup::populateAvailable() {
    QSet<QPair<int,int>> selectedKeys;
    if (m_pg) {
        for (const auto& m : m_pg->members) {
            selectedKeys.insert({m.kind, m.id});
            auto* item = new QListWidgetItem();
            QString label;
            if (m.kind == Configs::PolicyMember::Profile) {
                if (auto p = Configs::dataManager->profilesRepo->GetProfile(m.id)) {
                    label = QString("[%1] %2").arg(tr("Proxy"), p->name);
                }
            } else {
                if (auto g = Configs::dataManager->policyGroupsRepo->GetPolicyGroup(m.id)) {
                    label = QString("[%1] %2").arg(tr("Group"), g->name);
                }
            }
            if (label.isEmpty()) label = QString("#%1").arg(m.id);
            item->setText(label);
            item->setData(RoleKind, m.kind);
            item->setData(RoleId, m.id);
            m_selectedList->addItem(item);
        }
    }

    auto profiles = Configs::dataManager->profilesRepo->GetAllProfileIDNameMapped();
    for (const auto& [id, name] : profiles) {
        if (selectedKeys.contains({Configs::PolicyMember::Profile, id})) continue;
        auto* item = new QListWidgetItem(QString("[%1] %2").arg(tr("Proxy"), name));
        item->setData(RoleKind, static_cast<int>(Configs::PolicyMember::Profile));
        item->setData(RoleId, id);
        m_availableList->addItem(item);
    }

    auto groups = Configs::dataManager->policyGroupsRepo->GetAllPolicyGroups();
    for (const auto& g : groups) {
        if (!g) continue;
        if (m_pg && g->id == m_pg->id) continue; // avoid self-reference
        if (selectedKeys.contains({Configs::PolicyMember::Group, g->id})) continue;
        auto* item = new QListWidgetItem(QString("[%1] %2").arg(tr("Group"), g->name));
        item->setData(RoleKind, static_cast<int>(Configs::PolicyMember::Group));
        item->setData(RoleId, g->id);
        m_availableList->addItem(item);
    }
}

void DialogEditPolicyGroup::moveSelected(QListWidget* from, QListWidget* to) {
    const auto items = from->selectedItems();
    for (auto* item : items) {
        int row = from->row(item);
        auto* taken = from->takeItem(row);
        to->addItem(taken);
    }
}

void DialogEditPolicyGroup::accept() {
    if (!m_pg) {
        QDialog::reject();
        return;
    }
    m_pg->name = m_nameEdit->text().trimmed();
    if (m_pg->name.isEmpty()) m_pg->name = tr("Untitled");
    m_pg->type = m_typeCombo->currentData().toString();
    m_pg->test_url = m_testUrlEdit->text().trimmed();
    m_pg->test_interval = m_intervalSpin->value();

    m_pg->members.clear();
    for (int i = 0; i < m_selectedList->count(); ++i) {
        auto* item = m_selectedList->item(i);
        Configs::PolicyMember pm;
        pm.kind = item->data(RoleKind).toInt();
        pm.id = item->data(RoleId).toInt();
        m_pg->members.append(pm);
    }
    if (m_pg->selected_member_idx >= m_pg->members.size()) m_pg->selected_member_idx = 0;

    QDialog::accept();
}
