#pragma once

#include <QDialog>
#include <memory>

namespace Configs {
    class PolicyGroup;
}

class QComboBox;
class QLineEdit;
class QListWidget;
class QSpinBox;

class DialogEditPolicyGroup : public QDialog {
    Q_OBJECT
public:
    explicit DialogEditPolicyGroup(std::shared_ptr<Configs::PolicyGroup> pg, QWidget* parent = nullptr);
    ~DialogEditPolicyGroup() override = default;

private slots:
    void accept() override;

private:
    void populateAvailable();
    void moveSelected(QListWidget* from, QListWidget* to);

    std::shared_ptr<Configs::PolicyGroup> m_pg;

    QLineEdit* m_nameEdit = nullptr;
    QComboBox* m_typeCombo = nullptr;
    QListWidget* m_availableList = nullptr;
    QListWidget* m_selectedList = nullptr;
    QLineEdit* m_testUrlEdit = nullptr;
    QSpinBox* m_intervalSpin = nullptr;
};
