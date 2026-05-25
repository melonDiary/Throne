#pragma once

#include <QWidget>

class QLineEdit;
class QPushButton;
class QStandardItem;
class QStandardItemModel;
class QSortFilterProxyModel;
class QTableView;

class RulesPage : public QWidget {
    Q_OBJECT
public:
    explicit RulesPage(QWidget* parent = nullptr);

    void reload();

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onAddClicked();
    void onRemoveClicked();
    void onResetCountersClicked();
    void onItemChanged(QStandardItem* item);

private:
    QStandardItemModel* m_model = nullptr;
    QSortFilterProxyModel* m_proxy = nullptr;
    QTableView* m_table = nullptr;
    QLineEdit* m_search = nullptr;
    QPushButton* m_addBtn = nullptr;
    QPushButton* m_removeBtn = nullptr;
    QPushButton* m_resetCountersBtn = nullptr;
    bool m_loading = false;
};
