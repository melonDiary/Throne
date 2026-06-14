#include <QThread>
#include <QMap>
#include <algorithm>
#include <core/server/gen/libcore.pb.h>
#include <include/api/RPC.h>
#include "include/ui/mainwindow_interface.h"
#include <include/stats/connections/connectionLister.hpp>



namespace Stats
{
    ConnectionLister* connection_lister = new ConnectionLister();

    ConnectionLister::ConnectionLister()
    {
        state = std::make_shared<QSet<QString>>();
    }

    void ConnectionLister::ForceUpdate()
    {
        mu.lock();
        update();
        mu.unlock();
    }


    void ConnectionLister::Loop()
    {
        while (true)
        {
            if (stop) return;
            QThread::msleep(1000);

            if (suspend || !Configs::dataManager->settingsRepo->enable_stats) continue;

            mu.lock();
            update();
            mu.unlock();
        }
    }

    void ConnectionLister::update()
    {
        libcore::ListConnectionsResp resp = API::defaultClient->ListConnections();

        QMap<QString, ConnectionMetadata> toUpdate;
        QMap<QString, ConnectionMetadata> toAdd;
        QSet<QString> newState;
        QList<ConnectionMetadata> sorted;
        QMap<QString, qint64> byProc, byDom, byPol;
        QSet<QString> procs;
        auto conns = resp.connections;
        for (auto conn : conns)
        {
            auto c = ConnectionMetadata();
            c.id = QString(conn.id.value().c_str());
            c.createdAtMs = conn.created_at.value();
            c.dest = QString(conn.dest.value().c_str());
            c.upload = conn.upload.value();
            c.download = conn.download.value();
            c.domain = QString(conn.domain.value().c_str());
            c.network = QString(conn.network.value().c_str());
            c.outbound = QString(conn.outbound.value().c_str());
            c.process = QString(conn.process.value().c_str());
            c.protocol = QString(conn.protocol.value().c_str());
            const qint64 b = c.upload + c.download;
            if (!c.process.isEmpty())  { byProc[c.process] += b; procs.insert(c.process); }
            if (!c.domain.isEmpty())     byDom[c.domain]   += b;
            if (!c.outbound.isEmpty())   byPol[c.outbound] += b;
            if (sort == Default)
            {
                if (state->contains(c.id))
                {
                    toUpdate[c.id] = c;
                } else
                {
                    toAdd[c.id] = c;
                }
            } else
            {
                sorted.append(c);
            }
            newState.insert(c.id);
        }

        state->clear();
        for (const auto& id : newState) state->insert(id);

        // Dashboard "Activity" stats: connection count, distinct processes, and the
        // top talkers grouped by client/domain/policy. Computed here (off the UI thread,
        // full list in hand) every tick regardless of sort mode.
        auto topN = [](const QMap<QString, qint64>& m, int n) {
            QList<QPair<QString, qint64>> v;
            for (auto it = m.begin(); it != m.end(); ++it) v.append({it.key(), it.value()});
            std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
            return v.mid(0, n);
        };
        const auto client = topN(byProc, 6);
        const auto domain = topN(byDom, 6);
        const auto policy = topN(byPol, 6);
        const int connCount = (int) newState.size();
        const int procCount = (int) procs.size();
        runOnUiThread([=] {
            GetMainWindow()->UpdateDashboardConnStats(connCount, procCount, client, domain, policy);
        });

        if (sort == Default)
        {
            runOnUiThread([=,this] {
                auto m = GetMainWindow();
                m->UpdateConnectionList(toUpdate, toAdd);
            });
        } else
        {
            if (sort == ByDownload)
            {
                std::sort(sorted.begin(), sorted.end(), [=,this](const ConnectionMetadata& a, const ConnectionMetadata& b)
                {
                    if (a.download == b.download) return asc ? a.id > b.id : a.id < b.id;
                    return asc ? a.download < b.download : a.download > b.download;
                });
            }
            if (sort == ByUpload)
            {
                std::sort(sorted.begin(), sorted.end(), [=,this](const ConnectionMetadata& a, const ConnectionMetadata& b)
                {
                   if (a.upload == b.upload) return asc ? a.id > b.id : a.id < b.id;
                   return asc ? a.upload < b.upload : a.upload > b.upload;
                });
            }
            if (sort == ByProcess)
            {
                std::sort(sorted.begin(), sorted.end(), [=,this](const ConnectionMetadata& a, const ConnectionMetadata& b)
                {
                    if (a.process == b.process) return asc ? a.id > b.id : a.id < b.id;
                    return asc ? a.process > b.process : a.process < b.process;
                });
            }
            if (sort == ByOutbound)
            {
                std::sort(sorted.begin(), sorted.end(), [=,this](const ConnectionMetadata& a, const ConnectionMetadata& b)
                    {
                        if (a.outbound == b.outbound) return asc ? a.id > b.id : a.id < b.id;
                        return asc ? a.outbound > b.outbound : a.outbound < b.outbound;
                    });
            }
            if (sort == ByProtocol)
            {
                std::sort(sorted.begin(), sorted.end(), [=,this](const ConnectionMetadata& a, const ConnectionMetadata& b)
                    {
                        if (a.protocol == b.protocol) return asc ? a.id > b.id : a.id < b.id;
                        return asc ? a.protocol > b.protocol : a.protocol < b.protocol;
                    });
            }
            runOnUiThread([=,this] {
                auto m = GetMainWindow();
                m->UpdateConnectionListWithRecreate(sorted);
            });
        }
    }

    void ConnectionLister::stopLoop()
    {
        stop = true;
    }

    void ConnectionLister::setSort(const ConnectionSort newSort)
    {
        if (newSort == ByTraffic)
        {
            if (sort == ByDownload && asc)
            {
                sort = ByUpload;
                asc = false;
                return;
            }
            if (sort == ByUpload && asc)
            {
                sort = ByDownload;
                asc = false;
                return;
            }
            if (sort == ByDownload)
            {
                asc = true;
                return;
            }
            if (sort == ByUpload)
            {
                asc = true;
                return;
            }
            sort = ByDownload;
            asc = false;
            return;
        }
        if (sort == newSort) asc = !asc;
        else
        {
            sort = newSort;
            asc = false;
        }
    }

}
