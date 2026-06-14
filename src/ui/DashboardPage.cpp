#include "include/ui/DashboardPage.h"
#include "include/global/Configs.hpp"
#include "include/database/RoutesRepo.h"
#include "include/database/SettingsRepo.h"
#include "include/database/entities/RouteRule.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QFrame>
#include <QFont>
#include <QGraphicsDropShadowEffect>
#include <QColor>
#include <QEvent>
#include <QButtonGroup>
#include <QPainter>
#include <QPolygonF>
#include <QPaintEvent>

// Minimal traffic sparkline over the last N total-speed samples — replaces the vendored
// SpeedWidget (whose 代理/直连 legend overlapped the plot). ponytail: ~30 lines, no legend.
class Sparkline : public QWidget {
public:
    explicit Sparkline(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(140); }
    void addPoint(double v) {
        m_data.append(v);
        while (m_data.size() > 60) m_data.removeFirst();
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        if (m_data.size() < 2) return;
        const double w = width(), h = height();
        double mx = 1.0;
        for (double v : m_data) mx = qMax(mx, v);
        QPolygonF line;
        for (int i = 0; i < m_data.size(); ++i)
            line << QPointF(w * i / (m_data.size() - 1), h - 2 - (h - 8) * (m_data[i] / mx));
        QPolygonF area = line;
        area << QPointF(w, h) << QPointF(0, h);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 122, 255, 38));
        p.drawPolygon(area);
        QPen pen(QColor(0, 122, 255));
        pen.setWidth(2);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(line);
    }
private:
    QList<double> m_data;
};

// === Helper: styled card wrapper ===
static QFrame* makeCard(QWidget *inner) {
    auto *frame = new QFrame();
    frame->setObjectName("SurgeCard");
    frame->setAttribute(Qt::WA_StyledBackground, true);
    // A widget-local stylesheet reliably wins over the global qdarkstyle cascade,
    // which otherwise suppresses the card QFrame's background/border. With the local
    // background in place, a drop-shadow effect composites correctly for the Surge look.
    frame->setStyleSheet(
        "QFrame#SurgeCard { background-color: #ffffff; border: 1px solid #e3e3e8;"
        " border-radius: 12px; }");
    auto *shadow = new QGraphicsDropShadowEffect(frame);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 2);
    shadow->setColor(QColor(0, 0, 0, 30));
    frame->setGraphicsEffect(shadow);
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);
    layout->addWidget(inner);
    return frame;
}

// === Status Bar: NO EVENT | System Proxy ● Enhanced Mode ● ===
QWidget* DashboardPage::createStatusBar() {
    auto *bar = new QWidget();
    bar->setObjectName("SurgeStatusBar");
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(20, 8, 20, 8);

    m_eventLabel = new QPushButton("NO EVENT");
    m_eventLabel->setObjectName("EventBadge");
    m_eventLabel->setCursor(Qt::PointingHandCursor);
    m_eventLabel->setFlat(true);
    connect(m_eventLabel, &QPushButton::clicked, this, &DashboardPage::navigateToLogs);
    layout->addWidget(m_eventLabel);

    layout->addStretch();

    // Each pill is a clickable QFrame (dot + text). Child labels are transparent to mouse
    // events so the click reaches the frame, where eventFilter() turns it into a signal.
    auto makePill = [&](const QString &text, QLabel *&dot) -> QWidget* {
        auto *pill = new QFrame();
        pill->setObjectName("StatusPill");
        pill->setAttribute(Qt::WA_StyledBackground, true);
        pill->setCursor(Qt::PointingHandCursor);
        auto *pl = new QHBoxLayout(pill);
        pl->setContentsMargins(12, 5, 12, 5);
        pl->setSpacing(6);
        dot = new QLabel("●");
        dot->setAttribute(Qt::WA_TransparentForMouseEvents);
        dot->setStyleSheet("color: #c7c7cc; font-size: 10px;"); // off (gray) until updateSpModes()
        pl->addWidget(dot);
        auto *lbl = new QLabel(text);
        lbl->setObjectName("StatusBadgeLabel");
        lbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        pl->addWidget(lbl);
        pill->installEventFilter(this);
        return pill;
    };

    m_spPill = makePill("System Proxy", m_systemProxyDot);
    layout->addWidget(m_spPill);

    layout->addSpacing(12);

    m_emPill = makePill("Enhanced Mode", m_enhancedModeDot);
    layout->addWidget(m_emPill);

    return bar;
}

