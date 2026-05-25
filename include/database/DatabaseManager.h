#pragma once

#include "Database.h"
#include "include/database/SettingsRepo.h"
#include <string>
#include <memory>

namespace Configs {
    class RoutesRepo;
    class GroupsRepo;
    class ProfilesRepo;
    class PolicyGroupsRepo;
    class ImportedRulesRepo;

    void initDB(const std::string& dbPath);

    class DatabaseManager {
    private:
        Database db;

        static void createEntityIdsTable(Database& db);
        void initializeRepos();
    public:
        std::unique_ptr<ProfilesRepo> profilesRepo;
        std::unique_ptr<GroupsRepo> groupsRepo;
        std::unique_ptr<RoutesRepo> routesRepo;
        std::unique_ptr<SettingsRepo> settingsRepo;
        std::unique_ptr<PolicyGroupsRepo> policyGroupsRepo;
        std::unique_ptr<ImportedRulesRepo> importedRulesRepo;

        explicit DatabaseManager(const std::string& dbPath);
        ~DatabaseManager() = default;
        
        // Non-copyable
        DatabaseManager(const DatabaseManager&) = delete;
        DatabaseManager& operator=(const DatabaseManager&) = delete;
        
        // Get the underlying Database reference (for repos to access entity_ids table)
        Database& getDatabase() { return db; }
        const Database& getDatabase() const { return db; }
    };

    inline DatabaseManager* dataManager;
}
