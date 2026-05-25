#include "include/ui/pages/OverviewPage.h"

#include <QTabWidget>
#include <QVBoxLayout>

OverviewPage::OverviewPage(QTabWidget* statsTabs, QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    if (statsTabs) {
        root->addWidget(statsTabs, 1);
    }
}
