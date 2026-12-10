/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarprovider.h"
#include "akonadipimcalendar_debug.h"

#include <QDBusConnection>
#include <QDBusPendingReply>

using namespace Qt::Literals::StringLiterals;

static const QString managementPath = u"/org/pim/dataprovider/Calendar/Management"_s;
static const QString managementInterface = u"org.pim.dataprovider.Calendar.Management"_s;

AkonadiPimCalendarProvider::AkonadiPimCalendarProvider(const QString &service, QObject *parent)
    : QObject(parent)
    , mService(service)
{
    registerAkonadiPimCalendarTypes();
    auto bus = QDBusConnection::sessionBus();
    bus.connect(mService, managementPath, managementInterface, u"serverCreated"_s, this, SLOT(slotServerCreated(AkonadiPimCalendarItem)));
    bus.connect(mService, managementPath, managementInterface, u"serverDeleted"_s, this, SLOT(slotServerDeleted(QString)));
    const auto request = QDBusMessage::createMethodCall(mService, managementPath, managementInterface, u"getServers"_s);
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarProvider::slotGetServers);
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarProvider::calendars() const
{
    QList<KCalendarCore::Calendar::Ptr> calendars;
    for (const auto &server : mServers) {
        calendars << server->calendars();
    }
    return calendars;
}

void AkonadiPimCalendarProvider::slotGetServers(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QList<QVariantMap>> reply = *call;
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load servers: " << reply.error();
        return;
    }
    for (const auto &server : reply.value()) {
        if (!server.contains(QStringLiteral("path")) || !server.contains(QStringLiteral("id"))) {
            qCWarning(AKONADIPIMCALENDAR_LOG) << "Incomplete servers provider : missing path or id";
            continue;
        }
        mServers.insert(server.value(QStringLiteral("id")).toString(),
                        std::make_shared<AkonadiPimCalendarServer>(mService,
                                                                   server.value(QStringLiteral("id")).toString(),
                                                                   server.value(QStringLiteral("path")).toString()));
    }
    call->deleteLater();
}

void AkonadiPimCalendarProvider::slotServerCreated(const AkonadiPimCalendarItem &item)
{
    if (mServers.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    mServers.insert(item.id,
                    std::make_shared<AkonadiPimCalendarServer>(mService,
                                                               item.data.value(QStringLiteral("id")).toString(),
                                                               item.data.value(QStringLiteral("path")).toString()));
}

void AkonadiPimCalendarProvider::slotServerDeleted(const QString &itemId)
{
    mServers.remove(itemId);
}
