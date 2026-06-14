#include "include/stats/traffic/TrafficLooper.hpp"

#include "include/api/RPC.h"
#include "include/ui/mainwindow_interface.h"

#include <QThread>
#include <QJsonDocument>
#include <QElapsedTimer>
#include <QDate>

#include "include/database/ProfilesRepo.h"


namespace Stats {

    TrafficLooper *trafficLooper = new TrafficLooper;
    QElapsedTimer elapsedTimer;

    void TrafficLooper::UpdateAll() {
        if (Configs::dataManager->settingsRepo->disable_traffic_stats) {
            return;
        }

        auto resp = API::defaultClient->QueryStats();
        const auto now = elapsedTimer.elapsed();

        proxy->uplink_rate = 0;
        proxy->downlink_rate = 0;
        tick_delta = 0;

        // For each chain group, read the matched-outbound's delta-since-last-query
        // and credit it to every user-visible profile in the chain. Aggregate
        // rates from all groups into the proxy entry for the status bar.
        for (auto& group : groups) {
            const auto tagKey = group.watchTag.toStdString();
            // ups/downs are independent maps from the core; require both so a
            // one-sided entry can't throw out_of_range on the .at() below.
            if (!resp.ups.contains(tagKey) || !resp.downs.contains(tagKey)) continue;
            const auto interval = now - group.last_update;
            group.last_update = now;
            if (interval <= 0) continue;
            const auto up = resp.ups.at(tagKey);
            const auto down = resp.downs.at(tagKey);
            for (auto& profile : group.profiles) {
                profile->traffic_uplink += up;
                profile->traffic_downlink += down;
            }
            group.uplink_rate = static_cast<double>(up) * 1000.0 / static_cast<double>(interval);
            group.downlink_rate = static_cast<double>(down) * 1000.0 / static_cast<double>(interval);
            proxy->uplink_rate += group.uplink_rate;
            proxy->downlink_rate += group.downlink_rate;
            proxy_total += up + down;
            tick_delta += up + down;
        }

        // direct: not part of any chain group, tracked on its own for the
        // status-bar split.
        direct->uplink_rate = 0;
        direct->downlink_rate = 0;
        const std::string directTag = "direct";
        if (resp.ups.contains(directTag) && resp.downs.contains(directTag)) {
            const auto interval = now - direct_last_update;
            direct_last_update = now;
            if (interval > 0) {
                const auto up = resp.ups.at(directTag);
                const auto down = resp.downs.at(directTag);
                direct->uplink_rate = static_cast<double>(up) * 1000.0 / static_cast<double>(interval);
                direct->downlink_rate = static_cast<double>(down) * 1000.0 / static_cast<double>(interval);
                direct_total += up + down;
                tick_delta += up + down;
            }
        }
    }

