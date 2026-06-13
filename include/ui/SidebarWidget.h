#pragma once

#include <QWidget>
#include <QPushButton>
#include <QButtonGroup>

class SidebarWidget : public QWidget {
    Q_OBJECT

public:
    enum Page {
        Dashboard = 0,
        Overview = 1,
        Requests = 2,
        Dns = 3,
        Policy = 4,
        Rule = 5,
        Logs = 6,
        Settings = 7,
    };

    explicit SidebarWidget(QWidget *parent = nullptr);

    void setCurrentPage(int index);

signals:
    void pageActivated(int index);

private:
    QButtonGroup *m_buttonGroup = nullptr;
    QList<QPushButton*> m_buttons;
};
