#pragma once

#include <QWidget>
#include <QScrollArea>

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

    void loadSettings();

private:
    void buildUI();
    QWidget* buildInboundSection();
    QWidget* buildTestSection();
    QWidget* buildAppearanceSection();
    QWidget* buildNetworkSection();
    QWidget* buildMuxSection();
    QWidget* buildSecuritySection();
    QWidget* buildVPNSection();
    QWidget* buildHotkeySection();

    void saveSetting();
};