// === Info Row: NETWORK | PROFILE | OUTBOUND MODE | EXTERNAL IP ===
QWidget* DashboardPage::createInfoRow() {
    auto *row = new QWidget();
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(20, 0, 20, 8);
    layout->setSpacing(48);

    auto addInfo = [&](const QString &label, QLabel *&value) {
        auto *col = new QVBoxLayout();
        col->setSpacing(2);
        auto *lbl = new QLabel(label);
        lbl->setObjectName("InfoLabel");
        col->addWidget(lbl);
        value = new QLabel("--");
        value->setObjectName("InfoValue");
        col->addWidget(value);
        layout->addLayout(col);
    };

    addInfo("NETWORK", m_networkValue);
    addInfo("PROFILE", m_profileValue);
    addInfo("OUTBOUND MODE", m_outboundValue);
    addInfo("EXTERNAL IP", m_externalIpValue);

    layout->addStretch();
    return row;
}

// === Latency Card: INTERNET LATENCY ===
QWidget* DashboardPage::createLatencyCard() {
    auto *inner = new QWidget();
    auto *layout = new QVBoxLayout(inner);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Header row
    auto *headerLayout = new QHBoxLayout();
    auto *titleLabel = new QLabel("INTERNET LATENCY");
    titleLabel->setObjectName("CardTitle");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    layout->addLayout(headerLayout);

    // Main latency value
    m_latencyValue = new QLabel("--");
    m_latencyValue->setObjectName("CardBigValue");
    layout->addWidget(m_latencyValue);

    // Sub-row: Router / DNS / Proxy
    auto *subRow = new QHBoxLayout();
    subRow->setSpacing(24);

    auto addSubItem = [&](const QString &label, QLabel *&value) {
        auto *col = new QVBoxLayout();
        col->setSpacing(0);
        auto *lbl = new QLabel(label);
        lbl->setObjectName("SubLabel");
        col->addWidget(lbl);
        value = new QLabel("--");
        value->setObjectName("SubValue");
        col->addWidget(value);
        subRow->addLayout(col);
    };

    addSubItem("ROUTER", m_routerValue);
    addSubItem("DNS", m_dnsValue);
    addSubItem("PROXY", m_proxyLatencyValue);

    subRow->addStretch();
    layout->addLayout(subRow);

    return makeCard(inner);
}

// === Speed Cards: UPLOAD + DOWNLOAD ===
QWidget* DashboardPage::createSpeedCards() {
    auto *container = new QWidget();
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    // Upload card
    {
        auto *inner = new QWidget();
        auto *il = new QVBoxLayout(inner);
        il->setContentsMargins(0, 0, 0, 0);
        il->setSpacing(4);

        auto *titleRow = new QHBoxLayout();
        auto *title = new QLabel("UPLOAD");
        title->setObjectName("CardTitle");
        titleRow->addWidget(title);
        titleRow->addStretch();
        il->addLayout(titleRow);

        auto *valRow = new QHBoxLayout();
        valRow->setSpacing(4);
        m_uploadValue = new QLabel("0");
        m_uploadValue->setObjectName("CardBigValue");
        valRow->addWidget(m_uploadValue);
        auto *unit = new QLabel("KB/s");
        unit->setObjectName("CardUnit");
        valRow->addWidget(unit);
        valRow->addStretch();
        il->addLayout(valRow);

        il->addStretch();

        layout->addWidget(makeCard(inner), 1);
    }

    // Download card
    {
        auto *inner = new QWidget();
        auto *il = new QVBoxLayout(inner);
        il->setContentsMargins(0, 0, 0, 0);
        il->setSpacing(4);

        auto *titleRow = new QHBoxLayout();
        auto *title = new QLabel("DOWNLOAD");
        title->setObjectName("CardTitle");
        titleRow->addWidget(title);
        titleRow->addStretch();
        il->addLayout(titleRow);

        auto *valRow = new QHBoxLayout();
        valRow->setSpacing(4);
        m_downloadValue = new QLabel("0");
        m_downloadValue->setObjectName("CardBigValue");
        valRow->addWidget(m_downloadValue);
        auto *unit = new QLabel("KB/s");
        unit->setObjectName("CardUnit");
        valRow->addWidget(unit);
        valRow->addStretch();
        il->addLayout(valRow);

        il->addStretch();

        layout->addWidget(makeCard(inner), 1);
    }

    return container;
}

