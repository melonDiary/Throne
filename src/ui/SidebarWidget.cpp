#include "include/ui/SidebarWidget.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>

SidebarWidget::SidebarWidget(QWidget *parent) : QWidget(parent) {
    setFixedWidth(180);
    setObjectName("SidebarWidget");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 16, 12, 16);
    layout->setSpacing(2);

    m_buttonGroup = new QButtonGroup(this);
    m_buttonGroup->setExclusive(true);

    // Helper to add a section label
    auto addSection = [&](const QString &text) {
        auto *lbl = new QLabel(text);
        lbl->setObjectName("SidebarSectionLabel");
        lbl->setContentsMargins(8, 12, 0, 4);
        layout->addWidget(lbl);
    };

    // Helper to add a nav button
    auto addNav = [&](const QString &label, int id) {
        auto *btn = new QPushButton(label, this);
        btn->setCheckable(true);
        btn->setObjectName("SidebarNavButton");
        btn->setMinimumHeight(32);
        layout->addWidget(btn);
        m_buttons.append(btn);
        m_buttonGroup->addButton(btn, id);
        return btn;
    };

    // Main section (no label, like Surge)
    addNav("Activity", Dashboard);
    addNav("Overview", Overview);

    // Clients
    addSection("Clients");
    addNav("  Process", Requests);
    addNav("  Device", Dns);

    // Proxies
    addSection("Proxies");
    addNav("  Policy", Policy);
    addNav("  Rule", Rule);

    // Logs
    addSection("Logs");
    addNav("  Logs", Logs);

    // More
    addSection("More");
    addNav("  Settings", Settings);

    layout->addStretch();

    connect(m_buttonGroup, &QButtonGroup::idClicked, this, &SidebarWidget::pageActivated);

    // Default to Dashboard
    m_buttons[Dashboard]->setChecked(true);
}

void SidebarWidget::setCurrentPage(int index) {
    if (index >= 0 && index < m_buttons.size()) {
        m_buttons[index]->setChecked(true);
    }
}
