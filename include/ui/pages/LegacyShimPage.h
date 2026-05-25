#pragma once

#include <QWidget>

class LegacyShimPage : public QWidget {
    Q_OBJECT
public:
    explicit LegacyShimPage(QWidget* mainContent, QWidget* statusRow = nullptr, QWidget* parent = nullptr);
};
