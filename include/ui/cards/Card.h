#pragma once

#include <QFrame>

class QLabel;
class QVBoxLayout;

class Card : public QFrame {
    Q_OBJECT
public:
    explicit Card(const QString& title, QWidget* parent = nullptr);

    void setBody(QWidget* body);
    QVBoxLayout* bodyLayout() const { return m_bodyLayout; }

protected:
    QLabel* m_titleLabel = nullptr;
    QWidget* m_bodyContainer = nullptr;
    QVBoxLayout* m_bodyLayout = nullptr;
};
