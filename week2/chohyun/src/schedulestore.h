#pragma once
#include "schedule.h"
#include <QList>

// 화면과 분리된 일정 데이터 저장소 (테스트하기 쉬움)
class ScheduleStore {
public:
    int addSchedule(const QString &title, const QDateTime &start, const QString &memo);
    bool updateSchedule(int id, const QString &title, const QDateTime &start, const QString &memo);
    bool removeSchedule(int id);
    QList<Schedule> search(const QString &keyword, const QDate &date = QDate()) const;
    const QList<Schedule> &all() const { return m_items; }

private:
    QList<Schedule> m_items;
    int m_nextId = 1;
};
