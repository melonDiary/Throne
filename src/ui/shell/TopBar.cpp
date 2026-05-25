#include "include/ui/shell/TopBar.h"
#include "include/ui/shell/PillToggle.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>

TopBar::TopBar(QWidget* parent) : QWidget(parent) {
    setObjectName("ThroneTopBar");
    setMinimumHeight(52);
    setStyleSheet(
        "QWidget#ThroneTopBar {"
        "  background: palette(window);"
        "  border-bottom: 1px solid rgba(0,0,0,0.08);"
        "}"
        "QWidget#ThroneWarningChip {"
        "  background: #fff4cd;"
        "  border: 1px solid #f5d97a;"
        "  border-radius: 6px;"
        "}"
        "QLabel#ThroneWarningChipLabel {"
        "  color: #6b4f00;"
        "  padding: 2px 6px;"
        "}"
        "QToolButton#ThroneWarningChipClose {"
        "  background: transparent;"
        "  color: #6b4f00;"
        "  border: none;"
        "  padding: 0 6px;"
        "}"
    );

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(16, 8, 16, 8);
    m_layout->setSpacing(10);

    m_warningChip = new QWidget(this);
    m_warningChip->setObjectName("ThroneWarningChip");
    auto* chipLayout = new QHBoxLayout(m_warningChip);
    chipLayout->setContentsMargins(8, 2, 4, 2);
    chipLayout->setSpacing(4);

    m_warningLabel = new QLabel(m_warningChip);
    m_warningLabel->setObjectName("ThroneWarningChipLabel");
    chipLayout->addWidget(m_warningLabel);

    m_warningClose = new QToolButton(m_warningChip);
    m_warningClose->setObjectName("ThroneWarningChipClose");
    m_warningClose->setText(QString::fromUtf8("\xC3\x97")); // ×
    m_warningClose->setCursor(Qt::PointingHandCursor);
    chipLayout->addWidget(m_warningClose);
    connect(m_warningClose, &QToolButton::clicked, this, &TopBar::clearWarning);

    m_warningChip->hide();
    m_layout->addWidget(m_warningChip, 0, Qt::AlignVCenter);

    m_layout->addStretch();

    m_systemProxy = new PillToggle(tr("System Proxy"), this);
    m_vpn = new PillToggle(tr("Enhanced Mode"), this);

    m_layout->addWidget(m_systemProxy);
    m_layout->addWidget(m_vpn);
}

void TopBar::setWarning(const QString& text) {
    if (text.isEmpty()) {
        m_warningChip->hide();
        return;
    }
    m_warningLabel->setText(text);
    m_warningChip->show();
}

void TopBar::clearWarning() {
    m_warningChip->hide();
}
