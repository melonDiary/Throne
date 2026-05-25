#include "include/database/ImportedRulesRepo.h"

namespace Configs {
    ImportedRulesRepo::ImportedRulesRepo(Database& database) : db(database) {
        createTables();
    }

    void ImportedRulesRepo::createTables() const {
        db.exec(R"(
            CREATE TABLE IF NOT EXISTS imported_rules (
                id INTEGER PRIMARY KEY,
                gid INTEGER NOT NULL DEFAULT -1,
                order_idx INTEGER NOT NULL DEFAULT 0,
                raw_type TEXT NOT NULL DEFAULT '',
                raw_value TEXT NOT NULL DEFAULT '',
                policy_name TEXT NOT NULL DEFAULT '',
                enabled INTEGER NOT NULL DEFAULT 1,
                hit_count INTEGER NOT NULL DEFAULT 0
            )
        )");

        auto pragma = db.query("PRAGMA table_info(entity_ids)");
        bool hasCol = false;
        if (pragma) {
            while (pragma->executeStep()) {
                if (pragma->getColumn(1).getText() == std::string("imported_rule_last_id")) {
                    hasCol = true;
                    break;
                }
            }
        }
        if (!hasCol) {
            db.exec("ALTER TABLE entity_ids ADD COLUMN imported_rule_last_id INTEGER NOT NULL DEFAULT 0");
        }
    }

    int ImportedRulesRepo::newImportedRuleID() const {
        auto q = db.query("UPDATE entity_ids SET imported_rule_last_id = imported_rule_last_id + 1 RETURNING imported_rule_last_id");
        if (q && q->executeStep()) return q->getColumn(0).getInt();
        return 0;
    }

    static std::shared_ptr<ImportedRule> rowToImportedRule(SQLite::Statement& stmt) {
        auto r = std::make_shared<ImportedRule>();
        r->id = stmt.getColumn(0).getInt();
        r->gid = stmt.getColumn(1).getInt();
        r->order_idx = stmt.getColumn(2).getInt();
        r->raw_type = QString::fromStdString(stmt.getColumn(3).getText());
        r->raw_value = QString::fromStdString(stmt.getColumn(4).getText());
        r->policy_name = QString::fromStdString(stmt.getColumn(5).getText());
        r->enabled = stmt.getColumn(6).getInt() != 0;
        r->hit_count = stmt.getColumn(7).getInt();
        return r;
    }

    std::shared_ptr<ImportedRule> ImportedRulesRepo::NewImportedRule() {
        return std::make_shared<ImportedRule>();
    }

    void ImportedRulesRepo::ReplaceForGid(int gid, const QList<std::shared_ptr<ImportedRule>>& rules) {
        db.exec("DELETE FROM imported_rules WHERE gid = ?", gid);
        int order = 0;
        for (const auto& r : rules) {
            if (r->id < 0) r->id = newImportedRuleID();
            r->gid = gid;
            r->order_idx = order++;
            db.exec(R"(
                INSERT OR REPLACE INTO imported_rules
                (id, gid, order_idx, raw_type, raw_value, policy_name, enabled, hit_count)
                VALUES (?, ?, ?, ?, ?, ?, ?, ?)
            )",
                r->id, r->gid, r->order_idx,
                r->raw_type.toStdString(),
                r->raw_value.toStdString(),
                r->policy_name.toStdString(),
                r->enabled ? 1 : 0,
                r->hit_count
            );
        }
    }

    QList<std::shared_ptr<ImportedRule>> ImportedRulesRepo::GetAll() const {
        QList<std::shared_ptr<ImportedRule>> out;
        auto q = db.query(
            "SELECT id, gid, order_idx, raw_type, raw_value, policy_name, enabled, hit_count "
            "FROM imported_rules ORDER BY gid, order_idx");
        if (!q) return out;
        while (q->executeStep()) out.append(rowToImportedRule(*q));
        return out;
    }

    QList<std::shared_ptr<ImportedRule>> ImportedRulesRepo::GetByGid(int gid) const {
        QList<std::shared_ptr<ImportedRule>> out;
        auto q = db.query(
            "SELECT id, gid, order_idx, raw_type, raw_value, policy_name, enabled, hit_count "
            "FROM imported_rules WHERE gid = ? ORDER BY order_idx", gid);
        if (!q) return out;
        while (q->executeStep()) out.append(rowToImportedRule(*q));
        return out;
    }

    void ImportedRulesRepo::SetEnabled(int id, bool enabled) {
        db.exec("UPDATE imported_rules SET enabled = ? WHERE id = ?", enabled ? 1 : 0, id);
    }

    void ImportedRulesRepo::Delete(int id) {
        db.exec("DELETE FROM imported_rules WHERE id = ?", id);
    }

    void ImportedRulesRepo::ResetAllHitCounts() {
        db.exec("UPDATE imported_rules SET hit_count = 0");
    }
}
