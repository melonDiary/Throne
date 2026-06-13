#include "include/ui/DNSPage.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>

DNSPage::DNSPage(QWidget *parent) : QWidget(parent) {
    setObjectName("DNSPage");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setAlignment(Qt::AlignCenter);

    auto *placeholder = new QFrame(this);
    placeholder->setObjectName("DNSPlaceholder");
    placeholder->setMaximumWidth(400);
    auto *placeholderLayout = new QVBoxLayout(placeholder);
    placeholderLayout->setContentsMargins(24, 24, 24, 24);
    placeholderLayout->setSpacing(8);
    placeholderLayout->setAlignment(Qt::AlignCenter);

    auto *icon = new QLabel("🌐", placeholder);
    icon->setAlignment(Qt::AlignCenter);
    QFont iconFont = icon->font();
    iconFont.setPointSize(32);
    icon->setFont(iconFont);
    placeholderLayout->addWidget(icon);

    auto *title = new QLabel("DNS Query Log", placeholder);
    title->setObjectName("DNSTitle");
    title->setAlignment(Qt::AlignCenter);
    placeholderLayout->addWidget(title);

    auto *desc = new QLabel("DNS query logging will be available in a future update.\nStay tuned!", placeholder);
    desc->setObjectName("DNSDescription");
    desc->setAlignment(Qt::AlignCenter);
    desc->setWordWrap(true);
    placeholderLayout->addWidget(desc);

    layout->addWidget(placeholder);
}
