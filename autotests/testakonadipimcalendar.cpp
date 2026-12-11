/*
 * SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 */

#include "testakonadipimcalendar.h"

#include <KCalendarCore/CalendarPluginLoader>
#include <QDBusConnection>
#include <QDBusError>
#include <QTest>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

static const QString service = u"org.pim.dataprovider.Calendar1"_s;
static const QString secondService = u"org.pim.dataprovider.Calendar1_second_instance"_s;
static const QString secondConnectionName = u"testSecondCalendarProvider"_s;
static const QString managementPath = u"/org/pim/dataprovider/Calendar/Management"_s;
static const QString serverPath = u"/org/pim/dataprovider/Calendar/Servers/testServer"_s;
static const QString secondServiceServerPath = u"/org/pim/dataprovider/Calendar/Servers/testServer_second_instance"_s;
static const QString calendarPath = u"/org/pim/dataprovider/Calendar/Servers/testServer/Calendar/firstTestCalendar"_s;
static const QString secondCalendarPath = u"/org/pim/dataprovider/Calendar/Servers/testServer/Calendar/secondTestCalendar"_s;
static const QString secondServiceCalendarPath = u"/org/pim/dataprovider/Calendar/Servers/testServer_second_instance/Calendar/secondServiceCalendar"_s;

static QVariantMap item(const QString &id, const QString &path, const QString &name = QString(), const QString &color = QString())
{
    QVariantMap result = {{u"id"_s, id}, {u"path"_s, path}};
    if (color != QString()) {
        result.insert(u"color"_s, color);
    }
    if (name != QString()) {
        result.insert(u"name"_s, name);
    }
    return result;
}

static QString makeEvent(const QString &uid, const QString &summary)
{
    return u"BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//KCalendarCore test//EN\r\n"
           "BEGIN:VEVENT\r\nUID:%1\r\nDTSTAMP:20260101T120000Z\r\n"
           "DTSTART:20260102T120000Z\r\nSUMMARY:%2\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n"_s.arg(uid, summary);
}

void TestAkonadiPimCalendar::initTestCase()
{
    registerAkonadiPimCalendarTypes();

    auto bus = QDBusConnection::sessionBus();
    QVERIFY2(bus.isConnected(), qPrintable(bus.lastError().message()));

    QVERIFY2(bus.registerService(service), qPrintable(bus.lastError().message()));

    const auto flags = QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals;
    QVERIFY2(bus.registerObject(managementPath, &management, flags), qPrintable(bus.lastError().message()));
    QVERIFY2(bus.registerObject(serverPath, &server, flags), qPrintable(bus.lastError().message()));
    QVERIFY2(bus.registerObject(calendarPath, &calendar, flags), qPrintable(bus.lastError().message()));
    QVERIFY2(bus.registerObject(secondCalendarPath, &secondCalendar, flags), qPrintable(bus.lastError().message()));
}

void TestAkonadiPimCalendar::init()
{
    management.servers.clear();
    server.calendars.clear();
    calendar.events.clear();
    secondCalendar.events.clear();
}

void TestAkonadiPimCalendar::cleanupTestCase()
{
    QDBusConnection::disconnectFromBus(secondConnectionName);
    auto bus = QDBusConnection::sessionBus();
    bus.unregisterObject(secondCalendarPath);
    bus.unregisterObject(calendarPath);
    bus.unregisterObject(serverPath);
    bus.unregisterObject(managementPath);
    QVERIFY2(bus.unregisterService(service), qPrintable(bus.lastError().message()));
}

bool TestAkonadiPimCalendar::registerSecondProvider()
{
    auto bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, secondConnectionName);
    const auto flags = QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals;
    return bus.isConnected() && bus.registerObject(managementPath, &secondManagement, flags)
        && bus.registerObject(secondServiceServerPath, &secondServiceServer, flags)
        && bus.registerObject(secondServiceCalendarPath, &secondServiceCalendar, flags) && bus.registerService(secondService);
}

