#include "mainwindow.h"

#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QString moneyText(int won)
{
    return QLocale(QLocale::Korean).toString(won) + QStringLiteral("원");
}

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("공간 대여 관리"));
    resize(1080, 620);

    auto *central = new QWidget;
    auto *layout = new QHBoxLayout(central);
    layout->addWidget(createForm());
    layout->addWidget(createList(), 1);
    setCentralWidget(central);

    addSampleData();
    clearForm();
    refreshTable();
}

QWidget *MainWindow::createForm()
{
    auto *box = new QGroupBox(QStringLiteral("예약 정보"));
    box->setFixedWidth(310);

    m_space = new QComboBox;
    m_space->setObjectName("space");
    for (const Space &space : ReservationStore::spaces()) {
        m_space->addItem(QStringLiteral("%1 (시간당 %2)").arg(space.name, moneyText(space.pricePerHour)),
                         space.name);
    }

    m_customer = new QLineEdit;
    m_customer->setObjectName("customer");
    m_customer->setMaxLength(30);
    m_phone = new QLineEdit;
    m_phone->setObjectName("phone");
    m_phone->setMaxLength(13);
    m_phone->setPlaceholderText(QStringLiteral("010-1234-5678"));

    m_date = new QDateEdit;
    m_date->setObjectName("date");
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));

    // 30분 단위로 선택
    m_start = new QComboBox;
    m_start->setObjectName("start");
    m_end = new QComboBox;
    m_end->setObjectName("end");
    for (int minute = 0; minute < 24 * 60; minute += 30) {
        m_start->addItem(ReservationStore::timeText(minute), minute);
        m_end->addItem(ReservationStore::timeText(minute + 30), minute + 30);
    }

    m_people = new QSpinBox;
    m_people->setObjectName("people");
    m_people->setRange(1, 99);
    m_people->setSuffix(QStringLiteral("명"));

    m_fee = new QLabel;
    m_fee->setObjectName("fee");
    m_fee->setStyleSheet(QStringLiteral("font-weight: bold;"));

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("공간"), m_space);
    form->addRow(QStringLiteral("예약자"), m_customer);
    form->addRow(QStringLiteral("연락처"), m_phone);
    form->addRow(QStringLiteral("날짜"), m_date);
    form->addRow(QStringLiteral("시작"), m_start);
    form->addRow(QStringLiteral("종료"), m_end);
    form->addRow(QStringLiteral("인원"), m_people);
    form->addRow(QStringLiteral("요금"), m_fee);

    m_addButton = new QPushButton(QStringLiteral("추가"));
    m_addButton->setObjectName("addButton");
    m_updateButton = new QPushButton(QStringLiteral("수정"));
    m_updateButton->setObjectName("updateButton");
    m_removeButton = new QPushButton(QStringLiteral("삭제"));
    m_removeButton->setObjectName("removeButton");
    auto *clearButton = new QPushButton(QStringLiteral("새로 입력"));
    clearButton->setObjectName("clearButton");

    auto *buttons = new QGridLayout;
    buttons->addWidget(m_addButton, 0, 0);
    buttons->addWidget(m_updateButton, 0, 1);
    buttons->addWidget(m_removeButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    m_message = new QLabel;
    m_message->setObjectName("message");
    m_message->setWordWrap(true);
    m_message->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_message->setMinimumHeight(60);   // 두세 줄짜리 안내도 잘리지 않게

    auto *layout = new QVBoxLayout(box);
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addWidget(m_message);
    layout->addStretch();

    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::addReservation);
    connect(m_updateButton, &QPushButton::clicked, this, &MainWindow::updateReservation);
    connect(m_removeButton, &QPushButton::clicked, this, &MainWindow::askRemoveReservation);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearForm);
    connect(m_space, &QComboBox::currentIndexChanged, this, &MainWindow::updateFee);
    connect(m_start, &QComboBox::currentIndexChanged, this, &MainWindow::updateFee);
    connect(m_end, &QComboBox::currentIndexChanged, this, &MainWindow::updateFee);
    return box;
}

