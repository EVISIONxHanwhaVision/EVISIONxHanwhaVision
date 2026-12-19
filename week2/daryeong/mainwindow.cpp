
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QInputDialog>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QDir>
#include <QCoreApplication>
#include <QLineEdit>
#include <QAbstractItemView>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlRecord>
#include <QFileInfo>
#include <QItemSelectionModel>
#include <QAbstractButton>

// 비동기 메시지 창
namespace {
    void showMessage(QWidget* parent,
        QMessageBox::Icon icon,
        const QString& title,
        const QString& message)
    {
        auto* box = new QMessageBox(
            icon,
            title,
            message,
            QMessageBox::Ok,
            parent
        );

        box->setAttribute(Qt::WA_DeleteOnClose);
        box->open();
    }
}

// 1. 생성자

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setupTable();

    if (!initializeDatabase()) {
        showMessage(
            this,
            QMessageBox::Critical,
            "DB 오류",
            "데이터베이스 초기화에 실패했습니다."
        );
        return;
    }

    loadStudents();

    connect(ui->addStudent, &QPushButton::clicked,
        this, &MainWindow::addStudent);

    connect(ui->deleteStudent, &QPushButton::clicked,
        this, &MainWindow::deleteStudent);

    connect(ui->SelGrade, &QPushButton::clicked,
        this, &MainWindow::searchGrade);

    connect(ui->ModifyGrade, &QPushButton::clicked,
        this, &MainWindow::modifyGrade);

    connect(ui->SelAll, &QPushButton::clicked,
        this, &MainWindow::showAllStudents);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// 2. 테이블 설정

void MainWindow::setupTable()
{
    ui->student_table->setColumnCount(4);

    QStringList headers = {
        "학번", "이름", "총점", "최종성적"
    };

    ui->student_table->setHorizontalHeaderLabels(headers);

    ui->student_table->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    ui->student_table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    ui->student_table->setSelectionMode(
        QAbstractItemView::SingleSelection);

    ui->student_table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    ui->student_table->setRowCount(0);
}

// 3. 데이터베이스 초기화

bool MainWindow::initializeDatabase()
{
    QString connectionName = "GradeDB";

    if (QSqlDatabase::contains(connectionName)) {
        db = QSqlDatabase::database(connectionName);
    }
    else {
        db = QSqlDatabase::addDatabase(
            "QSQLITE", connectionName);
    }

    QString dbPath =
        QDir(QCoreApplication::applicationDirPath())
        .filePath("grades.db");

    db.setDatabaseName(dbPath);

    if (!db.open()) {
        qDebug() << "DB 연결 실패:"
            << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);

    QString createSQL =
        "CREATE TABLE IF NOT EXISTS student_grades ("
        "student_id TEXT PRIMARY KEY NOT NULL,"
        "name TEXT NOT NULL,"
        "total_score REAL NOT NULL "
        "CHECK(total_score >= 0 AND total_score <= 100),"
        "final_grade TEXT NOT NULL "
        "CHECK(final_grade IN "
        "('A+', 'A0', 'B+', 'B0', 'C+', 'C0', 'D', 'F'))"
        ")";

    if (!query.exec(createSQL)) {
        qDebug() << "테이블 생성 실패:"
            << query.lastError().text();
        return false;
    }

    query.exec("PRAGMA table_info(student_grades)");

    bool hasGradeColumn = false;

    while (query.next()) {
        if (query.value("name").toString() == "final_grade") {
            hasGradeColumn = true;
            break;
        }
    }

    if (!hasGradeColumn) {
        QSqlQuery alterQuery(db);

        if (!alterQuery.exec(
            "ALTER TABLE student_grades "
            "ADD COLUMN final_grade TEXT DEFAULT 'F'")) {

            qDebug() << "컬럼 추가 실패:"
                << alterQuery.lastError().text();
            return false;
        }
    }

    qDebug() << "DB 연결 성공:" << dbPath;

    return true;
}

// 4. DB 데이터 불러오기

