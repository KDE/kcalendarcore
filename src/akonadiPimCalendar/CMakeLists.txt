ecm_qt_declare_logging_category(akonadipimcalendar_common_SRCS HEADER akonadipimcalendar_debug.h IDENTIFIER AKONADIPIMCALENDAR_LOG CATEGORY_NAME org.kde.pim.akonadipimcalendar
        DESCRIPTION "KCalendarCore plugin for akonadi Calendars management"
        OLD_CATEGORY_NAMES log_akonadipimcalendar
        EXPORT KCALENDARCORE
)

add_library(
    akonadipimcalendarplugin
    MODULE
    akonadipimcalendarplugin.cpp
    akonadipimcalendarplugin.h
    akonadipimcalendarprovider.cpp
    akonadipimcalendarprovider.h
    akonadipimcalendarcalendar.cpp
    akonadipimcalendarcalendar.h
    akonadipimcalendar_types.h
    ${akonadipimcalendar_common_SRCS}
)

target_include_directories(
    akonadipimcalendarplugin
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CMAKE_CURRENT_BINARY_DIR}/..
)

target_link_libraries(
    akonadipimcalendarplugin
    PRIVATE
        KF6::CalendarCore
        Qt6::DBus
)

install(TARGETS akonadipimcalendarplugin DESTINATION ${KDE_INSTALL_PLUGINDIR}/kf6/org.kde.kcalendarcore.calendars)
