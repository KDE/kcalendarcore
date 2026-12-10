/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARPLUGIN_H
#define KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARPLUGIN_H

#include "akonadipimcalendar_types.h"
#include "akonadipimcalendarprovider.h"

#include <KCalendarCore/CalendarPlugin>
#include <KCalendarCore/MemoryCalendar>

#include <QtDBus/QDBusPendingCallWatcher>

/** Plugin to fetch akonadi calendars via dbus. */
class AkonadiPimCalendarPlugin : public KCalendarCore::CalendarPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.kcalendarcore.CalendarPlugin")

public:
    explicit AkonadiPimCalendarPlugin(QObject *parent = nullptr, const QVariantList &args = {});

    QList<KCalendarCore::Calendar::Ptr> calendars() const override;

private Q_SLOTS:
    void slotServerCreated(const AkonadiPimCalendarItem &item);

    void slotServerDeleted(const QString &itemId);

private:
    void slotGetServers(QDBusPendingCallWatcher *call);

    QMap<QString, std::shared_ptr<AkonadiPimCalendarProvider>> mServers;
};

#endif // KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARPLUGIN_H
