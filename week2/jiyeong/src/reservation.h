#pragma once

#include <QDate>
#include <QList>
#include <QString>

// 대여할 수 있는 공간
struct Space
{
    QString name;
    int pricePerHour;   // 시간당 요금(원)
    int capacity;       // 최대 인원
};

// 예약 한 건. 시간은 0시부터 몇 분 지났는지로 저장한다. (예: 09:30 -> 570, 24:00 -> 1440)
struct Reservation
{
    int id = 0;
    QString space;
    QString customer;
    QString phone;
    QDate date;
    int startMinute = 0;
    int endMinute = 0;
    int people = 1;
};
