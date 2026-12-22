#pragma once
#include <QPainter>
#include <QWidget>

class Cat : public QWidget
{
public:
    Cat() { setFixedSize(160, 140); }
    void setMood(int m) { mood = m; update(); }  // 0 평온, 1 주의, 2 좌절

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#5a4636"), 3));
        p.setBrush(QColor(mood == 2 ? "#c9ccda" : "#ffd59e"));
        p.drawPolygon(QPolygon({QPoint(30, 65), QPoint(35, 10), QPoint(75, 35)}));   // 귀
        p.drawPolygon(QPolygon({QPoint(130, 65), QPoint(125, 10), QPoint(85, 35)}));
        p.drawEllipse(20, 28, 120, 105);                                             // 얼굴

        if (mood == 2) {
            p.drawLine(48, 70, 68, 76);                    // 감은 눈
            p.drawLine(112, 70, 92, 76);
            p.drawArc(65, 98, 30, 20, 0, 180 * 16);        // 시무룩한 입
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#5ab4f0"));
            p.drawEllipse(52, 80, 10, 28);                 // 눈물
            p.drawEllipse(98, 80, 10, 28);
        } else {
            p.setBrush(QColor("#5a4636"));
            int size = mood == 1 ? 18 : 12;                // 주의하면 눈이 커짐
            p.drawEllipse(QPoint(58, 73), size / 2, size / 2);
            p.drawEllipse(QPoint(102, 73), size / 2, size / 2);
            if (mood == 1) {
                p.drawEllipse(73, 94, 14, 16);             // 놀란 입
            } else {
                p.setBrush(Qt::NoBrush);
                p.drawArc(62, 82, 18, 18, 180 * 16, 180 * 16);
                p.drawArc(80, 82, 18, 18, 180 * 16, 180 * 16);
            }
        }
    }

private:
    int mood = 0;
};