// === Active Connections Card ===
QWidget* DashboardPage::createConnectionsCard() {
    auto *inner = new QWidget();
    auto *layout = new QVBoxLayout(inner);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *headerLayout = new QHBoxLayout();
    auto *title = new QLabel("ACTIVE CONNECTION");
    title->setObjectName("CardTitle");
    headerLayout->addWidget(title);
    headerLayout->addStretch();
    auto *dot = new QLabel("●");
    dot->setObjectName("StatusDotGreen");
    headerLayout->addWidget(dot);
    layout->addLayout(headerLayout);

    m_connectionsValue = new QLabel("0");
    m_connectionsValue->setObjectName("CardBigValue");
    layout->addWidget(m_connectionsValue);

    // Sub-row: Processes / Devices
    auto *subRow = new QHBoxLayout();
    subRow->setSpacing(24);

    auto addSub = [&](const QString &label, QLabel *&value) {
        auto *col = new QVBoxLayout();
        col->setSpacing(0);
        auto *lbl = new QLabel(label);
        lbl->setObjectName("SubLabel");
        col->addWidget(lbl);
        value = new QLabel("0");
        value->setObjectName("SubValue");
        col->addWidget(value);
        subRow->addLayout(col);
    };

    addSub("Processes", m_processesValue);
    addSub("Devices", m_devicesValue);
    subRow->addStretch();
    layout->addLayout(subRow);

    return makeCard(inner);
}

// === Traffic Chart Card ===
QWidget* DashboardPage::createTrafficChartCard() {
    auto *inner = new QWidget();
    auto *layout = new QVBoxLayout(inner);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *headerLayout = new QHBoxLayout();
    auto *title = new QLabel("TRAFFIC");
    title->setObjectName("CardTitle");
    headerLayout->addWidget(title);
    headerLayout->addStretch();

    // ALL / PROXY toggle
    auto *allBtn = new QPushButton("ALL");
    allBtn->setObjectName("TrafficToggle");
    allBtn->setCheckable(true);
    allBtn->setChecked(true);
    auto *proxyBtn = new QPushButton("PROXY");
    proxyBtn->setObjectName("TrafficToggle");
    proxyBtn->setCheckable(true);
    headerLayout->addWidget(allBtn);
    headerLayout->addWidget(proxyBtn);
    layout->addLayout(headerLayout);

    auto *spark = new Sparkline(inner);
    m_spark = spark;
    layout->addWidget(spark);

    return makeCard(inner);
}

// === Total Traffic Card ===
QWidget* DashboardPage::createTotalTrafficCard() {
    auto *inner = new QWidget();
    auto *layout = new QVBoxLayout(inner);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *headerLayout = new QHBoxLayout();
    auto *title = new QLabel("TOTAL TRAFFIC");
    title->setObjectName("CardTitle");
    headerLayout->addWidget(title);
    headerLayout->addStretch();

    m_todayBtn = new QPushButton("TODAY");
    m_todayBtn->setObjectName("TrafficToggle");
    m_todayBtn->setCheckable(true);
    m_todayBtn->setChecked(true);
    m_monthBtn = new QPushButton("MONTH");
    m_monthBtn->setObjectName("TrafficToggle");
    m_monthBtn->setCheckable(true);
    auto *ttGrp = new QButtonGroup(this);
    ttGrp->setExclusive(true);
    ttGrp->addButton(m_todayBtn, 0);
    ttGrp->addButton(m_monthBtn, 1);
    connect(ttGrp, &QButtonGroup::idClicked, this, [this](int id) {
        m_totalMode = id;
        qint64 shown = id == 1 ? m_monthBytes : m_todayBytes;
        m_totalTrafficValue->setText(QString::number(shown / (1024.0 * 1024.0), 'f', 0));
    });
    headerLayout->addWidget(m_todayBtn);
    headerLayout->addWidget(m_monthBtn);
    layout->addLayout(headerLayout);

    auto *valRow = new QHBoxLayout();
    valRow->setSpacing(4);
    m_totalTrafficValue = new QLabel("0");
    m_totalTrafficValue->setObjectName("CardBigValue");
    valRow->addWidget(m_totalTrafficValue);
    auto *unit = new QLabel("MB");
    unit->setObjectName("CardUnit");
    valRow->addWidget(unit);
    valRow->addStretch();
    layout->addLayout(valRow);

    // Direct / Proxy breakdown
    auto *breakdownRow = new QHBoxLayout();
    breakdownRow->setSpacing(4);

    auto *directLbl = new QLabel("DIRECT");
    directLbl->setObjectName("SubLabel");
    breakdownRow->addWidget(directLbl);
    m_directTrafficValue = new QLabel("0 MB");
    m_directTrafficValue->setObjectName("SubValue");
    breakdownRow->addWidget(m_directTrafficValue);

    breakdownRow->addStretch();

    auto *proxyLbl = new QLabel("PROXY");
    proxyLbl->setObjectName("SubLabel");
    breakdownRow->addWidget(proxyLbl);
    m_proxyTrafficValue = new QLabel("0 MB");
    m_proxyTrafficValue->setObjectName("SubValue");
    breakdownRow->addWidget(m_proxyTrafficValue);
    layout->addLayout(breakdownRow);

    // Segmented progress bar (visual only)
    auto *progressBar = new QFrame();
    progressBar->setObjectName("TrafficProgressBar");
    progressBar->setFixedHeight(12);
    progressBar->setMinimumWidth(200);
    layout->addWidget(progressBar);

    return makeCard(inner);
}

