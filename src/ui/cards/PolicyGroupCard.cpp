#include "include/ui/cards/PolicyGroupCard.h"

#include "include/database/DatabaseManager.h"
#include "include/database/ProfilesRepo.h"
#include "include/database/PolicyGroupsRepo.h"
#include "include/database/entities/PolicyGroup.h"
#include "include/database/entities/Profile.h"
#include "include/global/Configs.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QVBoxLayout>

namespace {
QString typeLabelFor(const QString& type) {
    if (type == "select") return QObject::tr("Manual select");
    if (type == "url-test") return QObject::tr("Auto by latency");
    if (type == "fallback") return QObject::tr("Fallback");
    if (type == "load-balance") return QObject::tr("Load balance");
    if (type == "smart") return QObject::tr("Smart");
    return type;
}
}

PolicyGroupCard::PolicyGroupCard(std::shared_ptr<Configs::PolicyGroup> pg, QWidget* parent)
    : Card(pg ? pg->name : QString(), parent), m_pg(std::move(pg)) {
    setFixedSize(180, 96);
    setCursor(Qt::PointingHandCursor);

    m_typeBadge = new QLabel(this);
    m_typeBadge->setStyleSheet(
        "color: rgba(0,0,0,0.45);"
        "font-size: 10px;"
        "text-transform: uppercase;"
    );

    m_nameLabel = new QLabel(this);
    m_nameLabel->setStyleSheet("font-weight: 600; font-size: 13px;");

    m_selectedLabel = new QLabel(this);
    m_selectedLabel->setStyleSheet("color: palette(highlight); font-size: 11px;");

    bodyLayout()->addWidget(m_typeBadge);
    bodyLayout()->addWidget(m_nameLabel);
    bodyLayout()->addStretch(1);
    bodyLayout()->addWidget(m_selectedLabel);

    refresh();
}

int PolicyGroupCard::policyGroupId() const {
    return m_pg ? m_pg->id : -1;
}

void PolicyGroupCard::refresh() {
    if (!m_pg) return;
    m_typeBadge->setText(typeLabelFor(m_pg->type));
    m_nameLabel->setText(m_pg->name);

    QString selected;
    if (m_pg->selected_member_idx >= 0 && m_pg->selected_member_idx < m_pg->members.size()) {
        const auto& m = m_pg->members[m_pg->selected_member_idx];
        if (m.kind == Configs::PolicyMember::Profile) {
            if (auto p = Configs::dataManager->profilesRepo->GetProfile(m.id)) {
                selected = p->name;
            }
        } else if (m.kind == Configs::PolicyMember::Group) {
            if (auto g = Configs::dataManager->policyGroupsRepo->GetPolicyGroup(m.id)) {
                selected = g->name;
            }
        }
    }
    m_selectedLabel->setText(selected);
}

void PolicyGroupCard::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        emit requestSelectMember(policyGroupId());
    }
    Card::mouseReleaseEvent(event);
}
