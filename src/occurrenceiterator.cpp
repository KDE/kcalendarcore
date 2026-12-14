/*
  This file is part of the kcalcore library.

  SPDX-FileCopyrightText: 2013 Christian Mollekopf <mollekopf@kolabsys.com>

  SPDX-License-Identifier: LGPL-2.0-or-later
*/
/**
  @file
  This file is part of the API for handling calendar data and
  defines the OccurrenceIterator class.

  @brief
  This class provides an iterator to iterate over all occurrences of incidences.

  @author Christian Mollekopf \<mollekopf@kolabsys.com\>
 */

#include "occurrenceiterator.h"
#include "calendar.h"
#include "calfilter.h"

#include <QDate>

using namespace KCalendarCore;

/**
  Private class that helps to provide binary compatibility between releases.
  @internal
*/
//@cond PRIVATE
class Q_DECL_HIDDEN KCalendarCore::OccurrenceIterator::Private
{
public:
    Private(OccurrenceIterator *qq)
        : q(qq)
        , occurrenceIt(occurrenceList)
    {
    }

    OccurrenceIterator *q;
    QDateTime start;
    QDateTime end;

    struct Occurrence {
        Occurrence()
        {
        }

        Occurrence(const Incidence::Ptr &i, const QDateTime &recurrenceId, const QDateTime &startDate, const QDateTime &endDate)
            : incidence(i)
            , recurrenceId(recurrenceId)
            , startDate(startDate)
            , endDate(endDate)
        {
        }

        Incidence::Ptr incidence;
        QDateTime recurrenceId;
        QDateTime startDate;
        QDateTime endDate;
    };
    QList<Occurrence> occurrenceList;
    QListIterator<Occurrence> occurrenceIt;
    Occurrence current;

    /*
     * KCalendarCore::CalFilter can't handle individual occurrences.
     * When filtering completed to-dos, the CalFilter doesn't hide
     * them if it's a recurring to-do.
     */
    bool occurrenceIsHidden(const Calendar &calendar, const Incidence::Ptr &inc, const QDateTime &occurrenceDate)
    {
        if ((inc->type() == Incidence::TypeTodo) && calendar.filter() && (calendar.filter()->criteria() & KCalendarCore::CalFilter::HideCompletedTodos)) {
            if (inc->recurs()) {
                const Todo::Ptr todo = inc.staticCast<Todo>();
                if (todo && (occurrenceDate < todo->dtDue())) {
                    return true;
                }
            } else if (inc->hasRecurrenceId()) {
                const Todo::Ptr mainTodo = calendar.todo(inc->uid());
                if (mainTodo && mainTodo->isCompleted()) {
                    return true;
                }
            }
        }
        return false;
    }

    QDateTime occurrenceEnd(const Incidence::Ptr &inc, const QDateTime &start)
    {
        if (inc->hasDuration()) {
            return inc->duration().end(start);
        } else {
            const QDateTime end = inc->dateTime(Incidence::RoleEnd);
            if (end.isValid()) {
                const Duration elapsed(inc->dtStart(), end, Duration::Seconds);
                return elapsed.end(start);
            }
        }
        return QDateTime();
    }

    void addOccurrenceToResult(const Calendar &calendar, const Incidence::Ptr &incidence, const QDateTime &recurrenceId, const QDateTime &occurrenceStartDate)
    {
        // Note: If incidence->recurrenceId() is null, it's the main event without an exception occurrence at recurrenceId
        if (!occurrenceIsHidden(calendar, incidence, occurrenceStartDate)) {
            const auto period = incidence->recurrence()->rDateTimePeriod(occurrenceStartDate);
            if (period.isValid()) {
                occurrenceList << Private::Occurrence(incidence, recurrenceId, occurrenceStartDate, period.end());
            } else {
                occurrenceList << Private::Occurrence(incidence, recurrenceId, occurrenceStartDate, occurrenceEnd(incidence, occurrenceStartDate));
            }
        }
    }

    [[nodiscard]] bool isVisibleInTimeRange(const QDateTime &dtStart, const QDateTime &dtEnd) const
    {
        const auto refStart = start.toTimeZone(dtStart.timeZone());
        const auto refEnd = end.toTimeZone(dtStart.timeZone());
        return dtStart < refStart ? refStart <= dtEnd : dtStart <= refEnd;
    }

