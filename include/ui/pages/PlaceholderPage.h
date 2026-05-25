#pragma once

#include <QWidget>

class PlaceholderPage : public QWidget {
    Q_OBJECT
public:
    explicit PlaceholderPage(const QString& featureName, QWidget* parent = nullptr);
};