void TestAkonadiPimCalendar::testLoadPlugin()
{
    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QCOMPARE(QByteArray(plugin->metaObject()->className()), QByteArray("AkonadiPimCalendarPlugin"));
}

void TestAkonadiPimCalendar::testInitialData()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath));
    calendar.events.append(makeEvent(u"testEvent"_s, u"InitialEvent"_s));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    const auto cal = plugin->calendars().first();
    QTRY_VERIFY_WITH_TIMEOUT(cal->event(u"testEvent"_s), 2000);
    QCOMPARE(cal->event(u"testEvent"_s)->summary(), u"InitialEvent"_s);
    QCOMPARE(cal->events().size(), 1);
}

void TestAkonadiPimCalendar::testAddProvider()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath));
    calendar.events.append(makeEvent(u"first"_s, u"First provider"_s));
    secondManagement.servers.append(item(u"server2"_s, secondServiceServerPath));
    secondServiceServer.calendars.append(item(u"calendar2"_s, secondServiceCalendarPath, u"calendar in the second provider"_s));
    secondServiceCalendar.events.append(makeEvent(u"second"_s, u"Second provider"_s));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    QVERIFY(registerSecondProvider());
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 2, 2000);
    auto calendars = plugin->calendars();
    QVERIFY(std::any_of(calendars.cbegin(), calendars.cend(), [](const auto &cal) {
        return cal->name() == u"calendar in the second provider"_s;
    }));
}

void TestAkonadiPimCalendar::testDeleteProvider()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath));
    calendar.events.append(makeEvent(u"first"_s, u"First provider"_s));
    secondManagement.servers.append(item(u"server2"_s, secondServiceServerPath));
    secondServiceServer.calendars.append(item(u"calendar2"_s, secondServiceCalendarPath));
    secondServiceCalendar.events.append(makeEvent(u"second"_s, u"Second provider"_s));
    QVERIFY(registerSecondProvider());

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 2, 2000);
    QDBusConnection secondBus(secondConnectionName);
    QVERIFY2(secondBus.unregisterService(secondService), qPrintable(secondBus.lastError().message()));
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);
}

void TestAkonadiPimCalendar::testAddServer()
{
    server.calendars.append(item(u"calendar1"_s, calendarPath));
    calendar.events.append(makeEvent(u"testEvent"_s, u"InitialEvent"_s));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 0, 2000);

    Q_EMIT management.serverCreated({u"server1"_s, item(u"server1"_s, serverPath)});
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    const auto cal = plugin->calendars().first();
    QTRY_VERIFY_WITH_TIMEOUT(cal->event(u"testEvent"_s), 2000);
    QCOMPARE(cal->event(u"testEvent"_s)->summary(), u"InitialEvent"_s);
    QCOMPARE(cal->events().size(), 1);
}

void TestAkonadiPimCalendar::testDeleteServer()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    Q_EMIT management.serverDeleted(u"server1"_s);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 0, 2000);
}

