#pragma once

#include <QWidget>
#include <QTextBrowser>
#include <QPushButton>

class LogsPage : public QWidget {
    Q_OBJECT

public:
    explicit LogsPage(QWidget *parent = nullptr);

    QTextBrowser* logBrowser() const { return m_logBrowser; }

private:
    QTextBrowser *m_logBrowser = nullptr;
};
