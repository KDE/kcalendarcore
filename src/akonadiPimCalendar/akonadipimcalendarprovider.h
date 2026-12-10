//
// Created by ndevillers on 12/15/26.
//

#ifndef KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARPROVIDER_H
#define KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARPROVIDER_H

#include "KCalendarCore/Calendar"
#include "akonadipimcalendar_types.h"
#include "akonadipimcalendarserver.h"

#include <QDBusPendingCallWatcher>
#include <QObject>

class AkonadiPimCalendarProvider : public QObject
{
    Q_OBJECT

public:
    explicit AkonadiPimCalendarProvider(const QString &service, QObject *parent = nullptr);

    QList<KCalendarCore::Calendar::Ptr> calendars() const;

private Q_SLOTS:
    void slotServerCreated(const AkonadiPimCalendarItem &item);

    void slotServerDeleted(const QString &itemId);

private:
    void slotGetServers(QDBusPendingCallWatcher *call);

    QString mService;
    QMap<QString, std::shared_ptr<AkonadiPimCalendarServer>> mServers;
};

#endif // KCALENDARCORE_LATEST_KF6_AKONADIPIMCALENDARPROVIDER_H
