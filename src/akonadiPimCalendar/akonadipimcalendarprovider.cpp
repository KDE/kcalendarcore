/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarprovider.h"
#include "akonadipimcalendar_debug.h"

#include <QDBusConnection>
#include <QDBusPendingReply>

using namespace Qt::Literals::StringLiterals;

static const QString servicePrefix = u"org.pim.dataprovider.Calendar1"_s;
static const QString serverInterface = u"org.pim.dataprovider.Calendar.Server"_s;

AkonadiPimCalendarProvider::AkonadiPimCalendarProvider(const QString &providerId, const QString &providerPath, QObject *parent)
    : QObject(parent)
    , mProviderId(providerId)
    , mPath(providerPath)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(servicePrefix, mPath, serverInterface, u"calendarCreated"_s, this, SLOT(slotCalendarCreated(AkonadiPimCalendarItem)));
    bus.connect(servicePrefix, mPath, serverInterface, u"calendarChanged"_s, this, SLOT(slotCalendarChanged(AkonadiPimCalendarItem)));
    bus.connect(servicePrefix, mPath, serverInterface, u"calendarDeleted"_s, this, SLOT(slotCalendarDeleted(QString, QString)));
    const auto request = QDBusMessage::createMethodCall(servicePrefix, mPath, serverInterface, u"getCalendars"_s);
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarProvider::slotGetCalendars);
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarProvider::getCalendars() const
{
    return {};
}

void AkonadiPimCalendarProvider::slotGetCalendars(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QList<QVariantMap>> reply = *call;
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load calendars for provider: " << mProviderId;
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

void AkonadiPimCalendarProvider::slotCalendarCreated(const AkonadiPimCalendarItem &item)
{
    if (mCalendars.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    const auto id = item.data.value(QStringLiteral("id")).toString();
    auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>();
    mCalendars.insert(id, calendarPtr);
}

void AkonadiPimCalendarProvider::slotCalendarChanged(const AkonadiPimCalendarItem &item)
{
    auto calendar = mCalendars.value(item.id);
    if (!calendar) {
        return;
    }
}

void AkonadiPimCalendarProvider::slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId)
{
    Q_UNUSED(serverId);
    mCalendars.remove(calendarId);
}
