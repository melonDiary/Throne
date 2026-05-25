#pragma once

#include <QWidget>
#include <QHash>

#include "include/ui/shell/PageId.h"

class QButtonGroup;
class QPushButton;
class QVBoxLayout;

class SideBar : public QWidget {
    Q_OBJECT
public:
    explicit SideBar(QWidget* parent = nullptr);

    void setCurrentPage(ThroneShell::PageId id);
    ThroneShell::PageId currentPage() const;

signals:
    void pageChanged(ThroneShell::PageId id);

private:
    void addEntry(const QString& text, ThroneShell::PageId id, bool indented, const QString& iconResource = {});
    void addGroupHeader(const QString& text);

    QVBoxLayout* m_layout = nullptr;
    QButtonGroup* m_group = nullptr;
    QHash<int, QPushButton*> m_buttons;
};
