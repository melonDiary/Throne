#include "include/ui/cards/Card.h"

#include <QLabel>
#include <QVBoxLayout>

Card::Card(const QString& title, QWidget* parent) : QFrame(parent) {
    setObjectName("ThroneCard");
    setFrameShape(QFrame::StyledPanel);
    setStyleSheet(
        "QFrame#ThroneCard {"
        "  background: palette(base);"
        "  border: 1px solid palette(mid);"
        "  border-radius: 10px;"
        "}"
        "QLabel#ThroneCardTitle {"
        "  font-weight: 600;"
        "  color: palette(text);"
        "}"
    );

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    m_titleLabel = new QLabel(title, this);
    m_titleLabel->setObjectName("ThroneCardTitle");
    root->addWidget(m_titleLabel);

    m_bodyContainer = new QWidget(this);
    m_bodyLayout = new QVBoxLayout(m_bodyContainer);
    m_bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_bodyLayout->setSpacing(4);
    root->addWidget(m_bodyContainer, 1);
}

void Card::setBody(QWidget* body) {
    if (!body) return;
    m_bodyLayout->addWidget(body);
}