// === Client List Card ===
QWidget* DashboardPage::createClientListCard() {
    auto *inner = new QWidget();
    auto *layout = new QVBoxLayout(inner);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto *headerLayout = new QHBoxLayout();
    headerLayout->addStretch();
    m_clientBtn = new QPushButton("CLIENT");
    m_clientBtn->setObjectName("TrafficToggle");
    m_clientBtn->setCheckable(true);
    m_clientBtn->setChecked(true);
    m_domainBtn = new QPushButton("DOMAIN");
    m_domainBtn->setObjectName("TrafficToggle");
    m_domainBtn->setCheckable(true);
    m_policyBtn = new QPushButton("POLICY");
    m_policyBtn->setObjectName("TrafficToggle");
    m_policyBtn->setCheckable(true);
    auto *grp = new QButtonGroup(this);
    grp->setExclusive(true);
    grp->addButton(m_clientBtn, 0);
    grp->addButton(m_domainBtn, 1);
    grp->addButton(m_policyBtn, 2);
    connect(grp, &QButtonGroup::idClicked, this, [this](int id) { m_clientMode = id; renderClientList(); });
    headerLayout->addWidget(m_clientBtn);
    headerLayout->addWidget(m_domainBtn);
    headerLayout->addWidget(m_policyBtn);
    layout->addLayout(headerLayout);

    m_clientListWidget = new QWidget();
    m_clientListWidget->setObjectName("ClientListInner");
    auto *clientLayout = new QVBoxLayout(m_clientListWidget);
    clientLayout->setContentsMargins(0, 4, 0, 0);
    clientLayout->setSpacing(0);
    layout->addWidget(m_clientListWidget);

    return makeCard(inner);
}

// === Build main UI ===
void DashboardPage::buildUI() {
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // Status bar
    outerLayout->addWidget(createStatusBar());

    // Scroll area for main content
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setObjectName("DashboardScroll");

    auto *content = new QWidget();
    auto *mainLayout = new QVBoxLayout(content);
    mainLayout->setContentsMargins(20, 8, 20, 16);
    mainLayout->setSpacing(12);

    // Title
    auto *title = new QLabel("Activity");
    title->setObjectName("PageTitle");
    mainLayout->addWidget(title);

    // Info row
    mainLayout->addWidget(createInfoRow());

    // Grid of cards: 3 columns
    auto *grid = new QGridLayout();
    grid->setSpacing(12);

    // Row 0: Latency card (spans 1 col) | Upload + Download (2 cols)
    grid->addWidget(createLatencyCard(), 0, 0);
    grid->addWidget(createSpeedCards(), 0, 1, 1, 2);

    // Row 1: Active connections (1 col) | Traffic chart (2 cols)
    grid->addWidget(createConnectionsCard(), 1, 0);
    grid->addWidget(createTrafficChartCard(), 1, 1, 1, 2);

    // Row 2: Total traffic (1 col) | Client list (2 cols)
    grid->addWidget(createTotalTrafficCard(), 2, 0);
    grid->addWidget(createClientListCard(), 2, 1, 1, 2);

    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);

    mainLayout->addLayout(grid);
    mainLayout->addStretch();

    scroll->setWidget(content);
    outerLayout->addWidget(scroll, 1);
}

// === Constructor ===
DashboardPage::DashboardPage(QWidget *parent) : QWidget(parent) {
    setObjectName("DashboardPage");
    buildUI();
}

// === Formatters ===
QString DashboardPage::formatSpeed(int bytesPerSec) {
    if (bytesPerSec < 1024) return QString::number(bytesPerSec);
    if (bytesPerSec < 1024 * 1024) return QString::number(bytesPerSec / 1024, 'f', 0);
    return QString::number(bytesPerSec / (1024.0 * 1024.0), 'f', 1);
}

