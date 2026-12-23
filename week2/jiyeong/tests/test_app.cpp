#include <QtTest>

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>

#include "mainwindow.h"

class TestApp : public QObject
{
    Q_OBJECT

    static Reservation sample(int start, int end)
    {
        return {0, QStringLiteral("회의실"), QStringLiteral("홍길동"), QStringLiteral("010-1234-5678"),
                QDate(2027, 1, 5), start, end, 4};
    }

private slots:
    void overlap()
    {
        ReservationStore store;
        int first = 0;
        QVERIFY(store.add(sample(600, 720), &first).isEmpty());
        QVERIFY(!store.add(sample(660, 780)).isEmpty());   // 일부 겹침
        QVERIFY(!store.add(sample(630, 660)).isEmpty());   // 안에 포함
        QVERIFY(!store.add(sample(540, 780)).isEmpty());   // 전체를 덮음
        int next = 0;
        QVERIFY(store.add(sample(720, 780), &next).isEmpty());   // 바로 이어지는 예약

        Reservation other = sample(600, 720);
        other.space = QStringLiteral("파티룸");
        QVERIFY(store.add(other).isEmpty());
        other = sample(600, 720);
        other.date = other.date.addDays(1);
        QVERIFY(store.add(other).isEmpty());

        Reservation edit = *store.find(first);
        edit.people = 5;
        QVERIFY(store.update(edit).isEmpty());             // 자기 자신과는 겹치지 않음
        edit = *store.find(next);
        edit.startMinute = 690;
        QVERIFY(!store.update(edit).isEmpty());
        QCOMPARE(store.find(next)->startMinute, 720);      // 실패하면 그대로
    }

    void validation()
    {
        ReservationStore store;
        Reservation r = sample(600, 600);
        QVERIFY(!store.add(r).isEmpty());
        r = sample(600, 660); r.customer = "  ";
        QVERIFY(!store.add(r).isEmpty());
        r = sample(600, 660); r.phone = "abc";
        QVERIFY(!store.add(r).isEmpty());
        r = sample(600, 660); r.people = 11;
        QVERIFY(!store.add(r).isEmpty());
        QVERIFY(store.search({}, {}).isEmpty());
        QCOMPARE(ReservationStore::fee(sample(600, 690)), 22500);
        QCOMPARE(ReservationStore::timeText(1440), QString("24:00"));
    }

    void gui()
    {
        MainWindow w;
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto *table = w.findChild<QTableWidget *>("table");
        auto *customer = w.findChild<QLineEdit *>("customer");
        auto *phone = w.findChild<QLineEdit *>("phone");
        auto *search = w.findChild<QLineEdit *>("search");
        auto *filter = w.findChild<QComboBox *>("filter");
        auto *message = w.findChild<QLabel *>("message");
        auto click = [&w](const char *name) {
            QTest::mouseClick(w.findChild<QPushButton *>(name), Qt::LeftButton);
        };
        QCOMPARE(table->rowCount(), 4);
        QVERIFY(!w.findChild<QPushButton *>("updateButton")->isEnabled());

        // 입력
        click("addButton");
        QCOMPARE(table->rowCount(), 4);   // 이름이 없으면 추가되지 않음
        customer->setText(QStringLiteral("홍길동"));
        phone->setText("010-9999-0000");
        click("addButton");
        QCOMPARE(table->rowCount(), 5);
        click("addButton");               // 같은 시간에 한 번 더
        QCOMPARE(table->rowCount(), 5);
        QVERIFY(message->text().contains(QStringLiteral("이미 예약된 시간")));
        if (qEnvironmentVariableIsSet("SHOT"))
            w.grab().save(qEnvironmentVariable("SHOT"));

        // 검색
        search->setText("99990000");
        QCOMPARE(table->rowCount(), 1);
        search->setText(QStringLiteral("이서"));
        QCOMPARE(table->rowCount(), 1);
        QVERIFY(customer->text().isEmpty());   // 안 보이는 예약은 선택 해제
        search->clear();
        filter->setCurrentIndex(3);
        QCOMPARE(table->rowCount(), 1);
        filter->setCurrentIndex(0);

        // 수정
        search->setText(QStringLiteral("홍길동"));
        QTest::mouseClick(table->viewport(), Qt::LeftButton, {},
                          table->visualItemRect(table->item(0, 3)).center());
        QCOMPARE(customer->text(), QStringLiteral("홍길동"));
        customer->setText(QStringLiteral("홍길순"));
        click("updateButton");
        QCOMPARE(table->rowCount(), 5);        // 검색 조건에서 벗어나면 전체 목록으로
        QVERIFY(search->text().isEmpty());
        search->setText(QStringLiteral("홍길순"));
        QCOMPARE(table->rowCount(), 1);

        // 삭제: 취소하면 그대로, 삭제를 누르면 제거
        for (int button : {1, 0}) {
            click("removeButton");
            auto *box = w.findChild<QMessageBox *>();
            QVERIFY(box);
            const QString label = button ? QStringLiteral("취소") : QStringLiteral("삭제");
            for (QAbstractButton *b : box->buttons()) {
                if (b->text() == label) {
                    b->click();
                    break;
                }
            }
            QTRY_VERIFY(!w.findChild<QMessageBox *>());
            QCOMPARE(table->rowCount(), button);
        }
        search->clear();
        QCOMPARE(table->rowCount(), 4);
    }
};

QTEST_MAIN(TestApp)
#include "test_app.moc"
