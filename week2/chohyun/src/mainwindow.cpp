#include "mainwindow.h"

#include <QAbstractButton>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QDateTimeEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>

// 참고: 웹(WebAssembly) 빌드에서는 exec()처럼 이벤트 루프를 멈추는 호출이
// 제대로 동작하지 않으므로, 안내는 상태바에 표시하고 삭제 확인창은 open() + 시그널로 띄운다.

namespace {
constexpr int kColId = 0;
constexpr int kColTitle = 1;
constexpr int kColStart = 2;
constexpr int kColMemo = 3;
const char *kDateTimeFormat = "yyyy-MM-dd HH:mm";
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_titleEdit(new QLineEdit)
    , m_startEdit(new QDateTimeEdit(QDateTime::currentDateTime()))
    , m_memoEdit(new QLineEdit)
    , m_searchEdit(new QLineEdit)
    , m_dateFilter(new QCheckBox(tr("선택한 날짜만")))
    , m_calendar(new QCalendarWidget)
    , m_table(new QTableWidget(0, 4))
{
    setWindowTitle(tr("일정관리"));
    m_startEdit->setCalendarPopup(true);
    m_startEdit->setDisplayFormat(kDateTimeFormat);
    m_titleEdit->setPlaceholderText(tr("예) 스터디 회의"));
    m_memoEdit->setPlaceholderText(tr("선택 입력"));
    m_searchEdit->setPlaceholderText(tr("제목/메모 검색"));
    m_searchEdit->setClearButtonEnabled(true);

    m_table->setHorizontalHeaderLabels({tr("ID"), tr("제목"), tr("일시"), tr("메모")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnWidth(kColTitle, 180);
    m_table->setColumnWidth(kColStart, 140);
    m_table->setColumnHidden(kColId, true);

    auto *form = new QFormLayout;
    form->addRow(tr("제목"), m_titleEdit);
    form->addRow(tr("일시"), m_startEdit);
    form->addRow(tr("메모"), m_memoEdit);

    auto *addBtn = new QPushButton(tr("추가"));
    auto *editBtn = new QPushButton(tr("수정"));
    auto *delBtn = new QPushButton(tr("삭제"));
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(addBtn);
    buttons->addWidget(editBtn);
    buttons->addWidget(delBtn);

    auto *searchRow = new QHBoxLayout;
    searchRow->addWidget(m_searchEdit);
    searchRow->addWidget(m_dateFilter);

    auto *left = new QVBoxLayout;
    left->addWidget(m_calendar);
    left->addLayout(form);
    left->addLayout(buttons);

    auto *right = new QVBoxLayout;
    right->addLayout(searchRow);
    right->addWidget(m_table);

    auto *root = new QHBoxLayout;
    root->addLayout(left, 1);
    root->addLayout(right, 2);
    auto *central = new QWidget;
    central->setLayout(root);
    setCentralWidget(central);
    resize(960, 560);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddClicked);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEditClicked);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchChanged);
    connect(m_dateFilter, &QCheckBox::toggled, this, &MainWindow::onSearchChanged);
    connect(m_calendar, &QCalendarWidget::selectionChanged, this, [this] {
        const QTime time = m_startEdit->time();
        m_startEdit->setDateTime(QDateTime(m_calendar->selectedDate(), time));
        onSearchChanged();
    });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &MainWindow::onRowSelected);

    // 처음 열었을 때 빈 화면이 아니도록 예시 일정 몇 개
    const QDate today = QDate::currentDate();
    m_store.addSchedule(tr("Qt 과제 마감"), QDateTime(today.addDays(2), QTime(23, 59)), tr("Actions 통과 확인"));
    m_store.addSchedule(tr("PM 회의"), QDateTime(today, QTime(20, 0)), tr("4주차 일정 논의"));
    m_store.addSchedule(tr("리눅스 스터디"), QDateTime(today.addDays(7), QTime(19, 30)), QString());
    refreshTable();
    statusBar()->showMessage(tr("일정을 선택하면 아래 입력칸에 내용이 채워집니다."));
}

void MainWindow::onAddClicked()
{
    const QString title = m_titleEdit->text().trimmed();
    if (title.isEmpty()) {
        statusBar()->showMessage(tr("제목을 입력하세요."), 3000);
        m_titleEdit->setFocus();
        return;
    }
    m_store.addSchedule(title, m_startEdit->dateTime(), m_memoEdit->text().trimmed());
    m_titleEdit->clear();
    m_memoEdit->clear();
    refreshTable();
    statusBar()->showMessage(tr("일정을 추가했습니다: %1").arg(title), 3000);
}

void MainWindow::onEditClicked()
{
    const int id = selectedId();
    if (id < 0) {
        statusBar()->showMessage(tr("수정할 일정을 목록에서 선택하세요."), 3000);
        return;
    }
    const QString title = m_titleEdit->text().trimmed();
    if (title.isEmpty()) {
        statusBar()->showMessage(tr("제목을 입력하세요."), 3000);
        return;
    }
    m_store.updateSchedule(id, title, m_startEdit->dateTime(), m_memoEdit->text().trimmed());
    refreshTable();
    statusBar()->showMessage(tr("일정을 수정했습니다."), 3000);
}

void MainWindow::onDeleteClicked()
{
    const int id = selectedId();
    if (id < 0) {
        statusBar()->showMessage(tr("삭제할 일정을 목록에서 선택하세요."), 3000);
        return;
    }

    auto *box = new QMessageBox(QMessageBox::Question, tr("삭제"),
                                tr("선택한 일정을 삭제할까요?"),
                                QMessageBox::Yes | QMessageBox::No, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    connect(box, &QMessageBox::buttonClicked, this, [this, box, id](QAbstractButton *button) {
        if (box->standardButton(button) == QMessageBox::Yes) {
            m_store.removeSchedule(id);
            m_titleEdit->clear();
            m_memoEdit->clear();
            refreshTable();
            statusBar()->showMessage(tr("일정을 삭제했습니다."), 3000);
        }
    });
    box->open();
}

void MainWindow::onSearchChanged()
{
    refreshTable();
}

void MainWindow::onRowSelected()
{
    const int row = m_table->currentRow();
    if (row < 0)
        return;
    const QTableWidgetItem *title = m_table->item(row, kColTitle);
    const QTableWidgetItem *start = m_table->item(row, kColStart);
    const QTableWidgetItem *memo = m_table->item(row, kColMemo);
    if (!title || !start || !memo)
        return;
    m_titleEdit->setText(title->text());
    m_startEdit->setDateTime(QDateTime::fromString(start->text(), kDateTimeFormat));
    m_memoEdit->setText(memo->text());
}

int MainWindow::selectedId() const
{
    const int row = m_table->currentRow();
    const QTableWidgetItem *item = row < 0 ? nullptr : m_table->item(row, kColId);
    return item ? item->text().toInt() : -1;
}

void MainWindow::refreshTable()
{
    const QDate date = m_dateFilter->isChecked() ? m_calendar->selectedDate() : QDate();
    const QList<Schedule> rows = m_store.search(m_searchEdit->text().trimmed(), date);

    m_table->blockSignals(true);
    m_table->clearSelection();
    m_table->setRowCount(0);
    for (const Schedule &s : rows) {
        const int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, kColId, new QTableWidgetItem(QString::number(s.id)));
        m_table->setItem(r, kColTitle, new QTableWidgetItem(s.title));
        m_table->setItem(r, kColStart, new QTableWidgetItem(s.start.toString(kDateTimeFormat)));
        m_table->setItem(r, kColMemo, new QTableWidgetItem(s.memo));
    }
    m_table->blockSignals(false);
}
