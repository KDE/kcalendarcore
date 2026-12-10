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
class AkonadiPimCalendarProvider : public QObject
{
    Q_OBJECT

public:
    explicit AkonadiPimCalendarProvider(const QString &providerId, const QString &providerPath, QObject *parent = nullptr);

    [[nodiscard]] QList<KCalendarCore::Calendar::Ptr> getCalendars() const;

private:
    void slotGetCalendars(QDBusPendingCallWatcher *call);

private Q_SLOTS:
    void slotCalendarCreated(const AkonadiPimCalendarItem &item);
    void slotCalendarChanged(const AkonadiPimCalendarItem &item);
    void slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId);

private:
    QString mProviderId;
    QString mPath;
    QMap<QString, std::shared_ptr<AkonadiPimCalendarCalendar>> mCalendars;
};

#endif // KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARSERVER_H
