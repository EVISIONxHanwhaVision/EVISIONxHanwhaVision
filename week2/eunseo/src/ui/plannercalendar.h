#pragma once

#include <QCalendarWidget>
#include <QDate>
#include <QMap>
#include <QPainter>

// 달력과 목록에서 같은 색으로 종류를 표시한다.
inline QColor entryColor(bool task, bool darkBackground = false)
{
    if (darkBackground) return QColor(task ? "#85b6ff" : "#61dfac");
    return QColor(task ? "#3476e5" : "#119563");
}

struct DayCounts {
    int tasks = 0;
    int events = 0;
};

class PlannerCalendar : public QCalendarWidget
{
public:
    explicit PlannerCalendar(QWidget *parent = nullptr) : QCalendarWidget(parent)
    {
        setLocale(QLocale(QLocale::Korean));
    }

    void setCounts(const QMap<QDate, DayCounts> &counts)
    {
        totals = counts;
        updateCells();
    }

protected:
    void paintCell(QPainter *p, const QRect &rect, QDate date) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const bool selected = date == selectedDate();
        const bool today = date == QDate::currentDate();
        const bool current = date.month() == monthShown();
        const QRect cell = rect.adjusted(2, 2, -2, -2);
        p->fillRect(rect, Qt::white);
        p->setPen(QColor("#e9ebed"));
        p->drawLine(rect.topLeft(), rect.topRight());
        if (selected || today) {
            p->setPen(QColor("#272a30"));
            p->setBrush(selected ? QColor("#272a30") : QColor("#f3f4f6"));
            p->drawRoundedRect(cell, 8, 8);
        }
        p->setPen(selected ? Qt::white : current ? QColor("#282c31") : QColor("#acb2ba"));
        QFont f = font();
        const bool shortCell = cell.height() < 42;
        f.setPixelSize(shortCell ? 13 : 15);
        f.setBold(selected || today);
        p->setFont(f);
        p->drawText(cell.adjusted(8, shortCell ? 1 : 6, 0, 0), Qt::AlignLeft | Qt::AlignTop,
                    QString::number(date.day()));
        const auto count = totals.value(date);
        f.setBold(false);
        f.setPixelSize(11);
        p->setFont(f);
        const QFontMetrics fm = p->fontMetrics();
        const int lineHeight = fm.height() + 1;
        const bool both = count.tasks && count.events;
        const bool compact = both && cell.height() < 27 + 2 * lineHeight;
        const int width = (cell.width() - 8) / (compact ? 2 : 1);
        const int bottom = cell.bottom() - (shortCell ? 0 : 3) - lineHeight;
        auto drawCount = [&](bool task, int number, int x, int y) {
            if (!number) return;
            p->save();
            p->setPen(Qt::NoPen);
            p->setBrush(entryColor(task, selected));
            p->drawEllipse(QPointF(x + 3.5, y + lineHeight / 2.0), 3.5, 3.5);
            p->restore();
            QString label = QString(task ? "과제 %1건" : "일정 %1건").arg(number);
            if (fm.horizontalAdvance(label) > width - 10)
                label = QString::number(number);
            p->drawText(QRect(x + 10, y, width - 10, lineHeight),
                        Qt::AlignLeft | Qt::AlignVCenter, label);
        };
        const int left = cell.left() + (compact ? 4 : 7);
        drawCount(true, count.tasks, left, bottom - (both && !compact ? lineHeight : 0));
        drawCount(false, count.events, left + (compact ? width : 0), bottom);
        p->restore();
    }

private:
    QMap<QDate, DayCounts> totals;
};
