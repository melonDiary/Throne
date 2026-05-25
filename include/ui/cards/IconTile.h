#pragma once

#include <QFrame>

class QLabel;

class IconTile : public QFrame {
    Q_OBJECT
public:
    IconTile(const QString& glyph, const QString& title, const QString& subtitle,
             QWidget* parent = nullptr);

    void setEnabledLook(bool enabled);

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QLabel* m_glyph = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_subtitle = nullptr;
    bool m_enabled = true;
};
