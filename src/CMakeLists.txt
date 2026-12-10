add_library(KF6CalendarCore)
add_library(KF6::CalendarCore ALIAS KF6CalendarCore)

qt_extract_metatypes(KF6CalendarCore)

set_target_properties(
    KF6CalendarCore
    PROPERTIES
        VERSION
            ${KCALENDARCORE_VERSION}
        SOVERSION
            ${KCALENDARCORE_SOVERSION}
        EXPORT_NAME
            CalendarCore
)

target_sources(
    KF6CalendarCore
    PRIVATE
        alarm.cpp
        alarm.h
        attachment.cpp
        attachment.h
        attendee.cpp
        attendee.h
        calendar.cpp
        calendar.h
        calendar_p.h
        calendarlistmodel.cpp
        calendarplugin.cpp
        calendarplugin.h
        calendarpluginloader.cpp
        calendarpluginloader.h
        calfilter.cpp
        calfilter.h
        calformat.cpp
        calformat.h
        calstorage.cpp
        calstorage.h
        compat.cpp
        compat_p.h
        conference.cpp
        conference.h
        customproperties.cpp
        customproperties.h
        duration.cpp
        duration.h
        event.cpp
        event.h
        exceptions.cpp
        exceptions.h
        filestorage.cpp
        filestorage.h
        freebusycache.cpp
        freebusycache.h
        freebusy.cpp
        freebusy.h
        freebusyperiod.cpp
        freebusyperiod.h
        icalformat.cpp
        icalformat.h
        icalformat_p.cpp
        icalformat_p.h
        icaltimezones.cpp
        icaltimezones_p.h
        incidencebase.cpp
        incidencebase.h
        incidencebase_p.h
        incidence.cpp
        incidence.h
        incidence_p.h
        journal.cpp
        journal.h
        memorycalendar.cpp
        memorycalendar.h
        mimedata.cpp
        occurrenceiterator.cpp
        occurrenceiterator.h
        period.cpp
        period.h
        person.cpp
        person.h
        person_p.h
        recurrence.cpp
        recurrence.h
        recurrencehelper_p.h
        recurrencerule.cpp
        recurrencerule.h
        schedulemessage.cpp
        schedulemessage.h
        sorting.cpp
        sorting.h
        todo.cpp
        todo.h
        utils.cpp
        utils_p.h
        vcalformat.cpp
        vcalformat.h
        visitor.cpp
        visitor.h
        xcalformat.cpp
        xcalformat.h
)

if(ANDROID)
    add_subdirectory(android)
    target_sources(
        KF6CalendarCore
        PRIVATE
            android/androidcalendar.cpp
            android/androidcalendarplugin.cpp
            android/androidicalconverter.cpp
            android/integration.cpp
    )
    target_compile_definitions(KF6CalendarCore PRIVATE -DQT_STATICPLUGIN)
endif()

if(UNIX AND NOT ANDROID AND NOT APPLE)
    set(DEFAULT_ENABLE_DBUS_PLUGIN ON)
else()
    set(DEFAULT_ENABLE_DBUS_PLUGIN OFF)
endif()
option(ENABLE_DBUS_PLUGIN "Builds the dbus calendar management plugin" ${DEFAULT_ENABLE_DBUS_PLUGIN})

if(ENABLE_DBUS_PLUGIN)
    ecm_qt_declare_logging_category(akonadipimcalendar_common_SRCS
            HEADER akonadipimcalendar_debug.h
            IDENTIFIER AKONADIPIMCALENDAR_LOG
            CATEGORY_NAME org.kde.pim.akonadipimcalendar
            DESCRIPTION "KCalendarCore plugin for akonadi Calendars management"
            OLD_CATEGORY_NAMES log_akonadipimcalendar
            EXPORT KCALENDARCORE
    )

    target_sources(
        KF6CalendarCore
        PRIVATE
            akonadiPimCalendar/akonadipimcalendarplugin.cpp
            akonadiPimCalendar/akonadipimcalendarprovider.cpp
            akonadiPimCalendar/akonadipimcalendarserver.cpp
            akonadiPimCalendar/akonadipimcalendarcalendar.cpp
            akonadiPimCalendar/akonadipimcalendar_types.h
            akonadiPimCalendar/integration.cpp
            ${akonadipimcalendar_common_SRCS}
    )
    target_link_libraries(KF6CalendarCore PRIVATE Qt6::DBus)
    target_compile_definitions(KF6CalendarCore PRIVATE -DQT_STATICPLUGIN)
