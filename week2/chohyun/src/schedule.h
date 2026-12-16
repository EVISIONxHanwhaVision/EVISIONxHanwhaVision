#pragma once
#include <QDateTime>
#include <QString>

struct Schedule {
    int id = 0;
    QString title;
    QDateTime start;
    QString memo;
};