bool MainWindow::loadStudents()
{
    ui->student_table->setRowCount(0);

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT student_id, name, total_score, final_grade "
        "FROM student_grades ORDER BY student_id")) {

        showMessage(
            this,
            QMessageBox::Warning,
            "조회 오류",
            query.lastError().text()
        );

        return false;
    }

    while (query.next()) {

        int row = ui->student_table->rowCount();

        ui->student_table->insertRow(row);

        for (int col = 0; col < 4; col++) {

            QTableWidgetItem* item =
                new QTableWidgetItem(
                    query.value(col).toString());

            ui->student_table->setItem(row, col, item);
        }
    }

    return true;
}

// 5. 학생 추가

void MainWindow::addStudent()
{
    auto* idDialog = new QInputDialog(this);

    idDialog->setAttribute(Qt::WA_DeleteOnClose);
    idDialog->setWindowTitle("학생 추가");
    idDialog->setLabelText("학번을 입력하세요:");
    idDialog->setInputMode(QInputDialog::TextInput);
    idDialog->setTextValue("");

    connect(idDialog, &QInputDialog::accepted,
        this, [this, idDialog]() {

            QString studentId = idDialog->textValue().trimmed();

            if (studentId.isEmpty()) {
                showMessage(this, QMessageBox::Warning,
                    "입력 오류", "학번을 입력하세요.");
                return;
            }

            static const QRegularExpression idRegex("^[0-9]+$");

            if (!idRegex.match(studentId).hasMatch()) {
                showMessage(this, QMessageBox::Warning,
                    "입력 오류",
                    "학번은 숫자만 입력할 수 있습니다.");
                return;
            }

            auto* nameDialog = new QInputDialog(this);

            nameDialog->setAttribute(Qt::WA_DeleteOnClose);
            nameDialog->setWindowTitle("학생 추가");
            nameDialog->setLabelText("이름을 입력하세요:");
            nameDialog->setInputMode(QInputDialog::TextInput);

            connect(nameDialog, &QInputDialog::accepted,
                this, [this, nameDialog, studentId]() {

                    QString name = nameDialog->textValue().trimmed();

                    if (name.isEmpty()) {
                        showMessage(this, QMessageBox::Warning,
                            "입력 오류", "이름을 입력하세요.");
                        return;
                    }

                    auto* scoreDialog = new QInputDialog(this);

                    scoreDialog->setAttribute(Qt::WA_DeleteOnClose);
                    scoreDialog->setWindowTitle("학생 추가");
                    scoreDialog->setLabelText("총점을 입력하세요:");
                    scoreDialog->setInputMode(QInputDialog::DoubleInput);
                    scoreDialog->setDoubleRange(0, 100);
                    scoreDialog->setDoubleDecimals(1);
                    scoreDialog->setDoubleValue(0);

                    connect(scoreDialog, &QInputDialog::accepted,
                        this, [this, scoreDialog, studentId, name]() {

                            double score = scoreDialog->doubleValue();

                            QStringList grades = {
                                "A+", "A0", "B+", "B0",
                                "C+", "C0", "D", "F"
                            };

                            auto* gradeDialog = new QInputDialog(this);

                            gradeDialog->setAttribute(Qt::WA_DeleteOnClose);
                            gradeDialog->setWindowTitle("최종성적 입력");
                            gradeDialog->setLabelText("최종성적을 선택하세요:");
                            gradeDialog->setInputMode(QInputDialog::TextInput);
                            gradeDialog->setComboBoxItems(grades);
                            gradeDialog->setComboBoxEditable(false);

                            connect(gradeDialog, &QInputDialog::accepted,
                                this, [this, gradeDialog,
                                studentId, name, score]() {

                                    QString finalGrade =
                                        gradeDialog->textValue();

                                    QSqlQuery checkQuery(db);

                                    checkQuery.prepare(
                                        "SELECT COUNT(*) FROM student_grades "
                                        "WHERE student_id = :id");

                                    checkQuery.bindValue(":id", studentId);

                                    if (!checkQuery.exec()) {
                                        showMessage(this, QMessageBox::Warning,
                                            "DB 오류",
                                            checkQuery.lastError().text());
                                        return;
                                    }

                                    checkQuery.next();

                                    if (checkQuery.value(0).toInt() > 0) {
                                        showMessage(this, QMessageBox::Warning,
                                            "등록 실패",
                                            "이미 등록된 학번입니다.");
                                        return;
                                    }

                                    QSqlQuery query(db);

                                    query.prepare(
                                        "INSERT INTO student_grades "
                                        "(student_id, name, total_score, final_grade) "
                                        "VALUES (:id, :name, :score, :grade)");

                                    query.bindValue(":id", studentId);
                                    query.bindValue(":name", name);
                                    query.bindValue(":score", score);
                                    query.bindValue(":grade", finalGrade);

                                    if (!query.exec()) {
                                        showMessage(this, QMessageBox::Warning,
                                            "등록 실패",
                                            query.lastError().text());
                                        return;
                                    }

                                    if (!loadStudents())
                                        return;

                                    showMessage(this, QMessageBox::Information,
                                        "등록 완료",
                                        "학생 정보가 등록되었습니다.");
                                });

                            gradeDialog->open();
                        });

                    scoreDialog->open();
                });

            nameDialog->open();
        });

    idDialog->open();
}

