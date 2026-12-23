#pragma once

#include <QString>

// 도서의 대출 상태
enum class BookStatus {
    Available, // 대출 가능
    Borrowed   // 대출 중
};

inline QString statusText(BookStatus status)
{
    return status == BookStatus::Borrowed ? QStringLiteral("대출 중")
                                          : QStringLiteral("대출 가능");
}

// 도서 한 권의 정보
struct Book {
    int id = 0;          // 0이면 아직 저장되지 않은 도서 (저장 시 자동 부여)
    QString title;       // 제목 (필수)
    QString author;      // 저자 (필수)
    QString genre;       // 장르
    int year = 0;        // 출판 연도
    BookStatus status = BookStatus::Available;
    QString borrower;    // 대출자 (대출 중일 때만 필수)
};
