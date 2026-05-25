#pragma once

#include <QString>

namespace Configs {
    class ImportedRule {
    public:
        int id = -1;
        int gid = -1;
        int order_idx = 0;
        QString raw_type;
        QString raw_value;
        QString policy_name;
        bool enabled = true;
        int hit_count = 0;
    };
}
