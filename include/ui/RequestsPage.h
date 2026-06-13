#pragma once

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QLabel>

class RequestsPage : public QWidget {
    Q_OBJECT

public:
    explicit RequestsPage(QWidget *parent = nullptr);

    QTableWidget* connectionsTable() const { return m_connections; }
    void updateConnectionCount(int count);

private:
    QTableWidget *m_connections = nullptr;
    QLineEdit *m_searchBar = nullptr;
    QLabel *m_countLabel = nullptr;
};
