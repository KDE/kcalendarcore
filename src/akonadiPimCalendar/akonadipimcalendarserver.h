/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARSERVER_H
#define KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARSERVER_H

#include "akonadipimcalendar_types.h"
#include "akonadipimcalendarcalendar.h"
#include <KCalendarCore/Calendar>

#include <QDBusPendingCallWatcher>

/** Fetches and manages akonadi calendar providers via dbus. */
class AkonadiPimCalendarServer : public QObject
{
    Q_OBJECT

public:
    explicit AkonadiPimCalendarServer(const QString &service, const QString &serverId, const QString &serverPath, QObject *parent = nullptr);

    [[nodiscard]] QList<KCalendarCore::Calendar::Ptr> calendars() const;

private:
    void slotGetCalendars(QDBusPendingCallWatcher *call);

private Q_SLOTS:
    void slotCalendarCreated(const AkonadiPimCalendarItem &item);
    void slotCalendarChanged(const AkonadiPimCalendarItem &item);
    void slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId);

private:
    QString mService;
    QString mserverId;
    QString mPath;
    QMap<QString, std::shared_ptr<AkonadiPimCalendarCalendar>> mCalendars;
};

#endif // KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARSERVER_H
