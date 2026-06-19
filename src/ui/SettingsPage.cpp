#include "include/ui/SettingsPage.h"

#include "include/global/Configs.hpp"
#include "include/global/GuiUtils.hpp"
#include "include/ui/setting/ThemeManager.hpp"
#include "include/configs/common/TLS.h"
#include "include/ui/setting/dialog_basic_settings.h"
#include "include/ui/setting/dialog_vpn_settings.h"
#include "include/ui/setting/dialog_hotkey.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStyleFactory>
#include <QFontDatabase>
#include <QMessageBox>

#define SETTINGS_ROW(grid, row, label, widget) \
    grid->addWidget(new QLabel(label), row, 0); \
    grid->addWidget(widget, row, 1);

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent) {
    setObjectName("SettingsPage");
    buildUI();
    loadSettings();
}

void SettingsPage::buildUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *scrollWidget = new QWidget();
    auto *scrollLayout = new QVBoxLayout(scrollWidget);
    scrollLayout->setSpacing(16);

    scrollLayout->addWidget(buildInboundSection());
    scrollLayout->addWidget(buildTestSection());
    scrollLayout->addWidget(buildAppearanceSection());
    scrollLayout->addWidget(buildNetworkSection());
    scrollLayout->addWidget(buildMuxSection());
    scrollLayout->addWidget(buildSecuritySection());
    scrollLayout->addWidget(buildVPNSection());
    scrollLayout->addWidget(buildHotkeySection());

    scrollLayout->addStretch();

    scrollArea->setWidget(scrollWidget);
    mainLayout->addWidget(scrollArea);
}

