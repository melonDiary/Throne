#include "include/ui/OverviewPage.h"

#include <QVBoxLayout>

OverviewPage::OverviewPage(QWidget *parent) : QWidget(parent) {
    setObjectName("OverviewPage");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    // MainWindow::setupSurgeLayout() hosts the existing ui->tabWidget here
    // (which carries the group tabs + profiles table). Keeping that single
    // widget avoids desyncing refresh_groups()/show_group().
}