// 6. 학생 삭제

void MainWindow::deleteStudent()
{
    int row = ui->student_table->currentRow();

    if (row < 0) {
        showMessage(this, QMessageBox::Warning,
            "삭제 오류", "삭제할 학생을 선택하세요.");
        return;
    }

    QTableWidgetItem* item =
        ui->student_table->item(row, 0);

    if (!item) {
        showMessage(this, QMessageBox::Warning,
            "삭제 오류", "학생 정보를 확인할 수 없습니다.");
        return;
    }

    QString studentId = item->text();

    auto* box = new QMessageBox(
        QMessageBox::Question,
        "학생 삭제",
        "학번 " + studentId + " 학생을 삭제하시겠습니까?",
        QMessageBox::Yes | QMessageBox::No,
        this
    );

    box->setAttribute(Qt::WA_DeleteOnClose);

    connect(box, &QMessageBox::finished,
        this, [this, box, studentId](int) {

            if (box->standardButton(box->clickedButton())
                != QMessageBox::Yes) {
                return;
            }

            QSqlQuery query(db);

            query.prepare(
                "DELETE FROM student_grades "
                "WHERE student_id = :id");

            query.bindValue(":id", studentId);

            if (!query.exec()) {
                showMessage(this, QMessageBox::Warning,
                    "삭제 실패",
                    query.lastError().text());
                return;
            }

            if (query.numRowsAffected() != 1) {
                showMessage(this, QMessageBox::Warning,
                    "삭제 실패",
                    "삭제할 학생을 찾을 수 없습니다.");
                loadStudents();
                return;
            }

            if (!loadStudents())
                return;

            showMessage(this, QMessageBox::Information,
                "삭제 완료",
                "학생 정보가 삭제되었습니다.");
        });

    box->open();
}

// 7. 성적 조회

void MainWindow::searchGrade()
{
    auto* dialog = new QInputDialog(this);

    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle("성적 조회");
    dialog->setLabelText("학번 또는 이름을 입력하세요:");
    dialog->setInputMode(QInputDialog::TextInput);

    connect(dialog, &QInputDialog::accepted,
        this, [this, dialog]() {

            QString keyword = dialog->textValue().trimmed();

            if (keyword.isEmpty()) {
                showMessage(this, QMessageBox::Warning,
                    "조회 오류", "검색어를 입력하세요.");
                return;
            }

            QSqlQuery query(db);

            query.prepare(
                "SELECT student_id, name, total_score, final_grade "
                "FROM student_grades "
                "WHERE student_id = :id OR name LIKE :name "
                "ORDER BY student_id");

            query.bindValue(":id", keyword);
            query.bindValue(":name", "%" + keyword + "%");

            if (!query.exec()) {
                showMessage(this, QMessageBox::Warning,
                    "조회 실패",
                    query.lastError().text());
                return;
            }

            ui->student_table->setRowCount(0);

            int count = 0;

            while (query.next()) {

                int row = ui->student_table->rowCount();

                ui->student_table->insertRow(row);

                for (int col = 0; col < 4; col++) {
                    ui->student_table->setItem(
                        row, col,
                        new QTableWidgetItem(
                            query.value(col).toString()));
                }

                count++;
            }

            if (count == 0) {
                showMessage(this, QMessageBox::Information,
                    "조회 결과", "검색 결과가 없습니다.");
            }
            else {
                showMessage(this, QMessageBox::Information,
                    "조회 완료",
                    QString("%1명의 학생을 찾았습니다.").arg(count));
            }
        });

    dialog->open();
}

