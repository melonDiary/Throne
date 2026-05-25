#include "include/ui/cards/MetricCard.h"

#include <QLabel>
#include <QVBoxLayout>

MetricCard::MetricCard(const QString& title, QWidget* parent) : Card(title, parent) {
    auto* body = new QWidget(this);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);

    m_valueLabel = new QLabel(QStringLiteral("—"), body);
    m_valueLabel->setStyleSheet("font-size: 22px; font-weight: 600;");

    m_subtitleLabel = new QLabel(QString(), body);
    m_subtitleLabel->setStyleSheet("color: palette(mid);");

    layout->addWidget(m_valueLabel);
    layout->addWidget(m_subtitleLabel);
    layout->addStretch(1);

    setBody(body);
}

void MetricCard::setValue(const QString& value) {
    m_valueLabel->setText(value.isEmpty() ? QStringLiteral("—") : value);
}

void MetricCard::setSubtitle(const QString& subtitle) {
    m_subtitleLabel->setText(subtitle);
}
