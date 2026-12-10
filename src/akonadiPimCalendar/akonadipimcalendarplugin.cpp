/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarplugin.h"

#include <QDBusConnectionInterface>

using namespace Qt::Literals::StringLiterals;

static const QString servicePrefix = u"org.pim.dataprovider.Calendar1"_s;

AkonadiPimCalendarPlugin::AkonadiPimCalendarPlugin(QObject *parent, const QVariantList &args)
    : CalendarPlugin(parent, args)

{
    registerAkonadiPimCalendarTypes();
    auto bus = QDBusConnection::sessionBus();

    mWatcher.setConnection(bus);
    mWatcher.addWatchedService(u"org.pim.dataprovider*"_s);
    connect(&mWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &AkonadiPimCalendarPlugin::slotServiceOwnerChanged);

    // detection of existing providers
    auto services = bus.interface()->registeredServiceNames();
    if (services.isValid()) {
        for (auto &service : services.value()) {
            if (service.startsWith(servicePrefix)) {
                mProviders.insert(service, std::make_shared<AkonadiPimCalendarProvider>(service));
            }
        }
    }
}

void AkonadiPimCalendarPlugin::slotServiceOwnerChanged(const QString &service, const QString &oldOwner, const QString &newOwner)
{
    if (!service.startsWith(servicePrefix)) {
        return;
    }
    // service creation
    if (oldOwner.isEmpty() && !newOwner.isEmpty()) {
        mProviders.insert(service, std::make_shared<AkonadiPimCalendarProvider>(service));
    }
    // service deletion
    else if (!oldOwner.isEmpty() && newOwner.isEmpty()) {
        mProviders.remove(service);
    }
    // service modification : we remove and add the service again
    else {
        mProviders.remove(service);
        mProviders.insert(service, std::make_shared<AkonadiPimCalendarProvider>(service));
    }
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarPlugin::calendars() const
{
    QList<KCalendarCore::Calendar::Ptr> calendars;
    for (const auto &provider : mProviders) {
        calendars << provider->calendars();
    }
    return calendars;
}

#include "moc_akonadipimcalendarplugin.cpp"
