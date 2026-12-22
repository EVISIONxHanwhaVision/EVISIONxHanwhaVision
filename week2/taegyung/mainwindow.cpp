#include "mainwindow.h"
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLocale>
#include <QMap>
#include <QPushButton>
#include <QSet>
#include <QStatusBar>
#include <QVBoxLayout>

//생성자: 창을 처음 준비하는 작업
MainWindow::MainWindow()
{
    //창 설정
    setWindowTitle("고양이 가계부");
    resize(850, 700);

    //날짜 입력칸
    dateEdit = new QDateEdit(QDate::currentDate());
    dateEdit->setCalendarPopup(true);
    //선택 목록
    categoryBox = new QComboBox;
    categoryBox->addItems({"식비", "교통", "쇼핑", "문화", "기타"});
    //글자 입력칸
    memoEdit = new QLineEdit;
    memoEdit->setPlaceholderText("지출 내용");
    //숫자 입력칸
    amountBox = new QSpinBox;
    amountBox->setRange(0, 100000000);
    amountBox->setSuffix("원");
    //검색창
    searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("내용 또는 카테고리 검색");
    //보여주는 부품들: (여기서는 글자나 값을 안 넣고, 나중에 refresh()가 채움
    monthLabel = new QLabel;
    monthLabel->setAlignment(Qt::AlignCenter);
    speechLabel = new QLabel;
    speechLabel->setWordWrap(true);
    totalLabel = new QLabel;
    gauge = new QProgressBar;
    gauge->setRange(0, 400000);
    gauge->setAlignment(Qt::AlignCenter);
    cat = new Cat;

    //표
    //0줄, 4칸짜리 테이블
    table = new QTableWidget(0, 4);
    table->setHorizontalHeaderLabels({"날짜", "카테고리", "내용", "금액"});
    //칸 너비를 표에 꽉 차게
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    //표에서 직접 못 고치게
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    //한 줄 전체를,
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    //한 번에 하나만 선택
    table->setSelectionMode(QAbstractItemView::SingleSelection);

    //버튼 5개
    auto *prev = new QPushButton("< 이전 달");
    auto *next = new QPushButton("다음 달 >");
    auto *add = new QPushButton("추가");
    auto *edit = new QPushButton("수정");
    auto *remove = new QPushButton("삭제");

    //부품들을 올릴 바탕판
    auto *central = new QWidget;
    //위에서 아래로
    auto *layout = new QVBoxLayout(central);

    //위에 정의한 부품들을 실제로 배치하는 단계
    auto *monthRow = new QHBoxLayout;
    monthRow->addWidget(prev);
    monthRow->addWidget(monthLabel, 1);
    monthRow->addWidget(next);
    layout->addLayout(monthRow);

    auto *catRow = new QHBoxLayout;
    catRow->addWidget(cat);
    catRow->addWidget(speechLabel, 1);
    layout->addLayout(catRow);
    layout->addWidget(gauge);

    auto *inputs = new QHBoxLayout;
    inputs->addWidget(dateEdit);
    inputs->addWidget(categoryBox);
    inputs->addWidget(memoEdit, 1);
    inputs->addWidget(amountBox);
    inputs->addWidget(add);
    inputs->addWidget(edit);
    inputs->addWidget(remove);
    layout->addLayout(inputs);

    layout->addWidget(searchEdit);
    layout->addWidget(table, 1);
    layout->addWidget(totalLabel);
    setCentralWidget(central);

    //생기는 일마다 할 일 정의하기(connect)
    connect(prev, &QPushButton::clicked, this, [this] { month = month.addMonths(-1); refresh(); });
    connect(next, &QPushButton::clicked, this, [this] { month = month.addMonths(1); refresh(); });
    connect(add, &QPushButton::clicked, this, [this] { save(-1); });
    connect(edit, &QPushButton::clicked, this, [this] {
        if (selectedRow() >= 0) save(selectedRow());
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (selectedRow() < 0) return;
        table->removeRow(selectedRow());
        refresh();
    });
    connect(searchEdit, &QLineEdit::textChanged, this, [this] { refresh(); });

    //선택한 줄의 값을 입력칸에 다시 채움
    connect(table, &QTableWidget::itemSelectionChanged, this, [this] {
        int row = selectedRow();
        if (row < 0) return;
        dateEdit->setDate(QDate::fromString(table->item(row, 0)->text(), "yyyy-MM-dd"));
        categoryBox->setCurrentText(table->item(row, 1)->text());
        memoEdit->setText(table->item(row, 2)->text());
        amountBox->setValue(table->item(row, 3)->text().toInt());
    });

    refresh();
}

