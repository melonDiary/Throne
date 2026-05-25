#pragma once

#include "Database.h"
#include "include/database/entities/ImportedRule.h"
#include <QList>
#include <memory>

namespace Configs {
    class ImportedRulesRepo {
    private:
        Database& db;

        void createTables() const;

        int newImportedRuleID() const;

    public:
        explicit ImportedRulesRepo(Database& database);

        std::shared_ptr<ImportedRule> NewImportedRule();

        // Replace all imported rules belonging to gid with the provided list (preserves order).
        void ReplaceForGid(int gid, const QList<std::shared_ptr<ImportedRule>>& rules);

        QList<std::shared_ptr<ImportedRule>> GetAll() const;

        QList<std::shared_ptr<ImportedRule>> GetByGid(int gid) const;

        void SetEnabled(int id, bool enabled);

        void Delete(int id);

        void ResetAllHitCounts();
    };
}