QWidget* SettingsPage::buildInboundSection() {
    auto *group = new QGroupBox("Inbound / Listening", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *address = new QLineEdit();
    address->setObjectName("inbound_address");
    SETTINGS_ROW(grid, row++, "Address:", address)

    auto *port = new QLineEdit();
    port->setObjectName("inbound_socks_port");
    port->setValidator(new QIntValidator(1, 65535, port));
    SETTINGS_ROW(grid, row++, "Port:", port)

    auto *randomPort = new QCheckBox("Random listen port");
    randomPort->setObjectName("random_listen_port");
    grid->addWidget(randomPort, row++, 0, 1, 2);
    connect(randomPort, &QCheckBox::checkStateChanged, this, [port](Qt::CheckState state) {
        port->setDisabled(state != Qt::Unchecked);
    });

    auto *disableMixed = new QCheckBox("Disable mixed inbound");
    disableMixed->setObjectName("disable_mixed_inbound");
    grid->addWidget(disableMixed, row++, 0, 1, 2);

    auto *auth = new QCheckBox("Enable inbound authentication");
    auth->setObjectName("inbound_auth");
    grid->addWidget(auth, row++, 0, 1, 2);

    auto *authUser = new QLineEdit();
    authUser->setObjectName("inbound_user");
    SETTINGS_ROW(grid, row++, "Username:", authUser)

    auto *authPass = new QLineEdit();
    authPass->setObjectName("inbound_pass");
    authPass->setEchoMode(QLineEdit::Password);
    SETTINGS_ROW(grid, row++, "Password:", authPass)

    auto *advancedBtn = new QPushButton("Advanced Settings...");
    connect(advancedBtn, &QPushButton::clicked, this, [this]() {
        auto *dlg = new DialogBasicSettings(this);
        connect(dlg, &QDialog::finished, dlg, &QObject::deleteLater);
        dlg->show();
    });
    grid->addWidget(advancedBtn, row++, 0, 1, 2);

    return group;
}

QWidget* SettingsPage::buildTestSection() {
    auto *group = new QGroupBox("Testing", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *concurrent = new QLineEdit();
    concurrent->setObjectName("test_concurrent");
    concurrent->setValidator(new QIntValidator(1, 100, concurrent));
    SETTINGS_ROW(grid, row++, "Concurrent:", concurrent)

    auto *latencyUrl = new QLineEdit();
    latencyUrl->setObjectName("test_latency_url");
    SETTINGS_ROW(grid, row++, "Latency URL:", latencyUrl)

    auto *urlTimeout = new QLineEdit();
    urlTimeout->setObjectName("url_test_timeout_ms");
    urlTimeout->setValidator(new QIntValidator(100, 60000, urlTimeout));
    SETTINGS_ROW(grid, row++, "URL Timeout (ms):", urlTimeout)

    auto *speedMode = new QComboBox();
    speedMode->setObjectName("speed_test_mode");
    speedMode->addItems({"URL Test", "Speed Test", "Country Test"});
    SETTINGS_ROW(grid, row++, "Speed Mode:", speedMode)

    auto *speedTimeout = new QLineEdit();
    speedTimeout->setObjectName("speed_test_timeout_ms");
    speedTimeout->setValidator(new QIntValidator(1000, 300000, speedTimeout));
    SETTINGS_ROW(grid, row++, "Speed Timeout (ms):", speedTimeout)

    auto *simpleUrl = new QLineEdit();
    simpleUrl->setObjectName("simple_dl_url");
    SETTINGS_ROW(grid, row++, "Download URL:", simpleUrl)

    return group;
}

QWidget* SettingsPage::buildAppearanceSection() {
    auto *group = new QGroupBox("Appearance", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *theme = new QComboBox();
    theme->setObjectName("theme");
    theme->addItems({"system", "qdarkstyle", "FlatGray", "LightBlue", "BlackSoft"});
    for (const auto &style : QStyleFactory::keys()) {
        if (theme->findText(style) < 0) theme->addItem(style);
    }
    SETTINGS_ROW(grid, row++, "Theme:", theme)
    connect(theme, &QComboBox::currentTextChanged, this, [](const QString &themeName) {
        themeManager->ApplyTheme(themeName);
        Configs::dataManager->settingsRepo->theme = themeName;
    });

    auto *font = new QComboBox();
    font->setObjectName("font");
    font->addItems(QFontDatabase::families());
    SETTINGS_ROW(grid, row++, "Font:", font)
    connect(font, &QComboBox::currentTextChanged, this, [](const QString &fontName) {
        Configs::dataManager->settingsRepo->font = fontName;
        auto f = qApp->font();
        f.setFamily(fontName);
        qApp->setFont(f);
    });

    auto *fontSize = new QComboBox();
    fontSize->setObjectName("font_size");
    for (int i = 7; i <= 26; ++i) fontSize->addItem(QString::number(i));
    SETTINGS_ROW(grid, row++, "Font Size:", fontSize)
    connect(fontSize, &QComboBox::currentTextChanged, this, [](const QString &sizeStr) {
        int size = sizeStr.toInt();
        if (size > 0) {
            Configs::dataManager->settingsRepo->font_size = size;
            auto f = qApp->font();
            f.setPointSize(size);
            qApp->setFont(f);
        }
    });

    auto *startMinimal = new QCheckBox("Start minimized");
    startMinimal->setObjectName("start_minimal");
    grid->addWidget(startMinimal, row++, 0, 1, 2);

    auto *skipConfirm = new QCheckBox("Skip delete confirmation");
    skipConfirm->setObjectName("skip_delete_confirmation");
    grid->addWidget(skipConfirm, row++, 0, 1, 2);

    auto *connStats = new QCheckBox("Enable connection statistics");
    connStats->setObjectName("enable_stats");
    grid->addWidget(connStats, row++, 0, 1, 2);

    return group;
}

QWidget* SettingsPage::buildNetworkSection() {
    auto *group = new QGroupBox("Subscription / Network", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *userAgent = new QLineEdit();
    userAgent->setObjectName("user_agent");
    SETTINGS_ROW(grid, row++, "User Agent:", userAgent)

    auto *netProxy = new QCheckBox("Use system proxy for subscriptions");
    netProxy->setObjectName("net_use_proxy");
    grid->addWidget(netProxy, row++, 0, 1, 2);

    auto *subClear = new QCheckBox("Clear old profiles on update");
    subClear->setObjectName("sub_clear");
    grid->addWidget(subClear, row++, 0, 1, 2);

    auto *netInsecure = new QCheckBox("Allow insecure TLS");
    netInsecure->setObjectName("net_insecure");
    grid->addWidget(netInsecure, row++, 0, 1, 2);

    auto *allowBeta = new QCheckBox("Allow beta updates");
    allowBeta->setObjectName("allow_beta_update");
    grid->addWidget(allowBeta, row++, 0, 1, 2);

    return group;
}

QWidget* SettingsPage::buildMuxSection() {
    auto *group = new QGroupBox("Multiplex", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *muxOn = new QCheckBox("Enable multiplex by default");
    muxOn->setObjectName("mux_default_on");
    grid->addWidget(muxOn, row++, 0, 1, 2);

    auto *muxConcurrency = new QLineEdit();
    muxConcurrency->setObjectName("mux_concurrency");
    muxConcurrency->setValidator(new QIntValidator(1, 1024, muxConcurrency));
    SETTINGS_ROW(grid, row++, "Concurrency:", muxConcurrency)

    auto *muxProtocol = new QComboBox();
    muxProtocol->setObjectName("mux_protocol");
    muxProtocol->addItems({"h2mux", "smux", "yamux"});
    SETTINGS_ROW(grid, row++, "Protocol:", muxProtocol)

    auto *muxPadding = new QCheckBox("Enable padding");
    muxPadding->setObjectName("mux_padding");
    grid->addWidget(muxPadding, row++, 0, 1, 2);

    return group;
}

QWidget* SettingsPage::buildSecuritySection() {
    auto *group = new QGroupBox("Security", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *skipCert = new QCheckBox("Skip certificate verification");
    skipCert->setObjectName("skip_cert");
    grid->addWidget(skipCert, row++, 0, 1, 2);

    auto *fingerprint = new QComboBox();
    fingerprint->setObjectName("utlsFingerprint");
    fingerprint->addItems(Configs::tlsFingerprints);
    SETTINGS_ROW(grid, row++, "uTLS Fingerprint:", fingerprint)

    auto *mozillaCert = new QCheckBox("Use Mozilla CA certificates");
    mozillaCert->setObjectName("use_mozilla_certs");
    grid->addWidget(mozillaCert, row++, 0, 1, 2);

    return group;
}

QWidget* SettingsPage::buildVPNSection() {
    auto *group = new QGroupBox("VPN / TUN", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *advancedBtn = new QPushButton("Open VPN Settings...");
    connect(advancedBtn, &QPushButton::clicked, this, [this]() {
        auto *dlg = new DialogVPNSettings(this);
        connect(dlg, &QDialog::finished, dlg, &QObject::deleteLater);
        dlg->show();
    });
    grid->addWidget(advancedBtn, row++, 0, 1, 2);

    return group;
}

QWidget* SettingsPage::buildHotkeySection() {
    auto *group = new QGroupBox("Hotkeys", this);
    auto *grid = new QGridLayout(group);
    grid->setSpacing(8);

    int row = 0;

    auto *advancedBtn = new QPushButton("Open Hotkey Settings...");
    connect(advancedBtn, &QPushButton::clicked, this, [this]() {
        auto *dlg = new DialogHotkey(this);
        connect(dlg, &QDialog::finished, dlg, &QObject::deleteLater);
        dlg->show();
    });
    grid->addWidget(advancedBtn, row++, 0, 1, 2);

    return group;
}

void SettingsPage::loadSettings() {
    auto *repo = Configs::dataManager->settingsRepo.get();

    auto setWidget = [this](const QString &name, const QString &value) {
        auto *le = findChild<QLineEdit*>(name);
        if (le) { le->setText(value); return; }
        auto *cb = findChild<QCheckBox*>(name);
        if (cb) { cb->setChecked(value == "1" || value == "true"); return; }
        auto *cmb = findChild<QComboBox*>(name);
        if (cmb) {
            int idx = cmb->findText(value);
            if (idx >= 0) cmb->setCurrentIndex(idx);
            else cmb->setCurrentText(value);
            return;
        }
    };

    setWidget("inbound_address", repo->inbound_address);
    setWidget("inbound_socks_port", Int2String(repo->inbound_socks_port));
    setWidget("random_listen_port", repo->random_inbound_port ? "1" : "0");
    setWidget("disable_mixed_inbound", repo->disable_mixed_inbound ? "1" : "0");
    setWidget("inbound_auth", repo->inbound_auth ? "1" : "0");
    setWidget("inbound_user", repo->inbound_user);
    setWidget("inbound_pass", repo->inbound_pass);

    setWidget("test_concurrent", Int2String(repo->test_concurrent));
    setWidget("test_latency_url", repo->test_latency_url);
    setWidget("url_test_timeout_ms", Int2String(repo->url_test_timeout_ms));
    setWidget("speed_test_mode", QString::number(repo->speed_test_mode));
    setWidget("speed_test_timeout_ms", Int2String(repo->speed_test_timeout_ms));
    setWidget("simple_dl_url", repo->simple_dl_url);

    setWidget("theme", repo->theme);
    setWidget("font", repo->font);
    setWidget("font_size", Int2String(repo->font_size));
    setWidget("start_minimal", repo->start_minimal ? "1" : "0");
    setWidget("skip_delete_confirmation", repo->skip_delete_confirmation ? "1" : "0");
    setWidget("enable_stats", repo->enable_stats ? "1" : "0");

    setWidget("user_agent", repo->user_agent);
    setWidget("net_use_proxy", repo->net_use_proxy ? "1" : "0");
    setWidget("sub_clear", repo->sub_clear ? "1" : "0");
    setWidget("net_insecure", repo->net_insecure ? "1" : "0");
    setWidget("allow_beta_update", repo->allow_beta_update ? "1" : "0");

    setWidget("mux_default_on", repo->mux_default_on ? "1" : "0");
    setWidget("mux_concurrency", Int2String(repo->mux_concurrency));
    setWidget("mux_protocol", repo->mux_protocol);
    setWidget("mux_padding", repo->mux_padding ? "1" : "0");

    setWidget("skip_cert", repo->skip_cert ? "1" : "0");
    setWidget("utlsFingerprint", repo->utlsFingerprint);
    setWidget("use_mozilla_certs", repo->use_mozilla_certs ? "1" : "0");

    auto *portEdit = findChild<QLineEdit*>("inbound_socks_port");
    auto *randomPortCb = findChild<QCheckBox*>("random_listen_port");
    if (portEdit && randomPortCb && randomPortCb->isChecked()) {
        portEdit->setDisabled(true);
    }
}

void SettingsPage::saveSetting() {
    auto *repo = Configs::dataManager->settingsRepo.get();

    auto getStr = [this](const QString &name) -> QString {
        auto *le = findChild<QLineEdit*>(name);
        if (le) return le->text();
        auto *cmb = findChild<QComboBox*>(name);
        if (cmb) return cmb->currentText();
        return {};
    };
    auto getBool = [this](const QString &name) -> bool {
        auto *cb = findChild<QCheckBox*>(name);
        return cb && cb->isChecked();
    };
    auto getInt = [&getStr](const QString &name) -> int {
        return getStr(name).toInt();
    };

    repo->inbound_address = getStr("inbound_address");
    repo->inbound_socks_port = getInt("inbound_socks_port");
    repo->random_inbound_port = getBool("random_listen_port");
    repo->disable_mixed_inbound = getBool("disable_mixed_inbound");
    repo->inbound_auth = getBool("inbound_auth");
    repo->inbound_user = getStr("inbound_user");
    repo->inbound_pass = getStr("inbound_pass");

    repo->test_concurrent = getInt("test_concurrent");
    repo->test_latency_url = getStr("test_latency_url");
    repo->url_test_timeout_ms = getInt("url_test_timeout_ms");
    repo->speed_test_mode = getInt("speed_test_mode");
    repo->speed_test_timeout_ms = getInt("speed_test_timeout_ms");
    repo->simple_dl_url = getStr("simple_dl_url");

    repo->start_minimal = getBool("start_minimal");
    repo->skip_delete_confirmation = getBool("skip_delete_confirmation");
    repo->enable_stats = getBool("enable_stats");

    repo->user_agent = getStr("user_agent");
    repo->net_use_proxy = getBool("net_use_proxy");
    repo->sub_clear = getBool("sub_clear");
    repo->net_insecure = getBool("net_insecure");
    repo->allow_beta_update = getBool("allow_beta_update");

    repo->mux_default_on = getBool("mux_default_on");
    repo->mux_concurrency = getInt("mux_concurrency");
    repo->mux_protocol = getStr("mux_protocol");
    repo->mux_padding = getBool("mux_padding");

    repo->skip_cert = getBool("skip_cert");
    repo->utlsFingerprint = getStr("utlsFingerprint");
    repo->use_mozilla_certs = getBool("use_mozilla_certs");

    // Persist to SQLite. The assignments above only mutate the in-memory repo; without
    // this the user's changes are lost on restart. (Same field-then-Save() pattern as
    // on_commitDataRequest() in mainwindow.cpp.)
    repo->Save();
}

#undef SETTINGS_ROW
