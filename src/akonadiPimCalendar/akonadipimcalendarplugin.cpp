/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarplugin.h"
#include "akonadipimcalendar_debug.h"

#include <QDBusConnection>
#include <QDBusPendingReply>

using namespace Qt::Literals::StringLiterals;

static const QString servicePrefix = u"org.pim.dataprovider.Calendar1"_s;
static const QString managementPath = u"/org/pim/dataprovider/Calendar/Management"_s;
static const QString managementInterface = u"org.pim.dataprovider.Calendar.Management"_s;

AkonadiPimCalendarPlugin::AkonadiPimCalendarPlugin(QObject *parent, const QVariantList &args)
    : CalendarPlugin(parent, args)

{
    registerAkonadiPimCalendarTypes();
    auto bus = QDBusConnection::sessionBus();
    bus.connect(servicePrefix, managementPath, managementInterface, u"serverCreated"_s, this, SLOT(slotServerCreated(AkonadiPimCalendarItem)));
    bus.connect(servicePrefix, managementPath, managementInterface, u"serverDeleted"_s, this, SLOT(slotServerDeleted(QString)));
    const auto request = QDBusMessage::createMethodCall(servicePrefix, managementPath, managementInterface, u"getServers"_s);
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarPlugin::slotGetServers);
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarPlugin::calendars() const
{
    QList<KCalendarCore::Calendar::Ptr> calendars;
    for (const auto &server : mServers) {
        calendars << server->getCalendars();
    }
    return calendars;
}

void AkonadiPimCalendarPlugin::slotGetServers(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QList<QVariantMap>> reply = *call;
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load calendar providers: " << reply.error();
        return;
    }
    for (const auto &server : reply.value()) {
        if (!server.contains(QStringLiteral("path")) || !server.contains(QStringLiteral("id"))) {
            qCWarning(AKONADIPIMCALENDAR_LOG) << "Incomplete calendar provider : missing path or id";
            continue;
        }
        mServers.insert(
            server.value(QStringLiteral("id")).toString(),
            std::make_shared<AkonadiPimCalendarProvider>(server.value(QStringLiteral("id")).toString(), server.value(QStringLiteral("path")).toString()));
    }
    call->deleteLater();
}

void AkonadiPimCalendarPlugin::slotServerCreated(const AkonadiPimCalendarItem &item)
{
    if (mServers.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    mServers.insert(
        item.id,
        std::make_shared<AkonadiPimCalendarProvider>(item.data.value(QStringLiteral("id")).toString(), item.data.value(QStringLiteral("path")).toString()));
}

void AkonadiPimCalendarPlugin::slotServerDeleted(const QString &itemId)
{
    mServers.remove(itemId);
}

#include "moc_akonadipimcalendarplugin.cpp"