// 8. 성적 수정

void MainWindow::modifyGrade()
{
    int row = ui->student_table->currentRow();

    if (row < 0) {
        showMessage(this, QMessageBox::Warning,
            "수정 오류", "수정할 학생을 선택하세요.");
        return;
    }

    QTableWidgetItem* idItem =
        ui->student_table->item(row, 0);

    if (!idItem) {
        showMessage(this, QMessageBox::Warning,
            "수정 오류", "학생 정보를 확인할 수 없습니다.");
        return;
    }

    QString studentId = idItem->text();

    QSqlQuery selectQuery(db);

    selectQuery.prepare(
        "SELECT name, total_score, final_grade "
        "FROM student_grades WHERE student_id = :id");

    selectQuery.bindValue(":id", studentId);

    if (!selectQuery.exec() || !selectQuery.next()) {
        showMessage(this, QMessageBox::Warning,
            "조회 오류",
            "학생 정보를 DB에서 찾을 수 없습니다.");
        loadStudents();
        return;
    }

    QString name = selectQuery.value(0).toString();
    double oldScore = selectQuery.value(1).toDouble();
    QString oldGrade = selectQuery.value(2).toString();

    auto* scoreDialog = new QInputDialog(this);

    scoreDialog->setAttribute(Qt::WA_DeleteOnClose);
    scoreDialog->setWindowTitle("총점 수정");
    scoreDialog->setLabelText(
        name + " 학생의 총점을 입력하세요:");
    scoreDialog->setInputMode(QInputDialog::DoubleInput);
    scoreDialog->setDoubleRange(0, 100);
    scoreDialog->setDoubleDecimals(1);
    scoreDialog->setDoubleValue(oldScore);

    connect(scoreDialog, &QInputDialog::accepted,
        this, [this, scoreDialog, studentId, oldGrade]() {

            double newScore = scoreDialog->doubleValue();

            QStringList grades = {
                "A+", "A0", "B+", "B0",
                "C+", "C0", "D", "F"
            };

            int index = grades.indexOf(oldGrade);

            if (index < 0)
                index = 0;

            auto* gradeDialog = new QInputDialog(this);

            gradeDialog->setAttribute(Qt::WA_DeleteOnClose);
            gradeDialog->setWindowTitle("최종성적 수정");
            gradeDialog->setLabelText("최종성적을 선택하세요:");
            gradeDialog->setInputMode(QInputDialog::TextInput);
            gradeDialog->setComboBoxItems(grades);
            gradeDialog->setComboBoxEditable(false);
            gradeDialog->setTextValue(grades[index]);

            connect(gradeDialog, &QInputDialog::accepted,
                this, [this, gradeDialog,
                studentId, newScore]() {

                    QString newGrade = gradeDialog->textValue();

                    QSqlQuery query(db);

                    query.prepare(
                        "UPDATE student_grades "
                        "SET total_score = :score, "
                        "final_grade = :grade "
                        "WHERE student_id = :id");

                    query.bindValue(":score", newScore);
                    query.bindValue(":grade", newGrade);
                    query.bindValue(":id", studentId);

                    if (!query.exec()) {
                        showMessage(this, QMessageBox::Warning,
                            "수정 실패",
                            query.lastError().text());
                        return;
                    }

                    if (query.numRowsAffected() != 1) {
                        showMessage(this, QMessageBox::Warning,
                            "수정 실패",
                            "학생 정보를 수정하지 못했습니다.");
                        loadStudents();
                        return;
                    }

                    if (!loadStudents())
                        return;

                    showMessage(this, QMessageBox::Information,
                        "수정 완료",
                        "총점과 최종성적이 수정되었습니다.");
                });

            gradeDialog->open();
        });

    scoreDialog->open();
}

// 9. 전체 조회

void MainWindow::showAllStudents()
{
    loadStudents();
}
