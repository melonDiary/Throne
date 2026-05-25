#pragma once

#include <QPushButton>

class PillToggle : public QPushButton {
    Q_OBJECT
public:
    explicit PillToggle(const QString& text, QWidget* parent = nullptr);
};