QString DashboardPage::formatBytes(qint64 bytes) {
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 0);
    if (bytes < 1024LL * 1024 * 1024) return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QString("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

// === Update methods ===
void DashboardPage::updateTraffic(int proxyDl, int proxyUp, int directDl, int directUp) {
    m_uploadValue->setText(formatSpeed(proxyUp));
    m_downloadValue->setText(formatSpeed(proxyDl));
    if (m_spark) static_cast<Sparkline *>(m_spark)->addPoint(proxyDl + proxyUp + directDl + directUp);
}

void DashboardPage::updateStatus(const QString &runningProfile, bool isConnected) {
    m_profileValue->setText(runningProfile.isEmpty() ? "None" : runningProfile);
    m_outboundValue->setText(isConnected ? "Rule-Based Proxy" : "Direct");
}

void DashboardPage::updateNetwork(const QString &name) {
    m_networkValue->setText(name.isEmpty() ? "--" : name);
}

void DashboardPage::updateSpModes(bool systemProxyOn, bool vpnOn) {
    if (m_systemProxyDot)
        m_systemProxyDot->setStyleSheet(QString("color: %1; font-size: 10px;")
                                            .arg(systemProxyOn ? "#34c759" : "#c7c7cc"));
    if (m_enhancedModeDot)
        m_enhancedModeDot->setStyleSheet(QString("color: %1; font-size: 10px;")
                                             .arg(vpnOn ? "#34c759" : "#c7c7cc"));
}

bool DashboardPage::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::MouseButtonRelease) {
        if (obj == m_spPill) { emit toggleSystemProxy(); return true; }
        if (obj == m_emPill) { emit toggleVpn(); return true; }
    }
    return QWidget::eventFilter(obj, event);
}

void DashboardPage::updateConnectionCount(int count, int processes, int devices) {
    m_connectionsValue->setText(QString::number(count));
    m_processesValue->setText(QString::number(processes));
    m_devicesValue->setText(QString::number(devices));
}

void DashboardPage::updateLatency(int internetMs, int routerMs, int dnsMs, int proxyMs) {
    m_latencyValue->setText(internetMs > 0 ? QString("%1 ms").arg(internetMs) : "--");
    m_routerValue->setText(routerMs >= 0 ? QString("%1 ms").arg(routerMs) : "≤1 ms");
    m_dnsValue->setText(dnsMs >= 0 ? QString("%1 ms").arg(dnsMs) : "--");
    m_proxyLatencyValue->setText(proxyMs >= 0 ? QString("%1 ms").arg(proxyMs) : "--");
}

void DashboardPage::updateExternalIp(const QString &ip) {
    m_externalIpValue->setText(ip.isEmpty() ? "--" : ip);
}

void DashboardPage::updateTotalTraffic(qint64 directBytes, qint64 proxyBytes, qint64 todayBytes, qint64 monthBytes) {
    m_todayBytes = todayBytes;
    m_monthBytes = monthBytes;
    qint64 shown = m_totalMode == 1 ? monthBytes : todayBytes;
    m_totalTrafficValue->setText(QString::number(shown / (1024.0 * 1024.0), 'f', 0));
    m_directTrafficValue->setText(formatBytes(directBytes));
    m_proxyTrafficValue->setText(formatBytes(proxyBytes));
}

void DashboardPage::updateClientList(const QList<QPair<QString, qint64>> &client,
                                     const QList<QPair<QString, qint64>> &domain,
                                     const QList<QPair<QString, qint64>> &policy) {
    m_clientData = client;
    m_domainData = domain;
    m_policyData = policy;
    renderClientList();
}

void DashboardPage::renderClientList() {
    auto *lay = qobject_cast<QVBoxLayout *>(m_clientListWidget->layout());
    if (!lay) return;
    QLayoutItem *item;
    while ((item = lay->takeAt(0))) {
        if (auto *w = item->widget()) w->deleteLater();
        delete item;
    }
    const auto &data = m_clientMode == 1 ? m_domainData
                     : m_clientMode == 2 ? m_policyData
                                         : m_clientData;
    for (const auto &e : data) {
        auto *row = new QWidget();
        auto *rl = new QHBoxLayout(row);
        rl->setContentsMargins(0, 2, 0, 2);
        rl->addWidget(new QLabel(e.first));
        rl->addStretch();
        auto *val = new QLabel(formatBytes(e.second));
        val->setStyleSheet("color: #8e8e93;");
        rl->addWidget(val);
        lay->addWidget(row);
    }
    // ponytail: name + bytes rows; no per-app icons or progress bars. Add if asked.
}
