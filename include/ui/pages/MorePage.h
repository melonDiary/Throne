#pragma once

#include <QWidget>

class FlowLayout;

class MorePage : public QWidget {
    Q_OBJECT
public:
    explicit MorePage(QWidget* parent = nullptr);

signals:
    void requestBasicSettings();
    void requestAppearanceSettings();
    void requestRoutingSettings();
    void requestDnsSettings();
    void requestManageGroups();
    void requestCheckUpdate();
};
