#include "include/database/PolicyGroupsRepo.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace Configs {
    PolicyGroupsRepo::PolicyGroupsRepo(Database& database) : db(database) {
        createTables();
    }

    void PolicyGroupsRepo::createTables() const {
        db.exec(R"(
            CREATE TABLE IF NOT EXISTS policy_groups (
                id INTEGER PRIMARY KEY,
                gid INTEGER NOT NULL DEFAULT -1,
                name TEXT NOT NULL DEFAULT '',
                type TEXT NOT NULL DEFAULT 'select',
                icon TEXT NOT NULL DEFAULT '',
                members_json TEXT NOT NULL DEFAULT '[]',
                selected_member_idx INTEGER NOT NULL DEFAULT 0,
                test_url TEXT NOT NULL DEFAULT '',
                test_interval INTEGER NOT NULL DEFAULT 0
            )
        )");

        // Add policy_group_last_id to entity_ids if missing.
        auto pragma = db.query("PRAGMA table_info(entity_ids)");
        bool hasCol = false;
        if (pragma) {
            while (pragma->executeStep()) {
                if (pragma->getColumn(1).getText() == std::string("policy_group_last_id")) {
                    hasCol = true;
                    break;
                }
            }
        }
        if (!hasCol) {
            db.exec("ALTER TABLE entity_ids ADD COLUMN policy_group_last_id INTEGER NOT NULL DEFAULT 0");
        }
    }

    int PolicyGroupsRepo::newPolicyGroupID() const {
        auto query = db.query("UPDATE entity_ids SET policy_group_last_id = policy_group_last_id + 1 RETURNING policy_group_last_id");
        if (query && query->executeStep()) {
            return query->getColumn(0).getInt();
        }
        return 0;
    }

    static QString membersToJson(const QList<PolicyMember>& members) {
        QJsonArray arr;
        for (const auto& m : members) {
            QJsonObject obj;
            obj["kind"] = m.kind;
            obj["id"] = m.id;
            arr.append(obj);
        }
        return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
    }

    static QList<PolicyMember> membersFromJson(const QString& s) {
        QList<PolicyMember> out;
        auto doc = QJsonDocument::fromJson(s.toUtf8());
        if (!doc.isArray()) return out;
        for (const auto& v : doc.array()) {
            if (!v.isObject()) continue;
            auto o = v.toObject();
            PolicyMember m;
            m.kind = o["kind"].toInt();
            m.id = o["id"].toInt();
            out.append(m);
        }
        return out;
    }

    static std::shared_ptr<PolicyGroup> rowToPolicyGroup(SQLite::Statement& stmt) {
        auto pg = std::make_shared<PolicyGroup>();
        pg->id = stmt.getColumn(0).getInt();
        pg->gid = stmt.getColumn(1).getInt();
        pg->name = QString::fromStdString(stmt.getColumn(2).getText());
        pg->type = QString::fromStdString(stmt.getColumn(3).getText());
        pg->icon = QString::fromStdString(stmt.getColumn(4).getText());
        pg->members = membersFromJson(QString::fromStdString(stmt.getColumn(5).getText()));
        pg->selected_member_idx = stmt.getColumn(6).getInt();
        pg->test_url = QString::fromStdString(stmt.getColumn(7).getText());
        pg->test_interval = stmt.getColumn(8).getInt();
        return pg;
    }

    std::shared_ptr<PolicyGroup> PolicyGroupsRepo::NewPolicyGroup() {
        return std::make_shared<PolicyGroup>();
    }

    bool PolicyGroupsRepo::AddPolicyGroup(std::shared_ptr<PolicyGroup>& pg) {
        if (pg->id >= 0) return false;
        pg->id = newPolicyGroupID();
        Save(pg);
        return true;
    }

    bool PolicyGroupsRepo::Save(const std::shared_ptr<PolicyGroup>& pg) {
        if (!pg || pg->id < 0) return false;
        db.exec(R"(
            INSERT OR REPLACE INTO policy_groups
            (id, gid, name, type, icon, members_json, selected_member_idx, test_url, test_interval)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
        )",
            pg->id,
            pg->gid,
            pg->name.toStdString(),
            pg->type.toStdString(),
            pg->icon.toStdString(),
            membersToJson(pg->members).toStdString(),
            pg->selected_member_idx,
            pg->test_url.toStdString(),
            pg->test_interval
        );
        return true;
    }

    std::shared_ptr<PolicyGroup> PolicyGroupsRepo::GetPolicyGroup(int id) const {
        auto q = db.query(
            "SELECT id, gid, name, type, icon, members_json, selected_member_idx, test_url, test_interval "
            "FROM policy_groups WHERE id = ?", id);
        if (!q || !q->executeStep()) return nullptr;
        return rowToPolicyGroup(*q);
    }

    void PolicyGroupsRepo::DeletePolicyGroup(int id) {
        db.exec("DELETE FROM policy_groups WHERE id = ?", id);
    }

    QList<std::shared_ptr<PolicyGroup>> PolicyGroupsRepo::GetAllPolicyGroups() const {
        QList<std::shared_ptr<PolicyGroup>> out;
        auto q = db.query(
            "SELECT id, gid, name, type, icon, members_json, selected_member_idx, test_url, test_interval "
            "FROM policy_groups ORDER BY gid, id");
        if (!q) return out;
        while (q->executeStep()) out.append(rowToPolicyGroup(*q));
        return out;
    }

    QList<std::shared_ptr<PolicyGroup>> PolicyGroupsRepo::GetPolicyGroupsByGid(int gid) const {
        QList<std::shared_ptr<PolicyGroup>> out;
        auto q = db.query(
            "SELECT id, gid, name, type, icon, members_json, selected_member_idx, test_url, test_interval "
            "FROM policy_groups WHERE gid = ? ORDER BY id", gid);
        if (!q) return out;
        while (q->executeStep()) out.append(rowToPolicyGroup(*q));
        return out;
    }

    void PolicyGroupsRepo::ReplaceForGid(int gid, const QList<std::shared_ptr<PolicyGroup>>& groups) {
        db.exec("DELETE FROM policy_groups WHERE gid = ?", gid);
        for (const auto& pg : groups) {
            if (pg->id < 0) pg->id = newPolicyGroupID();
            pg->gid = gid;
            Save(pg);
        }
    }
}