void TestAkonadiPimCalendar::testAddCalendar()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath, u"first calendar"_s, u"first color"_s));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);
    auto firstCalendar = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(firstCalendar->name(), u"first calendar"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(firstCalendar->color(), u"first color"_s, 2000);

    secondCalendar.events.append(makeEvent(u"eventSecondCalendar"_s, u"Event of the second calendar"_s));
    Q_EMIT server.calendarCreated({u"calendar2"_s, item(u"calendar2"_s, secondCalendarPath, u"second calendar"_s, u"second color"_s)});
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 2, 2000);

    auto addedCalendar = plugin->calendars().last();
    QTRY_COMPARE_WITH_TIMEOUT(addedCalendar->name(), u"second calendar"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(addedCalendar->color(), u"second color"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(addedCalendar->events().size(), 1, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(addedCalendar->events().first()->summary(), u"Event of the second calendar"_s, 2000);
}

void TestAkonadiPimCalendar::testUpdateCalendar()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath, u"initial calendar name"_s, u"initial calendar color"_s));
    calendar.events.append(makeEvent(u"testEvent"_s, u"InitialEvent"_s));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    auto initialCalendar = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(initialCalendar->name(), u"initial calendar name"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(initialCalendar->color(), u"initial calendar color"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(initialCalendar->events().size(), 1, 2000);

    Q_EMIT server.calendarChanged({u"calendar1"_s, item(u"calendar1"_s, calendarPath, u"second calendar name"_s, u"second calendar color"_s)});
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    auto updatedCalendar = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(updatedCalendar->name(), u"second calendar name"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(updatedCalendar->color(), u"second calendar color"_s, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(updatedCalendar->events().size(), 1, 2000);
}

void TestAkonadiPimCalendar::testDeleteCalendar()
{
    management.servers.append(item(u"server1"_s, serverPath));
    server.calendars.append(item(u"calendar1"_s, calendarPath, u"initial calendar name"_s, u"initial calendar color"_s));

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);

    Q_EMIT server.calendarDeleted(u"server1"_s, u"calendar1"_s);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 0, 2000);
}

void TestAkonadiPimCalendar::testAddEvent()
{
    management.servers = {item(u"server1"_s, serverPath)};
    server.calendars = {item(u"calendar1"_s, calendarPath)};
    calendar.events = {makeEvent(u"first"_s, u"First Event"_s)};

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);
    auto cal = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(cal->events().size(), 1, 2000);

    const auto firstEvent = cal->event(u"first"_s);
    QTRY_VERIFY_WITH_TIMEOUT(firstEvent, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(firstEvent->summary(), u"First Event"_s, 2000);

    Q_EMIT calendar.eventAdded(makeEvent(u"second"_s, u"Added event"_s));

    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);
    cal = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(cal->events().size(), 2, 2000);

    const auto addedEvent = cal->event(u"second"_s);
    QTRY_VERIFY_WITH_TIMEOUT(addedEvent, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(addedEvent->summary(), u"Added event"_s, 2000);
}

void TestAkonadiPimCalendar::testUpdateEvent()
{
    management.servers = {item(u"server1"_s, serverPath)};
    server.calendars = {item(u"calendar1"_s, calendarPath)};
    calendar.events = {makeEvent(u"first"_s, u"First Event"_s)};

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);
    auto cal = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(cal->events().size(), 1, 2000);

    auto event = cal->event(u"first"_s);
    QTRY_VERIFY_WITH_TIMEOUT(event, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(event->summary(), u"First Event"_s, 2000);

    Q_EMIT calendar.eventChanged(makeEvent(u"first"_s, u"Event that has been changed"_s));
    cal = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(cal->events().size(), 1, 2000);

    event = cal->event(u"first"_s);
    QTRY_VERIFY_WITH_TIMEOUT(event, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(event->summary(), u"Event that has been changed"_s, 2000);
}

void TestAkonadiPimCalendar::testDeleteEvent()
{
    management.servers = {item(u"server1"_s, serverPath)};
    server.calendars = {item(u"calendar1"_s, calendarPath)};
    calendar.events = {makeEvent(u"first"_s, u"First Event"_s)};

    auto plugin = KCalendarCore::CalendarPluginLoader::plugin();
    QVERIFY(plugin);
    QTRY_COMPARE_WITH_TIMEOUT(plugin->calendars().size(), 1, 2000);
    auto cal = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(cal->events().size(), 1, 2000);

    auto event = cal->event(u"first"_s);
    QTRY_VERIFY_WITH_TIMEOUT(event, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(event->summary(), u"First Event"_s, 2000);

    Q_EMIT calendar.eventDeleted(makeEvent(u"first"_s, u"First Event"_s));
    cal = plugin->calendars().first();
    QTRY_COMPARE_WITH_TIMEOUT(cal->events().size(), 0, 2000);
}

QTEST_GUILESS_MAIN(TestAkonadiPimCalendar)
#include "moc_testakonadipimcalendar.cpp"
