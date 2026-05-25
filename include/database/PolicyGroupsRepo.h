#pragma once

#include "Database.h"
#include "include/database/entities/PolicyGroup.h"
#include <QList>
#include <memory>

namespace Configs {
    class PolicyGroupsRepo {
    private:
        Database& db;

        void createTables() const;

        int newPolicyGroupID() const;

    public:
        explicit PolicyGroupsRepo(Database& database);

        std::shared_ptr<PolicyGroup> NewPolicyGroup();

        bool AddPolicyGroup(std::shared_ptr<PolicyGroup>& pg);

        bool Save(const std::shared_ptr<PolicyGroup>& pg);

        std::shared_ptr<PolicyGroup> GetPolicyGroup(int id) const;

        void DeletePolicyGroup(int id);

        QList<std::shared_ptr<PolicyGroup>> GetAllPolicyGroups() const;

        QList<std::shared_ptr<PolicyGroup>> GetPolicyGroupsByGid(int gid) const;

        // Replace all policy groups belonging to gid with the provided list.
        // Used by subscription refresh to bulk-replace imported policy groups.
        void ReplaceForGid(int gid, const QList<std::shared_ptr<PolicyGroup>>& groups);
    };
}