QWidget *MainWindow::createList()
{
    auto *box = new QGroupBox(QStringLiteral("예약 목록"));

    m_search = new QLineEdit;
    m_search->setObjectName("search");
    m_search->setPlaceholderText(QStringLiteral("예약자 이름 또는 연락처 검색"));
    m_search->setClearButtonEnabled(true);

    m_filter = new QComboBox;
    m_filter->setObjectName("filter");
    m_filter->addItem(QStringLiteral("전체 공간"), QString());
    for (const Space &space : ReservationStore::spaces())
        m_filter->addItem(space.name, space.name);

    auto *searchRow = new QHBoxLayout;
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_filter);

    m_table = new QTableWidget(0, 7);
    m_table->setObjectName("table");
    m_table->setHorizontalHeaderLabels({QStringLiteral("날짜"), QStringLiteral("시간"),
                                        QStringLiteral("공간"), QStringLiteral("예약자"),
                                        QStringLiteral("연락처"), QStringLiteral("인원"),
                                        QStringLiteral("요금")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    m_summary = new QLabel;
    m_summary->setObjectName("summary");
    m_summary->setAlignment(Qt::AlignRight);

    auto *layout = new QVBoxLayout(box);
    layout->addLayout(searchRow);
    layout->addWidget(m_table, 1);
    layout->addWidget(m_summary);

    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::refreshTable);
    connect(m_filter, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTable);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &MainWindow::loadSelected);
    return box;
}

void MainWindow::addSampleData()
{
    const QDate today = QDate::currentDate();
    const auto at = [](int hour, int minute = 0) { return hour * 60 + minute; };

    m_store.add({0, QStringLiteral("회의실"), QStringLiteral("김민수"), QStringLiteral("010-1111-2222"),
                 today, at(10), at(12), 6});
    m_store.add({0, QStringLiteral("스터디룸"), QStringLiteral("이서연"), QStringLiteral("010-3333-4444"),
                 today, at(13), at(15, 30), 4});
    m_store.add({0, QStringLiteral("파티룸"), QStringLiteral("박지훈"), QStringLiteral("010-5555-6666"),
                 today.addDays(1), at(18), at(22), 15});
    m_store.add({0, QStringLiteral("연습실"), QStringLiteral("최유진"), QStringLiteral("010-7777-8888"),
                 today.addDays(2), at(9), at(11), 3});
}

Reservation MainWindow::readForm() const
{
    Reservation r;
    r.id = m_selectedId;
    r.space = m_space->currentData().toString();
    r.customer = m_customer->text().trimmed();
    r.phone = m_phone->text().trimmed();
    r.date = m_date->date();
    r.startMinute = m_start->currentData().toInt();
    r.endMinute = m_end->currentData().toInt();
    r.people = m_people->value();
    return r;
}

void MainWindow::addReservation()
{
    int id = 0;
    const QString error = m_store.add(readForm(), &id);
    if (!error.isEmpty()) {
        showMessage(error, true);
        return;
    }
    showSaved(id, QStringLiteral("예약을 추가했습니다."));
}

void MainWindow::updateReservation()
{
    if (m_selectedId == 0)
        return;
    const int id = m_selectedId;
    const QString error = m_store.update(readForm());
    if (!error.isEmpty()) {
        showMessage(error, true);
        return;
    }
    showSaved(id, QStringLiteral("예약을 수정했습니다."));
}

void MainWindow::askRemoveReservation()
{
    const Reservation *r = m_store.find(m_selectedId);
    if (!r)
        return;

    // 웹(WebAssembly)에서는 exec()로 기다릴 수 없어서 open()과 시그널을 쓴다.
    auto *box = new QMessageBox(QMessageBox::Question, QStringLiteral("예약 삭제"),
                                QStringLiteral("%1 님의 %2 예약을 삭제할까요?").arg(r->customer, r->space),
                                QMessageBox::NoButton, this);
    box->setTextFormat(Qt::PlainText);
    box->setAttribute(Qt::WA_DeleteOnClose);
    QPushButton *yes = box->addButton(QStringLiteral("삭제"), QMessageBox::AcceptRole);
    QPushButton *no = box->addButton(QStringLiteral("취소"), QMessageBox::RejectRole);
    box->setDefaultButton(no);
    box->setEscapeButton(no);

    const int id = r->id;
    connect(yes, &QPushButton::clicked, this, [this, id] {
        m_store.remove(id);
        clearForm();
        refreshTable();
        showMessage(QStringLiteral("예약을 삭제했습니다."));
    });
    box->open();
}

