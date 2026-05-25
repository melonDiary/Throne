#pragma once

#include <QWidget>

class QTabWidget;

class OverviewPage : public QWidget {
    Q_OBJECT
public:
    explicit OverviewPage(QTabWidget* statsTabs, QWidget* parent = nullptr);
};
