#include "ui/MainWindow.h"

#include <QAbstractButton>
#include <QColor>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

enum Column { ColId, ColTitle, ColAuthor, ColGenre, ColYear, ColStatus, ColBorrower, ColumnCount };

// 숫자 열은 숫자로 넣어야 정렬이 1, 2, 10 순서로 된다.
QTableWidgetItem *numberItem(int value)
{
    auto *item = new QTableWidgetItem;
    item->setData(Qt::DisplayRole, value);
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    loadSampleData();
    refreshTable();
    clearForm();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("도서 관리 프로그램"));
    resize(1000, 600);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    // ---------- 검색 ----------
    auto *searchBox = new QGroupBox(QStringLiteral("검색"), central);
    auto *searchLayout = new QHBoxLayout(searchBox);

    m_searchField = new QComboBox(searchBox);
    m_searchField->addItem(QStringLiteral("전체"), static_cast<int>(SearchField::All));
    m_searchField->addItem(QStringLiteral("제목"), static_cast<int>(SearchField::Title));
    m_searchField->addItem(QStringLiteral("저자"), static_cast<int>(SearchField::Author));
    m_searchField->addItem(QStringLiteral("장르"), static_cast<int>(SearchField::Genre));
    m_searchField->addItem(QStringLiteral("대출자"), static_cast<int>(SearchField::Borrower));

    m_searchEdit = new QLineEdit(searchBox);
    m_searchEdit->setPlaceholderText(QStringLiteral("검색어를 입력하면 바로 찾아요"));
    m_searchEdit->setClearButtonEnabled(true);

    m_statusFilter = new QComboBox(searchBox);
    m_statusFilter->addItem(QStringLiteral("모든 상태"), -1);
    m_statusFilter->addItem(statusText(BookStatus::Available), static_cast<int>(BookStatus::Available));
    m_statusFilter->addItem(statusText(BookStatus::Borrowed), static_cast<int>(BookStatus::Borrowed));

    m_countLabel = new QLabel(searchBox);

    searchLayout->addWidget(m_searchField);
    searchLayout->addWidget(m_searchEdit, 1);
    searchLayout->addWidget(m_statusFilter);
    searchLayout->addWidget(m_countLabel);
    rootLayout->addWidget(searchBox);

    // ---------- 목록 + 입력 폼 ----------
    auto *bodyLayout = new QHBoxLayout;

    m_table = new QTableWidget(0, ColumnCount, central);
    m_table->setHorizontalHeaderLabels({QStringLiteral("ID"), QStringLiteral("제목"),
                                        QStringLiteral("저자"), QStringLiteral("장르"),
                                        QStringLiteral("출판 연도"), QStringLiteral("상태"),
                                        QStringLiteral("대출자")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(ColTitle, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSortIndicator(ColId, Qt::AscendingOrder); // 처음엔 ID 오름차순
    bodyLayout->addWidget(m_table, 3);

    auto *formBox = new QGroupBox(QStringLiteral("도서 정보"), central);
    auto *formBoxLayout = new QVBoxLayout(formBox);
    auto *form = new QFormLayout;

    m_titleEdit = new QLineEdit(formBox);
    m_titleEdit->setPlaceholderText(QStringLiteral("필수"));
    m_authorEdit = new QLineEdit(formBox);
    m_authorEdit->setPlaceholderText(QStringLiteral("필수"));

    m_genreCombo = new QComboBox(formBox);
    m_genreCombo->setEditable(true); // 목록에 없는 장르도 직접 입력 가능
    m_genreCombo->addItems({QStringLiteral("소설"), QStringLiteral("에세이"), QStringLiteral("과학"),
                            QStringLiteral("IT/컴퓨터"), QStringLiteral("역사"),
                            QStringLiteral("자기계발"), QStringLiteral("만화")});

    m_yearSpin = new QSpinBox(formBox);
    m_yearSpin->setRange(0, 2100);
    m_yearSpin->setSpecialValueText(QStringLiteral("미상")); // 0이면 '미상'으로 표시

    m_statusCombo = new QComboBox(formBox);
    m_statusCombo->addItem(statusText(BookStatus::Available), static_cast<int>(BookStatus::Available));
    m_statusCombo->addItem(statusText(BookStatus::Borrowed), static_cast<int>(BookStatus::Borrowed));

    m_borrowerEdit = new QLineEdit(formBox);
    m_borrowerEdit->setPlaceholderText(QStringLiteral("대출 중일 때 입력"));

    form->addRow(QStringLiteral("제목"), m_titleEdit);
    form->addRow(QStringLiteral("저자"), m_authorEdit);
    form->addRow(QStringLiteral("장르"), m_genreCombo);
    form->addRow(QStringLiteral("출판 연도"), m_yearSpin);
    form->addRow(QStringLiteral("상태"), m_statusCombo);
    form->addRow(QStringLiteral("대출자"), m_borrowerEdit);
    formBoxLayout->addLayout(form);

    auto *buttons = new QGridLayout;
    m_addButton = new QPushButton(QStringLiteral("추가"), formBox);
    m_updateButton = new QPushButton(QStringLiteral("수정"), formBox);
    m_deleteButton = new QPushButton(QStringLiteral("삭제"), formBox);
    m_clearButton = new QPushButton(QStringLiteral("새로 입력"), formBox);
    buttons->addWidget(m_addButton, 0, 0);
    buttons->addWidget(m_updateButton, 0, 1);
    buttons->addWidget(m_deleteButton, 1, 0);
    buttons->addWidget(m_clearButton, 1, 1);
    formBoxLayout->addLayout(buttons);
    formBoxLayout->addStretch();

    bodyLayout->addWidget(formBox, 1);
    rootLayout->addLayout(bodyLayout, 1);

    setCentralWidget(central);

    // ---------- 시그널 연결 ----------
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshTable);
    connect(m_searchField, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTable);
    connect(m_statusFilter, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTable);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &MainWindow::onSelectionChanged);
    connect(m_statusCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onStatusChanged);
    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::addBook);
    connect(m_updateButton, &QPushButton::clicked, this, &MainWindow::updateBook);
    connect(m_deleteButton, &QPushButton::clicked, this, &MainWindow::deleteBook);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::clearForm);
}

