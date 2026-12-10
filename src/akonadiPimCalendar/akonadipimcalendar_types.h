/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include <QCryptographicHash>
#include <QDBusMetaType>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>
#include <QVariant>

Q_DECLARE_METATYPE(QList<QVariantMap>)

struct AkonadiPimCalendarItem {
    QString id;
    QVariantMap data;
};
Q_DECLARE_METATYPE(AkonadiPimCalendarItem)

using AkonadiPimCalendarItemList = QList<AkonadiPimCalendarItem>;
Q_DECLARE_METATYPE(AkonadiPimCalendarItemList)

struct AkonadiPimCalendarEventId {
    QString uid;
    QDateTime recurrenceId;
};

inline QDBusArgument &operator<<(QDBusArgument &argument, const AkonadiPimCalendarItem &entry)
{
    argument.beginStructure();
    argument << entry.id << entry.data;
    argument.endStructure();
    return argument;
}

inline const QDBusArgument &operator>>(const QDBusArgument &argument, AkonadiPimCalendarItem &entry)
{
    argument.beginStructure();
    argument >> entry.id >> entry.data;
    argument.endStructure();
    return argument;
}

inline void registerAkonadiPimCalendarTypes()
{
    qDBusRegisterMetaType<QList<QVariantMap>>();
    qDBusRegisterMetaType<AkonadiPimCalendarItem>();
    qDBusRegisterMetaType<AkonadiPimCalendarItemList>();
}
