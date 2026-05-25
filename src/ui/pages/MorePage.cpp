#include "include/ui/pages/MorePage.h"

#include "include/ui/cards/IconTile.h"
#include "include/ui/widgets/FlowLayout.h"

#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

MorePage::MorePage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 8, 12, 8);
    root->setSpacing(8);

    auto* title = new QLabel(tr("More"), this);
    title->setStyleSheet("font-size: 18px; font-weight: 600;");
    root->addWidget(title);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* container = new QWidget(scroll);
    auto* flow = new FlowLayout(container, 0, 12, 12);
    container->setLayout(flow);
    scroll->setWidget(container);
    root->addWidget(scroll, 1);

    auto addTile = [&](const QString& glyph, const QString& title, const QString& subtitle,
                       bool enabled, auto&& onClick) {
        auto* tile = new IconTile(glyph, title, subtitle, container);
        tile->setEnabledLook(enabled);
        if (enabled) connect(tile, &IconTile::clicked, this, onClick);
        flow->addWidget(tile);
    };

    addTile("\xE2\x9A\x99\xEF\xB8\x8F", tr("General"), tr("App preferences"), true,
            [this]() { emit requestBasicSettings(); });
    addTile("\xF0\x9F\x8E\xA8", tr("Appearance"), tr("Theme and fonts"), true,
            [this]() { emit requestAppearanceSettings(); });
    addTile("\xF0\x9F\x8C\x90", tr("DNS"), tr("Routing and DNS rules"), true,
            [this]() { emit requestDnsSettings(); });
    addTile("\xF0\x9F\xA7\xA9", tr("Modules"), tr("Not yet implemented"), false, []() {});
    addTile("\xF0\x9F\x93\x8B", tr("Profiles"), tr("Manage subscription groups"), true,
            [this]() { emit requestManageGroups(); });
    addTile("\xF0\x9F\x94\x91", tr("License & Update"), tr("Check for updates"), true,
            [this]() { emit requestCheckUpdate(); });
    addTile("\xF0\x9F\x93\x9C", tr("Scripts"), tr("Not yet implemented"), false, []() {});
}