    void setupIterator(const Calendar &calendar, const Incidence::List &incidences)
    {
        for (const Incidence::Ptr &inc : std::as_const(incidences)) {
            // We only handle exceptions using the main item
            if (inc->hasRecurrenceId()) {
                continue;
            }

            // If not recurring, add event immediately
            if (!inc->recurs()) {
                occurrenceList << Private::Occurrence(inc, {}, inc->dtStart(), inc->dateTime(Incidence::RoleEnd));
                continue;
            }

            // Get a exception access structure
            QHash<QDateTime, Incidence::Ptr> recurrenceIds;
            const auto incidenceRecStart = inc->dateTime(Incidence::RoleRecurrenceStart);
            if (incidenceRecStart.isValid()) {
                // Calendar::instances might have performance issues if the underlying implementation needs to search for exceptions instead of caching them
                const auto exceptionsList = calendar.instances(inc);
                for (const Incidence::Ptr &exception : exceptionsList) {
                    recurrenceIds.insert(exception->recurrenceId().toTimeZone(incidenceRecStart.timeZone()), exception);
                }
            }

            // Get all occurrences of the recurring event
            const auto occurrences = inc->recurrence()->timesInInterval(start, end);
            auto thisAndFutureIncidence = Incidence::Ptr();
            qint64 thisAndFutureOffset(0);

            for (const auto &recurrenceId : std::as_const(occurrences)) {
                // Note: we "take" the recurrenceId to have a list of remaining exceptions
                if (const auto exceptionIncidence = recurrenceIds.take(recurrenceId)) {
                    const auto exceptionDtStart = exceptionIncidence->dtStart();
                    const auto exceptionDtEnd = exceptionIncidence->endDateForStart(exceptionDtStart);
                    if (isVisibleInTimeRange(exceptionDtStart, exceptionDtEnd)) {
                        addOccurrenceToResult(calendar, exceptionIncidence, recurrenceId, exceptionIncidence->dtStart());
                    }

                    if (exceptionIncidence->thisAndFuture()) {
                        thisAndFutureIncidence = exceptionIncidence;
                        thisAndFutureOffset = exceptionIncidence->recurrenceId().secsTo(exceptionIncidence->dtStart());
                    }
                } else {
                    if (thisAndFutureIncidence) {
                        const auto dtStart = recurrenceId.addSecs(thisAndFutureOffset);
                        const auto dtEnd = thisAndFutureIncidence->endDateForStart(dtStart);
                        if (isVisibleInTimeRange(dtStart, dtEnd)) {
                            addOccurrenceToResult(calendar, thisAndFutureIncidence, recurrenceId, dtStart);
                        }
                    } else {
                        addOccurrenceToResult(calendar, inc, recurrenceId, recurrenceId);
                    }
                }
            }

            // Add exceptions that changed date so far the original occurrence isn't in the view
            for (const auto &exceptionIncidence : std::as_const(recurrenceIds)) {
                const auto dtStart = exceptionIncidence->dtStart();
                const auto dtEnd = exceptionIncidence->endDateForStart(dtStart);
                if (isVisibleInTimeRange(dtStart, dtEnd)) {
                    addOccurrenceToResult(calendar, exceptionIncidence, exceptionIncidence->recurrenceId(), dtStart);
                }
            }
        }

        occurrenceIt = QListIterator<Private::Occurrence>(occurrenceList);
    }
};
//@endcond

/**
 * Right now there is little point in the iterator, but:
 * With an iterator it should be possible to solve this more memory efficiently
 * and with immediate results at the beginning of the selected timeframe.
 * Either all events are iterated simoulatneously, resulting in occurrences
 * of all events in parallel in the correct time-order, or incidence after
 * incidence, which would be even more efficient.
 *
 * By making this class a friend of calendar, we could also use the internally
 * available data structures.
 */
OccurrenceIterator::OccurrenceIterator(const Calendar &calendar, const QDateTime &start, const QDateTime &end)
    : d(new KCalendarCore::OccurrenceIterator::Private(this))
{
    d->start = start;
    d->end = end;

    Event::List events = calendar.rawEvents(start.date(), end.date(), start.timeZone());
    if (calendar.filter()) {
        calendar.filter()->apply(&events);
    }

    Todo::List todos = calendar.rawTodos(start.date(), end.date(), start.timeZone());
    if (calendar.filter()) {
        calendar.filter()->apply(&todos);
    }

    Journal::List journals;
    const Journal::List allJournals = calendar.rawJournals();
    for (const KCalendarCore::Journal::Ptr &journal : allJournals) {
        const QDate journalStart = journal->dtStart().toTimeZone(start.timeZone()).date();
        if (journal->dtStart().isValid() && journalStart >= start.date() && journalStart <= end.date()) {
            journals << journal;
        }
    }

    if (calendar.filter()) {
        calendar.filter()->apply(&journals);
    }

    const Incidence::List incidences = KCalendarCore::Calendar::mergeIncidenceList(events, todos, journals);
    d->setupIterator(calendar, incidences);
}

OccurrenceIterator::OccurrenceIterator(const Calendar &calendar, const Incidence::Ptr &incidence, const QDateTime &start, const QDateTime &end)
    : d(new KCalendarCore::OccurrenceIterator::Private(this))
{
    Q_ASSERT(incidence);
    d->start = start;
    d->end = end;
    d->setupIterator(calendar, Incidence::List() << incidence);
}

OccurrenceIterator::~OccurrenceIterator()
{
}

bool OccurrenceIterator::hasNext() const
{
    return d->occurrenceIt.hasNext();
}

void OccurrenceIterator::next()
{
    d->current = d->occurrenceIt.next();
}

Incidence::Ptr OccurrenceIterator::incidence() const
{
    return d->current.incidence;
}

QDateTime OccurrenceIterator::occurrenceStartDate() const
{
    return d->current.startDate;
}

QDateTime OccurrenceIterator::occurrenceEndDate() const
{
    return d->current.endDate;
}

QDateTime OccurrenceIterator::recurrenceId() const
{
    return d->current.recurrenceId;
}
