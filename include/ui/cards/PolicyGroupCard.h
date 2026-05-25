#pragma once

#include "include/ui/cards/Card.h"
#include <memory>

namespace Configs {
    class PolicyGroup;
}

class QLabel;

class PolicyGroupCard : public Card {
    Q_OBJECT
public:
    explicit PolicyGroupCard(std::shared_ptr<Configs::PolicyGroup> pg, QWidget* parent = nullptr);

    int policyGroupId() const;
    void refresh();

signals:
    void requestSelectMember(int policyGroupId);

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    std::shared_ptr<Configs::PolicyGroup> m_pg;
    QLabel* m_typeBadge = nullptr;
    QLabel* m_nameLabel = nullptr;
    QLabel* m_selectedLabel = nullptr;
};
