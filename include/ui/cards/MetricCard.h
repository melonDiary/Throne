#pragma once

#include "include/ui/cards/Card.h"

class QLabel;

// A simple metric card: large number on top, small subtitle below.
class MetricCard : public Card {
    Q_OBJECT
public:
    MetricCard(const QString& title, QWidget* parent = nullptr);

    void setValue(const QString& value);
    void setSubtitle(const QString& subtitle);

private:
    QLabel* m_valueLabel = nullptr;
    QLabel* m_subtitleLabel = nullptr;
};