endif()

ecm_qt_declare_logging_category(KF6CalendarCore
    HEADER kcalendarcore_debug.h
    IDENTIFIER KCALCORE_LOG
    CATEGORY_NAME kf.calendarcore
    OLD_CATEGORY_NAMES log_kcalcore org.kde.pim.kcalcore
    DESCRIPTION "KCalendarCore"
    EXPORT KCALENDARCORE
)

ecm_generate_export_header(KF6CalendarCore
    BASE_NAME kcalendarcore
    GROUP_BASE_NAME KF
    VERSION ${KF_VERSION}
    USE_VERSION_HEADER
    DEPRECATED_BASE_VERSION 0
    DEPRECATION_VERSIONS 6.30
    EXCLUDE_DEPRECATED_BEFORE_AND_AT ${EXCLUDE_DEPRECATED_BEFORE_AND_AT}
)

ecm_create_qm_loader(KF6CalendarCore kcalendarcore6_qt)

target_include_directories(KF6CalendarCore INTERFACE "$<INSTALL_INTERFACE:${KDE_INSTALL_INCLUDEDIR_KF}/KCalendarCore>")

target_link_libraries(
    KF6CalendarCore
    PUBLIC
        Qt6::Core
        Qt6::Gui
    PRIVATE
        LibIcal
)

install(TARGETS KF6CalendarCore EXPORT KF6CalendarCoreTargets ${KF_INSTALL_TARGETS_DEFAULT_ARGS})

########### Generate Headers ###############
set(kcalendarcore_headers
    Alarm
    Attachment
    Attendee
    CalFilter
    CalFormat
    CalStorage
    Calendar
    CalendarListModel
    CalendarPlugin
    CalendarPluginLoader
    Conference
    CustomProperties
    Duration
    Event
    Exceptions
    FileStorage
    FreeBusy
    FreeBusyCache
    FreeBusyPeriod
    ICalFormat
    Incidence
    IncidenceBase
    Journal
    MemoryCalendar
    MimeData
    OccurrenceIterator
    Period
    Person
    Recurrence
    RecurrenceRule
    ScheduleMessage
    Sorting
    Todo
    VCalFormat
    Visitor
)

ecm_generate_headers(KCalendarCore_CamelCase_HEADERS
  HEADER_NAMES
    ${kcalendarcore_headers}
  PREFIX KCalendarCore
  REQUIRED_HEADERS KCalendarCore_HEADERS
)

if(USE_QML)
    add_subdirectory(qml)
endif()

########### install files ###############

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/kcalendarcore_export.h
        ${KCalendarCore_HEADERS}
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/KCalendarCore/kcalendarcore
    COMPONENT Devel
)

install(
    FILES
        ${KCalendarCore_CamelCase_HEADERS}
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/KCalendarCore/KCalendarCore
    COMPONENT Devel
)

ecm_qt_install_logging_categories(
    EXPORT KCALENDARCORE
    FILE kcalendarcore.categories
    DESTINATION ${KDE_INSTALL_LOGGINGCATEGORIESDIR}
)

ecm_generate_qdoc(KF6CalendarCore kcalendarcore.qdocconf)

ecm_add_installed_library_check(KF6CalendarCore
    PACKAGE_NAME "KF6CalendarCore"
    PACKAGE_TARGET_NAMESPACE "KF6::"
    QT_STRICT_MODE_LEVEL 6.12
)

ecm_installed_library_check_include_strings(KF6CalendarCore
    HEADERS ${KCalendarCore_CamelCase_HEADERS}
    PREFIX KCalendarCore
)

ecm_installed_library_check_version_preprocessor_macros(KF6CalendarCore
    PREFIX KCALENDARCORE
)