void MainWindow::loadSampleData()
{
    auto sample = [this](const QString &title, const QString &author, const QString &genre,
                         int year, BookStatus status = BookStatus::Available,
                         const QString &borrower = {}) {
        Book book;
        book.title = title;
        book.author = author;
        book.genre = genre;
        book.year = year;
        book.status = status;
        book.borrower = borrower;
        m_store.add(book);
    };

    sample(QStringLiteral("이펙티브 모던 C++"), QStringLiteral("스콧 마이어스"), QStringLiteral("IT/컴퓨터"), 2015);
    sample(QStringLiteral("C++ Primer"), QStringLiteral("Stanley Lippman"), QStringLiteral("IT/컴퓨터"), 2012,
           BookStatus::Borrowed, QStringLiteral("김철수"));
    sample(QStringLiteral("해커의 언어, 치명적 파이썬"), QStringLiteral("TJ 오코너"), QStringLiteral("IT/컴퓨터"), 2013);
    sample(QStringLiteral("코스모스"), QStringLiteral("칼 세이건"), QStringLiteral("과학"), 1980);
    sample(QStringLiteral("이기적 유전자"), QStringLiteral("리처드 도킨스"), QStringLiteral("과학"), 1976,
           BookStatus::Borrowed, QStringLiteral("이영희"));
    sample(QStringLiteral("소년이 온다"), QStringLiteral("한강"), QStringLiteral("소설"), 2014);
    sample(QStringLiteral("총, 균, 쇠"), QStringLiteral("재레드 다이아몬드"), QStringLiteral("역사"), 1997);
}

void MainWindow::refreshTable()
{
    const int keepId = selectedId();

    const auto field = static_cast<SearchField>(m_searchField->currentData().toInt());
    std::optional<BookStatus> status;
    const int statusValue = m_statusFilter->currentData().toInt();
    if (statusValue >= 0)
        status = static_cast<BookStatus>(statusValue);

    const QList<Book> books = m_store.search(m_searchEdit->text(), field, status);

    // 채우는 동안 정렬이 켜져 있으면 행이 섞이므로 잠시 끈다.
    m_table->setSortingEnabled(false);
    m_table->clearSelection();
    m_table->setRowCount(static_cast<int>(books.size()));
    for (int row = 0; row < books.size(); ++row) {
        const Book &book = books[row];
        m_table->setItem(row, ColId, numberItem(book.id));
        m_table->setItem(row, ColTitle, new QTableWidgetItem(book.title));
        m_table->setItem(row, ColAuthor, new QTableWidgetItem(book.author));
        m_table->setItem(row, ColGenre, new QTableWidgetItem(book.genre));
        if (book.year > 0)
            m_table->setItem(row, ColYear, numberItem(book.year));
        else
            m_table->setItem(row, ColYear, new QTableWidgetItem(QStringLiteral("미상")));

        auto *statusItem = new QTableWidgetItem(statusText(book.status));
        statusItem->setTextAlignment(Qt::AlignCenter);
        if (book.status == BookStatus::Borrowed)
            statusItem->setForeground(QColor(200, 60, 60));
        m_table->setItem(row, ColStatus, statusItem);
        m_table->setItem(row, ColBorrower, new QTableWidgetItem(book.borrower));
    }
    m_table->setSortingEnabled(true);

    m_countLabel->setText(QStringLiteral("%1 / 전체 %2권").arg(books.size()).arg(m_store.count()));

    if (keepId > 0)
        selectRowById(keepId);
}

