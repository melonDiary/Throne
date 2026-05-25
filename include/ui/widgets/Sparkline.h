#pragma once

#include <QWidget>
#include <QVector>

class Sparkline : public QWidget {
    Q_OBJECT
public:
    explicit Sparkline(QWidget* parent = nullptr);

    // Push a new sample. Down is rendered as the blue line, up as the green line.
    // Internal buffer is capped at capacity(); oldest samples drop off.
    void push(qint64 downBytesPerSec, qint64 upBytesPerSec);

    void clear();

    int capacity() const { return m_capacity; }
    void setCapacity(int c);

protected:
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override { return {320, 96}; }
    QSize minimumSizeHint() const override { return {120, 64}; }

private:
    int m_capacity = 120;
    QVector<qint64> m_down;
    QVector<qint64> m_up;
};
