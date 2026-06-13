#include "include/ui/LogsPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>

LogsPage::LogsPage(QWidget *parent) : QWidget(parent) {
    setObjectName("LogsPage");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- Toolbar ---
    auto *toolbar = new QWidget(this);
    toolbar->setObjectName("LogsToolbar");
    auto *toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(8, 4, 8, 4);

    auto *clearBtn = new QPushButton("Clear", toolbar);
    clearBtn->setObjectName("LogsClearButton");
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        m_logBrowser->clear();
    });
    toolbarLayout->addWidget(clearBtn);

    toolbarLayout->addStretch();
    mainLayout->addWidget(toolbar);

    // --- Log browser ---
    m_logBrowser = new QTextBrowser(this);
    m_logBrowser->setReadOnly(true);
    m_logBrowser->setOpenExternalLinks(false);
    QFont monoFont("Consolas", 9);
    monoFont.setStyleHint(QFont::Monospace);
    m_logBrowser->document()->setDefaultFont(monoFont);
    mainLayout->addWidget(m_logBrowser, 1);
}
