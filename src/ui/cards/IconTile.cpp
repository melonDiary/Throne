#include "include/ui/cards/IconTile.h"

#include <QEnterEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QVBoxLayout>

IconTile::IconTile(const QString& glyph, const QString& title, const QString& subtitle, QWidget* parent)
    : QFrame(parent) {
    setObjectName("ThroneIconTile");
    setFrameShape(QFrame::StyledPanel);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(150, 110);
    setStyleSheet(
        "QFrame#ThroneIconTile {"
        "  background: palette(base);"
        "  border: 1px solid palette(mid);"
        "  border-radius: 10px;"
        "}"
        "QFrame#ThroneIconTile:hover {"
        "  border-color: palette(highlight);"
        "}"
    );

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(4);
    layout->setAlignment(Qt::AlignCenter);

    m_glyph = new QLabel(glyph, this);
    m_glyph->setAlignment(Qt::AlignCenter);
    m_glyph->setStyleSheet("font-size: 28px;");

    m_title = new QLabel(title, this);
    m_title->setAlignment(Qt::AlignCenter);
    m_title->setStyleSheet("font-weight: 600;");

    m_subtitle = new QLabel(subtitle, this);
    m_subtitle->setAlignment(Qt::AlignCenter);
    m_subtitle->setWordWrap(true);
    m_subtitle->setStyleSheet("color: rgba(0,0,0,0.45); font-size: 10px;");

    layout->addWidget(m_glyph);
    layout->addWidget(m_title);
    layout->addWidget(m_subtitle);
}

void IconTile::setEnabledLook(bool enabled) {
    m_enabled = enabled;
    setCursor(enabled ? Qt::PointingHandCursor : Qt::ForbiddenCursor);
    setStyleSheet(
        QString("QFrame#ThroneIconTile {"
                "  background: palette(base);"
                "  border: 1px solid palette(mid);"
                "  border-radius: 10px;"
                "  opacity: %1;"
                "}"
                "QFrame#ThroneIconTile:hover {"
                "  border-color: palette(highlight);"
                "}").arg(enabled ? 1.0 : 0.4)
    );
    if (m_title) m_title->setEnabled(enabled);
    if (m_subtitle) m_subtitle->setEnabled(enabled);
    if (m_glyph) m_glyph->setEnabled(enabled);
}

void IconTile::mouseReleaseEvent(QMouseEvent* event) {
    if (m_enabled && event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        emit clicked();
    }
    QFrame::mouseReleaseEvent(event);
}

void IconTile::enterEvent(QEnterEvent* event) {
    QFrame::enterEvent(event);
}

void IconTile::leaveEvent(QEvent* event) {
    QFrame::leaveEvent(event);
}
