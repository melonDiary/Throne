#pragma once

#include "include/ui/cards/Card.h"
#include <memory>

namespace Configs {
    class Profile;
}

class QLabel;

class ProxyCard : public Card {
    Q_OBJECT
public:
    explicit ProxyCard(std::shared_ptr<Configs::Profile> profile, QWidget* parent = nullptr);

    int profileId() const;
    void refresh();

signals:
    void requestTestLatency(int profileId);

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    std::shared_ptr<Configs::Profile> m_profile;
    QLabel* m_typeBadge = nullptr;
    QLabel* m_nameLabel = nullptr;
    QLabel* m_latencyLabel = nullptr;
};