    void TrafficLooper::Loop() {
        elapsedTimer.start();
        while (true) {
            QThread::msleep(1000); // refresh every one second

            if (Configs::dataManager->settingsRepo->disable_traffic_stats) {
                continue;
            }

            // profile start and stop
            if (!loop_enabled) {
                // 停止
                if (looping) {
                    looping = false;
                    runOnUiThread([=] {
                        auto m = GetMainWindow();
                        m->refresh_status("STOP");
                    });
                }
                runOnUiThread([=]
                {
                   auto m = GetMainWindow();
                   m->update_traffic_graph(0, 0, 0, 0);
                });
                continue;
            } else {
                // 开始
                if (!looping) {
                    looping = true;
                }
            }

            // do update, then snapshot everything the UI and persistence need
            // while still holding the lock. The UI lambda below captures only
            // by-value locals, so it never reads looper state (proxy/direct/
            // groups) that the next tick or SetChainGroups concurrently mutates.
            loop_mutex.lock();

            UpdateAll();

            const bool hasProxy = (proxy != nullptr);
            const QString statusText = hasProxy
                ? QObject::tr("Proxy: %1\nDirect: %2").arg(DisplaySpeed(proxy), DisplaySpeed(direct))
                : QString();
            const double proxyDown  = hasProxy ? proxy->downlink_rate  : 0;
            const double proxyUp    = hasProxy ? proxy->uplink_rate    : 0;
            const double directDown = hasProxy ? direct->downlink_rate : 0;
            const double directUp   = hasProxy ? direct->uplink_rate   : 0;
            const qint64 sProxyTotal  = proxy_total;
            const qint64 sDirectTotal = direct_total;

            // Rolling today/month buckets: lazy-load from settings, reset on date change,
            // accumulate this tick's bytes, persist every ~30 ticks (and snapshot for UI).
            if (today_bytes < 0) {
                auto *st = Configs::dataManager->settingsRepo.get();
                today_key = st->traffic_today_key;
                today_bytes = st->traffic_today.toLongLong();
                month_key = st->traffic_month_key;
                month_bytes = st->traffic_month.toLongLong();
            }
            const QString dayKey = QDate::currentDate().toString("yyyyMMdd");
            const QString monKey = QDate::currentDate().toString("yyyyMM");
            if (today_key != dayKey) { today_key = dayKey; today_bytes = 0; }
            if (month_key != monKey) { month_key = monKey; month_bytes = 0; }
            today_bytes += tick_delta;
            month_bytes += tick_delta;
            const qint64 sToday = today_bytes;
            const qint64 sMonth = month_bytes;
            if (++save_counter >= 30) {
                save_counter = 0;
                auto *st = Configs::dataManager->settingsRepo.get();
                st->traffic_today = QString::number(today_bytes); st->traffic_today_key = today_key;
                st->traffic_month = QString::number(month_bytes); st->traffic_month_key = month_key;
                st->Save();
            }

            // One proxy-list refresh and one batched traffic write per tick,
            // instead of one of each per profile.
            QList<int> ids;
            QList<std::shared_ptr<Configs::Profile>> toSave;
            for (const auto& group : groups) {
                for (const auto& profile : group.profiles) {
                    ids.append(profile->id);
                    toSave.append(profile);
                }
            }

            loop_mutex.unlock();

            // Persist off the UI thread; SaveTrafficBatch snapshots the traffic
            // values here on the looper thread (consistent with UpdateAll above).
            if (!toSave.isEmpty()) {
                Configs::dataManager->profilesRepo->SaveTrafficBatch(toSave);
            }

            runOnUiThread([=] {
                auto m = GetMainWindow();
                if (hasProxy) {
                    m->refresh_status(statusText);
                    m->update_traffic_graph(proxyDown, proxyUp, directDown, directUp);
                    m->update_total_traffic(sDirectTotal, sProxyTotal, sToday, sMonth);
                }
                if (!ids.isEmpty()) m->refresh_proxy_list(ids);
            });
        }
    }

    void TrafficLooper::SetChainGroups(const QList<Configs::TrafficChainGroup>& configGroups) {
        // Called from a worker thread on profile start; lock so rebuilding
        // proxy/direct/groups can't race with the looper thread's UpdateAll().
        QMutexLocker locker(&loop_mutex);
        proxy = std::make_shared<TrafficLooperEntry>();
        proxy->tag = "proxy";
        direct = std::make_shared<TrafficLooperEntry>();
        direct->tag = "direct";

        // Seed last_update to "now" so the first delta lands against the next
        // tick rather than against time zero — otherwise the first rate sample
        // gets divided by however long the app has been up.
        const auto now = elapsedTimer.isValid() ? elapsedTimer.elapsed() : 0;

        groups.clear();
        proxy_total = 0;
        direct_total = 0;
        for (const auto& configGroup : configGroups) {
            if (configGroup.watchTag.isEmpty() || configGroup.profiles.isEmpty()) continue;
            TrafficLooperGroup g;
            g.watchTag = configGroup.watchTag;
            g.profiles = configGroup.profiles;
            g.last_update = now;
            groups.append(g);
        }
        direct_last_update = now;
    }

} // namespace Stats
