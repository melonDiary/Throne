#pragma once

#include <QWidget>

class PillToggle;
class QLabel;
class QHBoxLayout;
class QToolButton;

class TopBar : public QWidget {
    Q_OBJECT
public:
    explicit TopBar(QWidget* parent = nullptr);

    PillToggle* systemProxyToggle() const { return m_systemProxy; }
    PillToggle* vpnToggle() const { return m_vpn; }

    void setWarning(const QString& text);
    void clearWarning();

private:
    PillToggle* m_systemProxy = nullptr;
    PillToggle* m_vpn = nullptr;
    QWidget* m_warningChip = nullptr;
    QLabel* m_warningLabel = nullptr;
    QToolButton* m_warningClose = nullptr;
    QHBoxLayout* m_layout = nullptr;
};
