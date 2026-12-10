/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARCALENDAR_H
#define KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARCALENDAR_H

#include "akonadipimcalendar_types.h"
#include "akonadipimcalendarcalendar.h"

#include <KCalendarCore/MemoryCalendar>
#include <QDBusPendingCallWatcher>

class AkonadiPimCalendarCalendar : public QObject
{
    Q_OBJECT

public:
    explicit AkonadiPimCalendarCalendar(const QString &service, const QString &calendarId, const QString &path, QObject *parent = nullptr);

    [[nodiscard]] KCalendarCore::Calendar::Ptr calendar() const;

    void setName(const QString &name);
    void setColor(const QString &color);

private:
    void slotGetEvents(QDBusPendingCallWatcher *call);

private Q_SLOTS:
    void slotEventAdded(const QString &event);
    void slotEventChanged(const QString &event);
    void slotEventDeleted(const QString &event);

private:
    QString mService;
    QString mId;
    QString mPath;
    KCalendarCore::MemoryCalendar::Ptr mCalendar;
};

#endif // KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARCALENDAR_H