//-1이면 테이블 비어있는 거
int MainWindow::selectedRow() const
{
    auto rows = table->selectionModel()->selectedRows();
    return rows.isEmpty() ? -1 : rows.first().row();
}

//추가, 수정을 한꺼번에 처리한느 함수 row 값이 -1이면 추가하고, 0 이상이면 그 줄을 수정함
void MainWindow::save(int row)
{
    QString memo = memoEdit->text().trimmed();
    if (memo.isEmpty() || amountBox->value() == 0) {
        statusBar()->showMessage("내용과 금액을 입력하세요.", 3000);
        return;
    }
    if (row < 0) {
        row = table->rowCount();
        table->insertRow(row);
    }

    //값 4개를 목록으로 모으는 단계. QStringList는 문자열 여러 개를 담는 리스트.
    //values[0]~[3]까지 있음
    QStringList values{dateEdit->date().toString("yyyy-MM-dd"), categoryBox->currentText(),
                       memo, QString::number(amountBox->value())};
    for (int col = 0; col < 4; ++col)
        table->setItem(row, col, new QTableWidgetItem(values[col]));

    month = dateEdit->date();  // 입력한 달로 이동
    memoEdit->clear();
    amountBox->setValue(0);
    refresh();
}

void MainWindow::refresh()
{
    //선택된 줄 해제 (숨겨진 줄을 실수로 수정·삭제하지 않게)
    table->clearSelection();
    QString keyword = searchEdit->text().trimmed();
    QString key = month.toString("yyyy-MM");
    qint64 total = 0;
    //카테고리별 금액
    QMap<QString, qint64> byCategory;
    QSet<QString> spentDays;

    for (int row = 0; row < table->rowCount(); ++row) {
        QString date = table->item(row, 0)->text();
        QString category = table->item(row, 1)->text();
        bool inMonth = date.startsWith(key);
        //카테고리 or 내용에 검색어가 들어 있는가
        //CaseInsensitive는 대소문자 무시
        bool match = category.contains(keyword, Qt::CaseInsensitive)
                     || table->item(row, 2)->text().contains(keyword, Qt::CaseInsensitive);
        //다른 달이거나 검색에 안 맞으면 숨기기
        table->setRowHidden(row, !inMonth || !match);
        if (inMonth) {
            qint64 amount = table->item(row, 3)->text().toLongLong();
            total += amount;
            byCategory[category] += amount;
            spentDays.insert(date);
        }
    }

    // 무지출 일수: 오늘까지만 계산
    QDate today = QDate::currentDate();
    QString todayKey = today.toString("yyyy-MM");
    int lastDay = key < todayKey ? month.daysInMonth() : key == todayKey ? today.day() : 0;
    int noSpend = 0;
    for (int day = 1; day <= lastDay; ++day)
        if (!spentDays.contains(QDate(month.year(), month.month(), day).toString("yyyy-MM-dd")))
            ++noSpend;

    int mood = total > 500000 ? 2 : total > 400000 ? 1 : 0;
    cat->setMood(mood);
    const QStringList speeches{"아직 여유롭다!!",
                               "삐용삐용! 40만 원 넘었다악! 거지된다 거지",
                               "무려!! 50만 원이 넘었다!! 이제 멸치 꼬리만 먹어야 겠네..."};
    QString praise = noSpend > 0 ? QString("\n무지출 %1일! 겁나 기특한 하루").arg(noSpend)
                                 : QString();
    speechLabel->setText(speeches[mood] + praise);

    QLocale locale(QLocale::Korean);
    monthLabel->setText(month.toString("yyyy년 M월"));
    gauge->setValue(int(qMin<qint64>(total, 500000)));
    gauge->setFormat(locale.toString(total) + "원 / 500,000원");
    const QStringList colors{"#7ed6a5", "#ffc857", "#ff6b6b"};
    gauge->setStyleSheet(QString("QProgressBar::chunk { background: %1; }").arg(colors[mood]));

    QString summary = QString("총지출: %1원\n").arg(locale.toString(total));
    for (int i = 0; i < categoryBox->count(); ++i) {
        QString name = categoryBox->itemText(i);
        summary += QString("%1 %2원    ").arg(name, locale.toString(byCategory.value(name)));
    }
    totalLabel->setText(summary);
}