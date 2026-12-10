/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarserver.h"
#include "akonadipimcalendar_debug.h"

#include <QDBusConnection>
#include <QDBusPendingReply>

using namespace Qt::Literals::StringLiterals;

static const QString serverInterface = u"org.pim.dataprovider.Calendar.Server"_s;

AkonadiPimCalendarServer::AkonadiPimCalendarServer(const QString &service, const QString &serverId, const QString &serverPath, QObject *parent)
    : QObject(parent)
    , mService(service)
    , mserverId(serverId)
    , mPath(serverPath)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(mService, mPath, serverInterface, u"calendarCreated"_s, this, SLOT(slotCalendarCreated(AkonadiPimCalendarItem)));
    bus.connect(mService, mPath, serverInterface, u"calendarChanged"_s, this, SLOT(slotCalendarChanged(AkonadiPimCalendarItem)));
    bus.connect(mService, mPath, serverInterface, u"calendarDeleted"_s, this, SLOT(slotCalendarDeleted(QString, QString)));
    const auto request = QDBusMessage::createMethodCall(mService, mPath, serverInterface, u"getCalendars"_s);
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarServer::slotGetCalendars);
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarServer::calendars() const
{
    return {};
}

void AkonadiPimCalendarServer::slotGetCalendars(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QList<QVariantMap>> reply = *call;
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load calendars for service: " << mserverId;
        return;
    }
    for (const auto &calendar : reply.value()) {
        if (!calendar.contains(QStringLiteral("path")) || !calendar.contains(QStringLiteral("id"))) {
            qCWarning(AKONADIPIMCALENDAR_LOG) << "Incomplete calendar : missing path or id";
            continue;
        }
        mCalendars.insert(calendar.value(QStringLiteral("id")).toString(), std::make_shared<AkonadiPimCalendarCalendar>());
    }
    call->deleteLater();
}

void AkonadiPimCalendarServer::slotCalendarCreated(const AkonadiPimCalendarItem &item)
{
    if (mCalendars.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    const auto id = item.data.value(QStringLiteral("id")).toString();
    auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>();
    mCalendars.insert(id, calendarPtr);
}

void AkonadiPimCalendarServer::slotCalendarChanged(const AkonadiPimCalendarItem &item)
{
    auto calendar = mCalendars.value(item.id);
    if (!calendar) {
        return;
    }
}

void AkonadiPimCalendarServer::slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId)
{
    Q_UNUSED(serverId);
    mCalendars.remove(calendarId);
}
