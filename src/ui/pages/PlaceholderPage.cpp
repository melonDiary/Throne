#include "include/ui/pages/PlaceholderPage.h"

#include <QLabel>
#include <QVBoxLayout>

PlaceholderPage::PlaceholderPage(const QString& featureName, QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(8);

    auto* title = new QLabel(featureName, this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 18px; font-weight: 600; color: palette(window-text);");

    auto* sub = new QLabel(tr("Throne does not implement this feature yet"), this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color: rgba(0,0,0,0.45);");

    layout->addWidget(title);
    layout->addWidget(sub);
}
