#include "include/ui/shell/SideBar.h"

#include <QButtonGroup>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

using ThroneShell::PageId;

SideBar::SideBar(QWidget* parent) : QWidget(parent) {
    setObjectName("ThroneSideBar");
    setFixedWidth(184);
    setStyleSheet(
        "QWidget#ThroneSideBar {"
        "  background: palette(window);"
        "  border-right: 1px solid rgba(0,0,0,0.08);"
        "}"
        "QPushButton#ThroneSideBarBtn {"
        "  text-align: left;"
        "  padding: 6px 8px 6px 14px;"
        "  border: none;"
        "  border-radius: 6px;"
        "  background: transparent;"
        "  color: palette(window-text);"
        "}"
        "QPushButton#ThroneSideBarBtnSub {"
        "  text-align: left;"
        "  padding: 5px 8px 5px 26px;"
        "  border: none;"
        "  border-radius: 6px;"
        "  background: transparent;"
        "  color: palette(window-text);"
        "}"
        "QPushButton#ThroneSideBarBtn:hover,"
        "QPushButton#ThroneSideBarBtnSub:hover {"
        "  background: rgba(0,0,0,0.05);"
        "}"
        "QPushButton#ThroneSideBarBtn:checked,"
        "QPushButton#ThroneSideBarBtnSub:checked {"
        "  background: rgba(0,122,255,0.12);"
        "  color: #007aff;"
        "  font-weight: 600;"
        "}"
        "QLabel#ThroneSideBarHeader {"
        "  color: rgba(0,0,0,0.45);"
        "  padding: 12px 8px 2px 10px;"
        "  font-size: 10px;"
        "  font-weight: 600;"
        "  text-transform: uppercase;"
        "  letter-spacing: 0.6px;"
        "}"
    );

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(8, 12, 8, 12);
    m_layout->setSpacing(2);

    m_group = new QButtonGroup(this);
    m_group->setExclusive(true);

    addEntry(tr("Activity"), PageId::Activity, false, ":/icons/icons/sidebar/activity.svg");
    addEntry(tr("Overview"), PageId::Overview, false, ":/icons/icons/sidebar/overview.svg");

    addGroupHeader(tr("Clients"));
    addEntry(tr("Processes"), PageId::Processes, true, ":/icons/icons/sidebar/processes.svg");
    addEntry(tr("Devices"), PageId::Devices, true, ":/icons/icons/sidebar/devices.svg");

    addGroupHeader(tr("Proxy"));
    addEntry(tr("Policy"), PageId::Policy, true, ":/icons/icons/sidebar/policy.svg");
    addEntry(tr("Rules"), PageId::Rules, true, ":/icons/icons/sidebar/rules.svg");

    addGroupHeader(tr("HTTP"));
    addEntry(tr("Capture"), PageId::HttpCapture, true, ":/icons/icons/sidebar/capture.svg");
    addEntry(tr("Decrypt"), PageId::HttpDecrypt, true, ":/icons/icons/sidebar/decrypt.svg");
    addEntry(tr("Rewrite"), PageId::HttpRewrite, true, ":/icons/icons/sidebar/rewrite.svg");

    m_layout->addSpacing(8);
    addEntry(tr("More"), PageId::More, false, ":/icons/icons/sidebar/more.svg");
    addEntry(tr("Panel"), PageId::Panel, false, ":/icons/icons/sidebar/panel.svg");

    m_layout->addStretch();

    connect(m_group, &QButtonGroup::idClicked, this, [this](int id) {
        emit pageChanged(static_cast<PageId>(id));
    });
}

void SideBar::setCurrentPage(PageId id) {
    auto btn = m_buttons.value(static_cast<int>(id), nullptr);
    if (!btn) return;
    QSignalBlocker blocker(m_group);
    btn->setChecked(true);
}

PageId SideBar::currentPage() const {
    int id = m_group->checkedId();
    if (id < 0) return PageId::Activity;
    return static_cast<PageId>(id);
}

void SideBar::addEntry(const QString& text, PageId id, bool indented, const QString& iconResource) {
    auto* btn = new QPushButton(text, this);
    btn->setObjectName(indented ? "ThroneSideBarBtnSub" : "ThroneSideBarBtn");
    btn->setCheckable(true);
    btn->setFlat(true);
    btn->setCursor(Qt::PointingHandCursor);
    if (!iconResource.isEmpty()) {
        btn->setIcon(QIcon(iconResource));
        btn->setIconSize(QSize(15, 15));
    }
    m_group->addButton(btn, static_cast<int>(id));
    m_buttons.insert(static_cast<int>(id), btn);
    m_layout->addWidget(btn);
}

void SideBar::addGroupHeader(const QString& text) {
    auto* lbl = new QLabel(text, this);
    lbl->setObjectName("ThroneSideBarHeader");
    m_layout->addWidget(lbl);
}
