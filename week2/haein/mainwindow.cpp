
#include "mainwindow.h"
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Contact Manager");
    resize(650, 500);

    // 메인 화면 구성
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *layout = new QVBoxLayout(central);

    QLabel *title = new QLabel("Contact Manager");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 26px; font-weight: bold;"
        "padding: 15px; color: #334155;"
        );

    layout->addWidget(title);

    // 이름과 전화번호 입력창
    nameInput = new QLineEdit;
    phoneInput = new QLineEdit;

    nameInput->setPlaceholderText("이름을 입력하세요");
    phoneInput->setPlaceholderText("010-1234-5678");

    layout->addWidget(new QLabel("이름"));
    layout->addWidget(nameInput);
    layout->addWidget(new QLabel("전화번호"));
    layout->addWidget(phoneInput);

    // 등록, 수정, 삭제 버튼
    QPushButton *addButton = new QPushButton("등록");
    QPushButton *editButton = new QPushButton("수정");
    QPushButton *deleteButton = new QPushButton("삭제");

    QHBoxLayout *buttonLayout = new QHBoxLayout;

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(editButton);
    buttonLayout->addWidget(deleteButton);

    layout->addLayout(buttonLayout);

    // 검색창과 검색 버튼
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("이름 또는 전화번호 검색");

    QPushButton *searchButton = new QPushButton("검색");
    QPushButton *allButton = new QPushButton("전체 조회");

    QHBoxLayout *searchLayout = new QHBoxLayout;

    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchButton);
    searchLayout->addWidget(allButton);

    layout->addLayout(searchLayout);

    // 연락처 목록 테이블
    table = new QTableWidget(0, 2);

    table->setHorizontalHeaderLabels({"이름", "전화번호"});
    table->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
        );

    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);

    layout->addWidget(table);

    // 버튼과 함수 연결
    connect(addButton, &QPushButton::clicked,
            this, &MainWindow::addContact);

    connect(editButton, &QPushButton::clicked,
            this, &MainWindow::editContact);

    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteContact);

    connect(searchButton, &QPushButton::clicked,
            this, &MainWindow::searchContact);

    connect(allButton, &QPushButton::clicked,
            this, &MainWindow::showAll);

    connect(table, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::selectContact);

    // 화면 디자인
    central->setStyleSheet(
        "QWidget { background-color: #f1f5f9; color: #1e293b; }"
        "QLineEdit { background: white; padding: 8px;"
        "border: 1px solid #cbd5e1; border-radius: 5px; }"
        "QPushButton { background: #475569; color: white;"
        "padding: 9px; border-radius: 5px; }"
        "QPushButton:hover { background: #64748b; }"
        "QTableWidget { background: white;"
        "alternate-background-color: #f8fafc;"
        "gridline-color: #e2e8f0; }"
        "QHeaderView::section { background: #e2e8f0;"
        "padding: 8px; border: none; }"
        );

    deleteButton->setStyleSheet(
        "background-color: #dc2626; color: white;"
        );
}

// 연락처 등록
void MainWindow::addContact()
{
    QString name = nameInput->text().trimmed();
    QString phone = phoneInput->text().trimmed();

    if (name.isEmpty() || phone.isEmpty())
    {
        QMessageBox::warning(this, "알림",
                             "이름과 전화번호를 입력하세요.");
        return;
    }

    int row = table->rowCount();

    table->insertRow(row);
    table->setItem(row, 0, new QTableWidgetItem(name));
    table->setItem(row, 1, new QTableWidgetItem(phone));

    showAll();

    table->clearSelection();
    nameInput->clear();
    phoneInput->clear();
}

// 연락처 수정
void MainWindow::editContact()
{
    int row = table->currentRow();

    if (row < 0 || table->selectedItems().isEmpty())
    {
        QMessageBox::warning(this, "알림",
                             "수정할 연락처를 선택하세요.");
        return;
    }

    QString name = nameInput->text().trimmed();
    QString phone = phoneInput->text().trimmed();

    if (name.isEmpty() || phone.isEmpty())
    {
        QMessageBox::warning(this, "알림",
                             "이름과 전화번호를 입력하세요.");
        return;
    }

    table->item(row, 0)->setText(name);
    table->item(row, 1)->setText(phone);

    showAll();

    table->clearSelection();
    nameInput->clear();
    phoneInput->clear();
}

// 연락처 삭제
void MainWindow::deleteContact()
{
    int row = table->currentRow();

    if (row < 0 || table->selectedItems().isEmpty())
    {
        QMessageBox::warning(this, "알림",
                             "삭제할 연락처를 선택하세요.");
        return;
    }

    table->removeRow(row);
    table->clearSelection();

    nameInput->clear();
    phoneInput->clear();
}

// 이름 또는 전화번호 검색
void MainWindow::searchContact()
{
    QString keyword = searchInput->text().trimmed();

    table->clearSelection();
    nameInput->clear();
    phoneInput->clear();

    for (int i = 0; i < table->rowCount(); i++)
    {
        QString name = table->item(i, 0)->text();
        QString phone = table->item(i, 1)->text();

        bool found =
            name.contains(keyword, Qt::CaseInsensitive) ||
            phone.contains(keyword, Qt::CaseInsensitive);

        table->setRowHidden(i, !found);
    }
}

// 전체 연락처 조회
void MainWindow::showAll()
{
    searchInput->clear();

    for (int i = 0; i < table->rowCount(); i++)
    {
        table->setRowHidden(i, false);
    }
}

// 선택한 연락처를 입력창에 표시
void MainWindow::selectContact()
{
    int row = table->currentRow();

    if (row >= 0 && !table->selectedItems().isEmpty())
    {
        nameInput->setText(table->item(row, 0)->text());
        phoneInput->setText(table->item(row, 1)->text());
    }
}
