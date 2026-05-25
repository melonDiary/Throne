#pragma once

#include <QList>
#include <QString>

namespace Configs {
    struct PolicyMember {
        enum Kind { Profile = 0, Group = 1 };
        int kind = Profile;
        int id = -1;
    };

    class PolicyGroup {
    public:
        int id = -1;
        int gid = -1;
        QString name;
        QString type = "select";
        QString icon;
        QList<PolicyMember> members;
        int selected_member_idx = 0;
        QString test_url;
        int test_interval = 0;
    };
}
