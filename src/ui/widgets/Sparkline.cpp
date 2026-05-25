#include "include/ui/widgets/Sparkline.h"

#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <algorithm>

Sparkline::Sparkline(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void Sparkline::push(qint64 down, qint64 up) {
    m_down.append(down);
    m_up.append(up);
    while (m_down.size() > m_capacity) m_down.removeFirst();
    while (m_up.size() > m_capacity)   m_up.removeFirst();
    update();
}

void Sparkline::clear() {
    m_down.clear();
    m_up.clear();
    update();
}

void Sparkline::setCapacity(int c) {
    if (c < 2) c = 2;
    m_capacity = c;
    while (m_down.size() > m_capacity) m_down.removeFirst();
    while (m_up.size() > m_capacity)   m_up.removeFirst();
    update();
}

static QPainterPath buildPath(const QVector<qint64>& samples, qint64 yMax, const QRectF& rect, int capacity) {
    QPainterPath path;
    if (samples.isEmpty() || yMax <= 0) return path;

    const qreal w = rect.width();
    const qreal h = rect.height();
    const qreal stepX = w / static_cast<qreal>(std::max(capacity - 1, 1));
    // Right-align: most recent sample at right edge.
    const int n = samples.size();
    const qreal startX = rect.right() - stepX * static_cast<qreal>(n - 1);

    auto pointAt = [&](int i) -> QPointF {
        const qreal x = startX + stepX * static_cast<qreal>(i);
        const qreal y = rect.bottom() - (static_cast<qreal>(samples[i]) / static_cast<qreal>(yMax)) * h;
        return {x, y};
    };

    path.moveTo(pointAt(0));
    for (int i = 1; i < n; ++i) path.lineTo(pointAt(i));
    return path;
}

void Sparkline::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect = QRectF(this->rect()).adjusted(2, 4, -2, -4);
    const QColor gridColor = palette().color(QPalette::Mid);
    p.setPen(QPen(gridColor, 1, Qt::DashLine));
    // Mid-line baseline
    const qreal mid = rect.top() + rect.height() * 0.5;
    p.drawLine(QPointF(rect.left(), mid), QPointF(rect.right(), mid));

    if (m_down.isEmpty() && m_up.isEmpty()) return;

    qint64 yMax = 1;
    for (qint64 v : m_down) yMax = std::max(yMax, v);
    for (qint64 v : m_up)   yMax = std::max(yMax, v);
    // 10% headroom so peaks aren't flush against the top edge.
    yMax = static_cast<qint64>(yMax * 1.1) + 1;

    const QColor downColor(0x3B, 0x82, 0xF6); // blue
    const QColor upColor  (0x10, 0xB9, 0x81); // green

    p.setPen(QPen(downColor, 1.6));
    p.drawPath(buildPath(m_down, yMax, rect, m_capacity));

    p.setPen(QPen(upColor, 1.6));
    p.drawPath(buildPath(m_up, yMax, rect, m_capacity));
}
