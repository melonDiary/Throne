#include "include/ui/SidebarWidget.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QColor>

// Tint a (monochrome) SVG icon to a flat color via SourceIn — gray when idle, white
// when the nav item is selected (blue background). ponytail: one icon, recolored.
static QIcon tintedIcon(const QString &path, const QColor &color) {
    QPixmap pm = QIcon(path).pixmap(QSize(18, 18));
    if (pm.isNull()) return {};
    QPainter p(&pm);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(pm.rect(), color);
    p.end();
    return QIcon(pm);
}

SidebarWidget::SidebarWidget(QWidget *parent) : QWidget(parent) {
    setFixedWidth(180);
    setObjectName("SidebarWidget");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 16, 12, 16);
    layout->setSpacing(2);

    m_buttonGroup = new QButtonGroup(this);
    m_buttonGroup->setExclusive(true);

    auto addSection = [&](const QString &text) {
        auto *lbl = new QLabel(text);
        lbl->setObjectName("SidebarSectionLabel");
        lbl->setContentsMargins(8, 12, 0, 4);
        layout->addWidget(lbl);
    };

    auto addNav = [&](const QString &label, int id, const QString &iconPath) {
        auto *btn = new QPushButton(label, this);
        btn->setCheckable(true);
        btn->setObjectName("SidebarNavButton");
        btn->setMinimumHeight(34);
        btn->setIconSize(QSize(18, 18));
        btn->setIcon(tintedIcon(iconPath, QColor("#8e8e93")));
        connect(btn, &QPushButton::toggled, this, [btn, iconPath](bool checked) {
            btn->setIcon(tintedIcon(iconPath, checked ? QColor("#ffffff") : QColor("#8e8e93")));
        });
        layout->addWidget(btn);
        m_buttons.append(btn);
        m_buttonGroup->addButton(btn, id);
        return btn;
    };

    addNav("Activity", Dashboard, ":/icon/surge/activity.svg");
    addNav("Overview", Overview, ":/icon/surge/overview.svg");

    addSection("Clients");
    addNav("Process", Requests, ":/icon/surge/process.svg");
    addNav("DNS", Dns, ":/icon/surge/dns.svg");

    addSection("Proxies");
    addNav("Policy", Policy, ":/icon/surge/policy.svg");
    addNav("Rule", Rule, ":/icon/surge/rule.svg");

    addSection("Logs");
    addNav("Logs", Logs, ":/icon/surge/logs.svg");

    addSection("More");
    addNav("Settings", Settings, ":/icon/surge/settings.svg");

    layout->addStretch();

    connect(m_buttonGroup, &QButtonGroup::idClicked, this, &SidebarWidget::pageActivated);

    // Default to Dashboard (also tints its icon white via the toggled handler)
    m_buttons[Dashboard]->setChecked(true);
}

void SidebarWidget::setCurrentPage(int index) {
    if (index >= 0 && index < m_buttons.size()) {
        m_buttons[index]->setChecked(true);
    }
}
