#include "schedulestore.h"
#include <algorithm>

int ScheduleStore::addSchedule(const QString &title, const QDateTime &start, const QString &memo)
{
    Schedule s{m_nextId++, title, start, memo};
    m_items.append(s);
    return s.id;
}

bool ScheduleStore::updateSchedule(int id, const QString &title, const QDateTime &start, const QString &memo)
{
    for (Schedule &s : m_items) {
        if (s.id == id) {
            s.title = title;
            s.start = start;
            s.memo = memo;
            return true;
        }
    }
    return false;
}

bool ScheduleStore::removeSchedule(int id)
{
    return m_items.removeIf([id](const Schedule &s) { return s.id == id; }) > 0;
}

QList<Schedule> ScheduleStore::search(const QString &keyword, const QDate &date) const
{
    QList<Schedule> result;
    for (const Schedule &s : m_items) {
        const bool textOk = keyword.isEmpty()
            || s.title.contains(keyword, Qt::CaseInsensitive)
            || s.memo.contains(keyword, Qt::CaseInsensitive);
        const bool dateOk = !date.isValid() || s.start.date() == date;
        if (textOk && dateOk)
            result.append(s);
    }
    std::sort(result.begin(), result.end(),
              [](const Schedule &a, const Schedule &b) { return a.start < b.start; });
    return result;
}
