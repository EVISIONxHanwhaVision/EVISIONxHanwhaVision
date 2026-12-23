#include "core/BookStore.h"

namespace {

bool contains(const QString &text, const QString &keyword)
{
    return text.contains(keyword, Qt::CaseInsensitive);
}

} // namespace

QString BookStore::validate(const Book &book)
{
    if (book.title.trimmed().isEmpty())
        return QStringLiteral("제목을 입력해 주세요.");
    if (book.author.trimmed().isEmpty())
        return QStringLiteral("저자를 입력해 주세요.");
    if (book.year < 0 || book.year > 2100)
        return QStringLiteral("출판 연도가 올바르지 않습니다.");
    if (book.status == BookStatus::Borrowed && book.borrower.trimmed().isEmpty())
        return QStringLiteral("대출 중인 도서는 대출자 이름이 필요합니다.");
    return {};
}

// 앞뒤 공백을 정리하고, 대출 가능 상태면 대출자 칸을 비운다.
Book BookStore::normalized(Book book)
{
    book.title = book.title.trimmed();
    book.author = book.author.trimmed();
    book.genre = book.genre.trimmed();
    book.borrower = book.status == BookStatus::Borrowed ? book.borrower.trimmed() : QString();
    return book;
}

int BookStore::indexOf(int id) const
{
    for (int i = 0; i < m_books.size(); ++i) {
        if (m_books[i].id == id)
            return i;
    }
    return -1;
}

int BookStore::add(Book book)
{
    if (!validate(book).isEmpty())
        return 0;
    book = normalized(book);
    book.id = m_nextId++;
    m_books.append(book);
    return book.id;
}

bool BookStore::update(const Book &book)
{
    const int index = indexOf(book.id);
    if (index < 0 || !validate(book).isEmpty())
        return false;
    m_books[index] = normalized(book);
    return true;
}

bool BookStore::remove(int id)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    m_books.removeAt(index);
    return true;
}

std::optional<Book> BookStore::find(int id) const
{
    const int index = indexOf(id);
    if (index < 0)
        return std::nullopt;
    return m_books[index];
}

QList<Book> BookStore::search(const QString &keyword, SearchField field,
                              std::optional<BookStatus> status) const
{
    const QString key = keyword.trimmed();
    QList<Book> result;

    for (const Book &book : m_books) {
        if (status && book.status != *status)
            continue;

        bool matched = key.isEmpty();
        if (!matched) {
            switch (field) {
            case SearchField::Title:
                matched = contains(book.title, key);
                break;
            case SearchField::Author:
                matched = contains(book.author, key);
                break;
            case SearchField::Genre:
                matched = contains(book.genre, key);
                break;
            case SearchField::Borrower:
                matched = contains(book.borrower, key);
                break;
            case SearchField::All:
                matched = contains(book.title, key) || contains(book.author, key)
                          || contains(book.genre, key) || contains(book.borrower, key);
                break;
            }
        }

        if (matched)
            result.append(book);
    }
    return result;
}
