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
    auto calendars = QList<KCalendarCore::Calendar::Ptr>();
    for (const auto &calendar : mCalendars) {
        calendars.append(calendar->Calendar());
    }
    return calendars;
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
        const auto id = calendar.value(QStringLiteral("id")).toString();
        auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>(id, calendar.value(QStringLiteral("path")).toString());
        if (calendar.contains(QStringLiteral("name"))) {
            calendarPtr->setName(calendar.value(QStringLiteral("name")).toString());
        }
        if (calendar.contains(QStringLiteral("color"))) {
            calendarPtr->setColor(calendar.value(QStringLiteral("color")).toString());
        }
        mCalendars.insert(id, calendarPtr);
    }
    call->deleteLater();
}

void AkonadiPimCalendarProvider::slotCalendarCreated(const AkonadiPimCalendarItem &item)
{
    if (mCalendars.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    const auto id = item.data.value(QStringLiteral("id")).toString();
    auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>(id, item.data.value(QStringLiteral("path")).toString());
    if (item.data.contains(QStringLiteral("name"))) {
        calendarPtr->setName(item.data.value(QStringLiteral("name")).toString());
    }
    if (item.data.contains(QStringLiteral("color"))) {
        calendarPtr->setColor(item.data.value(QStringLiteral("color")).toString());
    }
    mCalendars.insert(id, calendarPtr);
}

void AkonadiPimCalendarProvider::slotCalendarChanged(const AkonadiPimCalendarItem &item)
{
    auto calendar = mCalendars.value(item.id);
    if (!calendar) {
        return;
    }

    if (item.data.contains(QStringLiteral("name"))) {
        calendar->setName(item.data.value(QStringLiteral("name")).toString());
    }
    if (item.data.contains(QStringLiteral("color"))) {
        calendar->setColor(item.data.value(QStringLiteral("color")).toString());
    }
}

void AkonadiPimCalendarProvider::slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId)
{
    Q_UNUSED(serverId);
    mCalendars.remove(calendarId);
}
