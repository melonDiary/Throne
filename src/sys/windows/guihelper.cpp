
#include "include/sys/windows/guihelper.h"

#include <QWidget>

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shlobj.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <vector>

void Windows_QWidget_SetForegroundWindow(QWidget *w) {
    HWND hForgroundWnd = GetForegroundWindow();
    DWORD dwForeID = ::GetWindowThreadProcessId(hForgroundWnd, NULL);
    DWORD dwCurID = ::GetCurrentThreadId();
    ::AttachThreadInput(dwCurID, dwForeID, TRUE);
    ::SetForegroundWindow((HWND) w->winId());
    ::AttachThreadInput(dwCurID, dwForeID, FALSE);
}

int isThisAdmin = -1; // cached

bool Windows_IsInAdmin() {
    if (isThisAdmin >= 0) return isThisAdmin;
    isThisAdmin = IsUserAnAdmin();
    return isThisAdmin;
}

// First "up", non-loopback adapter that has a default gateway. Writes its IfType and
// gateway IPv4 (network byte order, 0 if none).
static void winFindActiveAdapter(IFTYPE *typeOut, ULONG *gwOut) {
    *typeOut = 0;
    *gwOut = 0;
    const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_MULTICAST;
    ULONG sz = 16384;
    std::vector<char> buf(sz);
    auto *aa = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buf.data());
    if (GetAdaptersAddresses(AF_INET, flags, nullptr, aa, &sz) == ERROR_BUFFER_OVERFLOW) {
        buf.resize(sz);
        aa = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buf.data());
    }
    if (GetAdaptersAddresses(AF_INET, flags, nullptr, aa, &sz) != NO_ERROR) return;
    for (auto *p = aa; p; p = p->Next) {
        if (p->OperStatus != IfOperStatusUp) continue;
        if (p->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        if (!p->FirstGatewayAddress) continue;
        *typeOut = p->IfType;
        auto *sa = reinterpret_cast<sockaddr_in *>(p->FirstGatewayAddress->Address.lpSockaddr);
        if (sa && sa->sin_family == AF_INET) *gwOut = sa->sin_addr.S_un.S_addr;
        return;
    }
}

QString Windows_ActiveNetworkMedium() {
    IFTYPE t;
    ULONG gw;
    winFindActiveAdapter(&t, &gw);
    if (t == 0) return "Unknown";            // no active adapter with a gateway
    if (t == IF_TYPE_IEEE80211) return "Wi-Fi";
    return "Ethernet";                        // wired / virtual / other with a gateway
}

int Windows_PingGatewayMs() {
    IFTYPE t;
    ULONG gw;
    winFindActiveAdapter(&t, &gw);
    if (gw == 0) return -1;
    HANDLE h = IcmpCreateFile();
    if (h == INVALID_HANDLE_VALUE) return -1;
    char sendData[1] = {0};
    char reply[sizeof(ICMP_ECHO_REPLY) + 32] = {0};
    // 250ms timeout: a LAN gateway answers in ~1ms; only an unreachable one blocks.
    DWORD n = IcmpSendEcho(h, gw, sendData, sizeof(sendData), nullptr, reply, sizeof(reply), 250);
    int ms = -1;
    if (n > 0) {
        auto *er = reinterpret_cast<PICMP_ECHO_REPLY>(reply);
        if (er->Status == IP_SUCCESS) ms = static_cast<int>(er->RoundTripTime);
    }
    IcmpCloseHandle(h);
    return ms;
}
