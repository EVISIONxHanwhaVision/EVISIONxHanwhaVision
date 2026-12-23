#pragma once

#include "core/Book.h"

#include <QList>
#include <QString>
#include <optional>

// 검색 대상 필드
enum class SearchField {
    All,      // 제목·저자·장르·대출자 전체
    Title,
    Author,
    Genre,
    Borrower
};

// 도서 목록을 메모리에 보관하고 입력·수정·삭제·검색을 담당하는 클래스.
// UI 코드와 분리되어 있어 단위 테스트로 바로 검사할 수 있다.
class BookStore
{
public:
    // 입력값 검사. 문제가 없으면 빈 문자열, 있으면 오류 메시지를 돌려준다.
    static QString validate(const Book &book);

    // 새 도서 추가. 성공하면 부여된 id(1 이상), 입력값이 잘못되면 0.
    int add(Book book);

    // 같은 id의 도서를 덮어쓴다. 없는 id거나 입력값이 잘못되면 false.
    bool update(const Book &book);

    // id로 삭제. 없는 id면 false.
    bool remove(int id);

    std::optional<Book> find(int id) const;

    // keyword가 field에 포함된(대소문자 무시) 도서 목록.
    // keyword가 비어 있으면 전체. status를 주면 해당 상태만 남긴다.
    QList<Book> search(const QString &keyword,
                       SearchField field = SearchField::All,
                       std::optional<BookStatus> status = std::nullopt) const;

    const QList<Book> &all() const { return m_books; }
    int count() const { return static_cast<int>(m_books.size()); }

private:
    static Book normalized(Book book);
    int indexOf(int id) const;

    QList<Book> m_books;
    int m_nextId = 1;
};
