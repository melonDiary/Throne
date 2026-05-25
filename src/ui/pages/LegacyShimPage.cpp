#include "include/ui/pages/LegacyShimPage.h"

#include <QVBoxLayout>

LegacyShimPage::LegacyShimPage(QWidget* mainContent, QWidget* statusRow, QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    if (mainContent) {
        layout->addWidget(mainContent, 1);
    }
    if (statusRow) {
        layout->addWidget(statusRow, 0);
    }
}