void MainWindow::addBook()
{
    Book book = bookFromForm();
    const QString error = BookStore::validate(book);
    if (!error.isEmpty()) {
        showMessage(QStringLiteral("입력 확인"), error);
        return;
    }

    const int id = m_store.add(book);
    refreshTable();
    selectRowById(id); // 검색 조건에 안 맞으면 선택되지 않음
    statusBar()->showMessage(QStringLiteral("'%1' 도서를 추가했습니다.").arg(book.title.trimmed()), 3000);
}

void MainWindow::updateBook()
{
    const int id = selectedId();
    if (id <= 0) {
        showMessage(QStringLiteral("수정"), QStringLiteral("목록에서 수정할 도서를 먼저 선택해 주세요."));
        return;
    }

    Book book = bookFromForm();
    book.id = id;
    const QString error = BookStore::validate(book);
    if (!error.isEmpty()) {
        showMessage(QStringLiteral("입력 확인"), error);
        return;
    }

    m_store.update(book);
    refreshTable();
    statusBar()->showMessage(QStringLiteral("'%1' 도서 정보를 수정했습니다.").arg(book.title.trimmed()), 3000);
}

void MainWindow::deleteBook()
{
    const int id = selectedId();
    const auto book = m_store.find(id);
    if (!book) {
        showMessage(QStringLiteral("삭제"), QStringLiteral("목록에서 삭제할 도서를 먼저 선택해 주세요."));
        return;
    }

    // 웹(WebAssembly)에서도 동작하도록 exec() 대신 open() + 시그널로 확인 창을 띄운다.
    auto *box = new QMessageBox(QMessageBox::Question, QStringLiteral("삭제 확인"),
                                QStringLiteral("'%1' 도서를 삭제할까요?").arg(book->title),
                                QMessageBox::Yes | QMessageBox::No, this);
    box->setDefaultButton(QMessageBox::No);
    box->setAttribute(Qt::WA_DeleteOnClose);
    connect(box, &QMessageBox::buttonClicked, this, [this, box, id, title = book->title](QAbstractButton *button) {
        if (box->standardButton(button) != QMessageBox::Yes)
            return;
        if (m_store.remove(id)) {
            refreshTable();
            clearForm();
            statusBar()->showMessage(QStringLiteral("'%1' 도서를 삭제했습니다.").arg(title), 3000);
        }
    });
    box->open();
}

void MainWindow::clearForm()
{
    m_table->clearSelection();
    m_titleEdit->clear();
    m_authorEdit->clear();
    m_genreCombo->setCurrentIndex(0);
    m_yearSpin->setValue(2026);
    m_statusCombo->setCurrentIndex(0);
    m_borrowerEdit->clear();
    onStatusChanged();
    m_updateButton->setEnabled(false);
    m_deleteButton->setEnabled(false);
    m_titleEdit->setFocus();
}

void MainWindow::onSelectionChanged()
{
    const auto book = m_store.find(selectedId());
    const bool hasSelection = book.has_value();
    m_updateButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(hasSelection);
    if (hasSelection)
        fillForm(*book);
}

void MainWindow::onStatusChanged()
{
    const bool borrowed =
        static_cast<BookStatus>(m_statusCombo->currentData().toInt()) == BookStatus::Borrowed;
    m_borrowerEdit->setEnabled(borrowed);
    if (!borrowed)
        m_borrowerEdit->clear();
}

Book MainWindow::bookFromForm() const
{
    Book book;
    book.title = m_titleEdit->text();
    book.author = m_authorEdit->text();
    book.genre = m_genreCombo->currentText();
    book.year = m_yearSpin->value();
    book.status = static_cast<BookStatus>(m_statusCombo->currentData().toInt());
    book.borrower = m_borrowerEdit->text();
    return book;
}

void MainWindow::fillForm(const Book &book)
{
    m_titleEdit->setText(book.title);
    m_authorEdit->setText(book.author);
    m_genreCombo->setCurrentText(book.genre);
    m_yearSpin->setValue(book.year);
    m_statusCombo->setCurrentIndex(m_statusCombo->findData(static_cast<int>(book.status)));
    m_borrowerEdit->setText(book.borrower); // onStatusChanged 이후에 채워야 지워지지 않음
}

int MainWindow::selectedId() const
{
    const QList<QTableWidgetItem *> items = m_table->selectedItems();
    if (items.isEmpty())
        return 0;
    const QTableWidgetItem *idItem = m_table->item(items.first()->row(), ColId);
    return idItem ? idItem->data(Qt::DisplayRole).toInt() : 0;
}

void MainWindow::selectRowById(int id)
{
    for (int row = 0; row < m_table->rowCount(); ++row) {
        const QTableWidgetItem *idItem = m_table->item(row, ColId);
        if (idItem && idItem->data(Qt::DisplayRole).toInt() == id) {
            m_table->selectRow(row);
            return;
        }
    }
}

void MainWindow::showMessage(const QString &title, const QString &text)
{
    // exec() 없이 띄우는 안내 창 (웹 빌드 호환)
    auto *box = new QMessageBox(QMessageBox::Information, title, text, QMessageBox::Ok, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}
