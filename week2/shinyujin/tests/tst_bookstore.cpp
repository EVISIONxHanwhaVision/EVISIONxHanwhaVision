#include "core/BookStore.h"

#include <QtTest>

namespace {

Book makeBook(const QString &title, const QString &author, const QString &genre = QStringLiteral("소설"))
{
    Book book;
    book.title = title;
    book.author = author;
    book.genre = genre;
    book.year = 2020;
    return book;
}

} // namespace

class TestBookStore : public QObject
{
    Q_OBJECT

private slots:
    void addAssignsIncreasingIds()
    {
        BookStore store;
        QCOMPARE(store.add(makeBook(QStringLiteral("A"), QStringLiteral("가"))), 1);
        QCOMPARE(store.add(makeBook(QStringLiteral("B"), QStringLiteral("나"))), 2);
        QCOMPARE(store.count(), 2);
    }

    void addRejectsInvalidInput()
    {
        BookStore store;
        QCOMPARE(store.add(makeBook(QStringLiteral("   "), QStringLiteral("저자"))), 0);
        QCOMPARE(store.add(makeBook(QStringLiteral("제목"), QString())), 0);

        Book borrowed = makeBook(QStringLiteral("제목"), QStringLiteral("저자"));
        borrowed.status = BookStatus::Borrowed; // 대출자 없음
        QCOMPARE(store.add(borrowed), 0);
        QCOMPARE(store.count(), 0);
    }

    void addTrimsAndClearsBorrowerWhenAvailable()
    {
        BookStore store;
        Book book = makeBook(QStringLiteral("  코스모스 "), QStringLiteral(" 칼 세이건"));
        book.borrower = QStringLiteral("남은 값");
        const int id = store.add(book);
        const auto saved = store.find(id);
        QVERIFY(saved.has_value());
        QCOMPARE(saved->title, QStringLiteral("코스모스"));
        QCOMPARE(saved->author, QStringLiteral("칼 세이건"));
        QVERIFY(saved->borrower.isEmpty());
    }

    void updateChangesExistingBook()
    {
        BookStore store;
        const int id = store.add(makeBook(QStringLiteral("A"), QStringLiteral("가")));
        Book changed = *store.find(id);
        changed.status = BookStatus::Borrowed;
        changed.borrower = QStringLiteral("홍길동");
        QVERIFY(store.update(changed));
        QCOMPARE(store.find(id)->borrower, QStringLiteral("홍길동"));

        changed.id = 999;
        QVERIFY(!store.update(changed));
    }

    void removeDeletesOnlyThatBook()
    {
        BookStore store;
        const int a = store.add(makeBook(QStringLiteral("A"), QStringLiteral("가")));
        const int b = store.add(makeBook(QStringLiteral("B"), QStringLiteral("나")));
        QVERIFY(store.remove(a));
        QVERIFY(!store.remove(a));
        QVERIFY(!store.find(a));
        QVERIFY(store.find(b));
    }

    void searchByFieldAndStatus()
    {
        BookStore store;
        store.add(makeBook(QStringLiteral("Effective C++"), QStringLiteral("Scott Meyers"), QStringLiteral("IT")));
        store.add(makeBook(QStringLiteral("코스모스"), QStringLiteral("칼 세이건"), QStringLiteral("과학")));
        Book borrowed = makeBook(QStringLiteral("C++ Primer"), QStringLiteral("Lippman"), QStringLiteral("IT"));
        borrowed.status = BookStatus::Borrowed;
        borrowed.borrower = QStringLiteral("김철수");
        store.add(borrowed);

        QCOMPARE(store.search(QString()).size(), 3);
        QCOMPARE(store.search(QStringLiteral("c++"), SearchField::Title).size(), 2); // 대소문자 무시
        QCOMPARE(store.search(QStringLiteral("세이건"), SearchField::Author).size(), 1);
        QCOMPARE(store.search(QStringLiteral("세이건"), SearchField::Title).size(), 0);
        QCOMPARE(store.search(QStringLiteral("철수"), SearchField::All).size(), 1);
        QCOMPARE(store.search(QStringLiteral("IT"), SearchField::Genre, BookStatus::Available).size(), 1);
        QCOMPARE(store.search(QString(), SearchField::All, BookStatus::Borrowed).size(), 1);
    }
};

QTEST_GUILESS_MAIN(TestBookStore)
#include "tst_bookstore.moc"
