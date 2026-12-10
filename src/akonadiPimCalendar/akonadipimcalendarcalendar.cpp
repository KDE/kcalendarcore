/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarcalendar.h"
#include "akonadipimcalendar_debug.h"

#include <KCalendarCore/ICalFormat>
#include <QDBusConnection>
#include <QDBusPendingReply>

using namespace Qt::Literals::StringLiterals;

static const QString servicePrefix = u"org.pim.dataprovider.Calendar1"_s;
static const QString calendarInterface = u"org.pim.dataprovider.Calendar.Server.Calendar"_s;

AkonadiPimCalendarCalendar::AkonadiPimCalendarCalendar(const QString &calendarId, const QString &path, QObject *parent)
    : QObject(parent)
    , mId(calendarId)
    , mPath(path)
    , mCalendar(KCalendarCore::MemoryCalendar::Ptr::create(QTimeZone::systemTimeZone()))
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(servicePrefix, mPath, calendarInterface, u"eventAdded"_s, this, SLOT(slotEventAdded(QString)));
    bus.connect(servicePrefix, mPath, calendarInterface, u"eventChanged"_s, this, SLOT(slotEventChanged(QString)));
    bus.connect(servicePrefix, mPath, calendarInterface, u"eventDeleted"_s, this, SLOT(slotEventDeleted(QString)));
    const auto request = QDBusMessage::createMethodCall(servicePrefix, mPath, calendarInterface, u"getEvents"_s);
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarCalendar::slotGetEvents);
}

KCalendarCore::Calendar::Ptr AkonadiPimCalendarCalendar::Calendar() const
{
    return mCalendar;
}

void AkonadiPimCalendarCalendar::setName(const QString &name)
{
    mCalendar->setName(name);
}

void AkonadiPimCalendarCalendar::setColor(const QString &color)
{
    mCalendar->setColor(color);
}

void AkonadiPimCalendarCalendar::slotGetEvents(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QStringList> reply = *call;
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load events for calendar: " << mId;
        return;
    }
    KCalendarCore::ICalFormat formatter;
    for (const auto &event : reply.value()) {
        auto parsedEvent = formatter.fromString(event);
        if (!parsedEvent) {
            qCWarning(AKONADIPIMCALENDAR_LOG) << "Get initial events : Failed to parse event: " << event;
            continue;
        }
        mCalendar->addIncidence(parsedEvent);
    }
    call->deleteLater();
}

void AkonadiPimCalendarCalendar::slotEventAdded(const QString &event)
{
    KCalendarCore::ICalFormat formatter;
    auto parsedEvent = formatter.fromString(event);
    if (!parsedEvent) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Event Added : Failed to parse event: " << event;
        return;
    }
    if (mCalendar->event(parsedEvent->uid(), parsedEvent->hasRecurrenceId() ? parsedEvent->recurrenceId() : QDateTime())) {
        return;
    }
    mCalendar->addIncidence(parsedEvent);
}

void AkonadiPimCalendarCalendar::slotEventChanged(const QString &event)
{
    KCalendarCore::ICalFormat formatter;
    auto parsedEvent = formatter.fromString(event);
    if (!parsedEvent) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Event Changed : Failed to parse event: " << event;
        return;
    }
    if (auto const existingEvent = mCalendar->event(parsedEvent->uid(), parsedEvent->hasRecurrenceId() ? parsedEvent->recurrenceId() : QDateTime())) {
        static_cast<KCalendarCore::IncidenceBase &>(*existingEvent) = *parsedEvent;
    } else {
        mCalendar->addIncidence(parsedEvent);
    }
}

void AkonadiPimCalendarCalendar::slotEventDeleted(const QString &event)
{
    KCalendarCore::ICalFormat formatter;
    auto parsedEvent = formatter.fromString(event);
    if (!parsedEvent) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Event Deleted : Failed to parse event: " << event;
        return;
    }
    if (auto const existingEvent = mCalendar->event(parsedEvent->uid(), parsedEvent->hasRecurrenceId() ? parsedEvent->recurrenceId() : QDateTime())) {
        mCalendar->deleteEvent(existingEvent);
    }
}
