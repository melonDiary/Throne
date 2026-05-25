#include "include/ui/cards/AddCard.h"

#include <QLabel>
#include <QMouseEvent>
#include <QVBoxLayout>

AddCard::AddCard(const QString& caption, QWidget* parent) : Card(QString(), parent) {
    setFixedSize(180, 96);
    setCursor(Qt::PointingHandCursor);
    setStyleSheet(styleSheet() +
        "QFrame#ThroneCard {"
        "  border: 1px dashed palette(mid);"
        "  background: transparent;"
        "}"
    );

    if (m_titleLabel) m_titleLabel->hide();

    auto* plus = new QLabel("+", this);
    plus->setAlignment(Qt::AlignCenter);
    plus->setStyleSheet("font-size: 28px; font-weight: 300; color: palette(mid);");

    auto* sub = new QLabel(caption, this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color: palette(mid); font-size: 11px;");

    bodyLayout()->addStretch(1);
    bodyLayout()->addWidget(plus);
    bodyLayout()->addWidget(sub);
    bodyLayout()->addStretch(1);
}

void AddCard::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        emit clicked();
    }
    Card::mouseReleaseEvent(event);
}
