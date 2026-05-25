#pragma once

#include "include/ui/cards/Card.h"

class QLabel;

class AddCard : public Card {
    Q_OBJECT
public:
    explicit AddCard(const QString& caption, QWidget* parent = nullptr);

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;
};