void MainWindow::clearForm()
{
    m_selectedId = 0;
    {
        const QSignalBlocker blocker(m_table);
        m_table->clearSelection();
        m_table->setCurrentItem(nullptr);
    }
    m_space->setCurrentIndex(0);
    m_customer->clear();
    m_phone->clear();
    m_date->setDate(QDate::currentDate());
    m_start->setCurrentIndex(m_start->findData(9 * 60));
    m_end->setCurrentIndex(m_end->findData(10 * 60));
    m_people->setValue(1);
    updateFee();
    updateButtons();
    showMessage(QString());
}

void MainWindow::loadSelected()
{
    const QList<QTableWidgetItem *> items = m_table->selectedItems();
    const Reservation *r = items.isEmpty()
        ? nullptr
        : m_store.find(m_table->item(items.first()->row(), 0)->data(Qt::UserRole).toInt());
    if (!r) {
        m_selectedId = 0;
        updateButtons();
        return;
    }

    m_selectedId = r->id;
    m_space->setCurrentIndex(m_space->findData(r->space));
    m_customer->setText(r->customer);
    m_phone->setText(r->phone);
    m_date->setDate(r->date);
    m_start->setCurrentIndex(m_start->findData(r->startMinute));
    m_end->setCurrentIndex(m_end->findData(r->endMinute));
    m_people->setValue(r->people);
    updateButtons();
    showMessage(QString());
}

void MainWindow::refreshTable()
{
    const QList<Reservation> list =
        m_store.search(m_search->text(), m_filter->currentData().toString());

    int selectedRow = -1;
    int total = 0;
    {
        // 표를 다시 채우는 동안에는 선택 시그널로 입력칸이 바뀌지 않게 막는다.
        const QSignalBlocker blocker(m_table);
        m_table->clearSelection();
        m_table->setRowCount(list.size());
        for (int row = 0; row < list.size(); ++row) {
            const Reservation &r = list[row];
            const int fee = ReservationStore::fee(r);
            total += fee;
            const QStringList texts = {
                r.date.toString(QStringLiteral("yyyy-MM-dd")),
                QStringLiteral("%1~%2").arg(ReservationStore::timeText(r.startMinute),
                                            ReservationStore::timeText(r.endMinute)),
                r.space, r.customer, r.phone,
                QStringLiteral("%1명").arg(r.people),
                moneyText(fee),
            };
            for (int column = 0; column < texts.size(); ++column) {
                auto *item = new QTableWidgetItem(texts[column]);
                item->setTextAlignment(Qt::AlignCenter);
                m_table->setItem(row, column, item);
            }
            m_table->item(row, 0)->setData(Qt::UserRole, r.id);
            if (r.id == m_selectedId)
                selectedRow = row;
        }
        if (selectedRow >= 0)
            m_table->selectRow(selectedRow);
        else
            m_table->setCurrentItem(nullptr);
    }

    // 선택했던 예약이 검색 결과에서 빠지면 안 보이는 예약을 고치지 않도록 선택을 푼다.
    if (m_selectedId != 0 && selectedRow < 0)
        clearForm();

    m_summary->setText(QStringLiteral("%1건 · 요금 합계 %2").arg(list.size()).arg(moneyText(total)));
}

void MainWindow::showSaved(int id, const QString &message)
{
    // 방금 저장한 예약이 검색 조건 때문에 안 보이면 조건을 초기화한다.
    bool visible = false;
    for (const Reservation &r : m_store.search(m_search->text(), m_filter->currentData().toString()))
        visible = visible || r.id == id;
    m_selectedId = id;
    if (!visible) {
        const QSignalBlocker searchBlocker(m_search);
        const QSignalBlocker filterBlocker(m_filter);
        m_search->clear();
        m_filter->setCurrentIndex(0);
    }
    refreshTable();
    updateButtons();
    showMessage(message);
}

void MainWindow::updateFee()
{
    m_fee->setText(moneyText(ReservationStore::fee(readForm())));
}

void MainWindow::updateButtons()
{
    m_updateButton->setEnabled(m_selectedId != 0);
    m_removeButton->setEnabled(m_selectedId != 0);
}

void MainWindow::showMessage(const QString &text, bool isError)
{
    m_message->setStyleSheet(isError ? QStringLiteral("color: #e53935;")
                                     : QStringLiteral("color: #43a047;"));
    m_message->setText(text);
}
