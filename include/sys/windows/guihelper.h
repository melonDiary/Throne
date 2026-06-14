#pragma once

#include <QString>

class QWidget;

void Windows_QWidget_SetForegroundWindow(QWidget* w);

bool Windows_IsInAdmin();

// Active connection medium ("Wi-Fi"/"Ethernet"/"Unknown") and default-gateway ping
// round-trip in ms (-1 if no gateway / no reply). Used by the dashboard.
QString Windows_ActiveNetworkMedium();
int Windows_PingGatewayMs();
