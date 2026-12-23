#pragma once

#include "reservation.h"

// 예약 데이터를 보관하고 추가·수정·삭제·검색을 처리하는 클래스 (화면과는 무관)
class ReservationStore
{
public:
    static const QList<Space> &spaces();
    static const Space *findSpace(const QString &name);
    static int fee(const Reservation &r);
    static QString timeText(int minute);

    // 성공하면 빈 문자열, 실패하면 사용자에게 보여줄 이유를 돌려준다.
    QString add(Reservation r, int *newId = nullptr);
    QString update(const Reservation &r);
    bool remove(int id);

    const Reservation *find(int id) const;

    // keyword: 예약자 이름 또는 연락처, space: 비어 있으면 전체 공간
    QList<Reservation> search(const QString &keyword, const QString &space) const;

private:
    QString validate(const Reservation &r) const;

    QList<Reservation> m_items;
    int m_nextId = 1;
};
