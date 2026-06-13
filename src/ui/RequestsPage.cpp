#include "include/ui/RequestsPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>

RequestsPage::RequestsPage(QWidget *parent) : QWidget(parent) {
    setObjectName("RequestsPage");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- Filter bar ---
    auto *filterBar = new QWidget(this);
    filterBar->setObjectName("RequestsFilterBar");
    auto *filterLayout = new QHBoxLayout(filterBar);
    filterLayout->setContentsMargins(8, 4, 8, 4);

    m_searchBar = new QLineEdit(filterBar);
    m_searchBar->setPlaceholderText("Filter connections...");
    m_searchBar->setClearButtonEnabled(true);
    filterLayout->addWidget(m_searchBar);

    m_countLabel = new QLabel("0 connections", filterBar);
    m_countLabel->setObjectName("RequestsCountLabel");
    filterLayout->addWidget(m_countLabel);

    mainLayout->addWidget(filterBar);

    // --- Connections table ---
    m_connections = new QTableWidget(this);
    m_connections->setColumnCount(5);
    m_connections->setHorizontalHeaderLabels({"Destination", "Process", "Protocol", "Outbound", "Traffic"});
    m_connections->horizontalHeader()->setStretchLastSection(false);
    m_connections->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_connections->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_connections->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_connections->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_connections->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_connections->verticalHeader()->setVisible(false);
    m_connections->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_connections->setAlternatingRowColors(true);
    m_connections->setEditTriggers(QAbstractItemView::NoEditTriggers);

    mainLayout->addWidget(m_connections, 1);

    // --- Search filtering ---
    connect(m_searchBar, &QLineEdit::textChanged, this, [this](const QString &text) {
        for (int i = 0; i < m_connections->rowCount(); ++i) {
            bool match = text.isEmpty();
            if (!match) {
                for (int col = 0; col < m_connections->columnCount(); ++col) {
                    auto *item = m_connections->item(i, col);
                    if (item && item->text().contains(text, Qt::CaseInsensitive)) {
                        match = true;
                        break;
                    }
                }
            }
            m_connections->setRowHidden(i, !match);
        }
    });
}

void RequestsPage::updateConnectionCount(int count) {
    m_countLabel->setText(QString("%1 connections").arg(count));
}
