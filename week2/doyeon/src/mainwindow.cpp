#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QListWidgetItem>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QPushButton>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
#include <QSaveFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    //철학 분야 설정
    ui->categoryCombo->addItems({
        "전체 분야",
        "인식론",
        "형이상학",
        "윤리학",
        "논리학",
        "정치철학",
        "미학",
        "기타"
    });

    if(!loadConcepts()){

        //초기 데이터 등록
        concepts.append({
            1,
            "귀납의 문제",
            "Problem of Induction",
            "인식론",
            "David Hume",
            "귀납적 추론이 어떻게 정당화될 수 있는지에 관한 문제.",
            "내일도 해가 동쪽에서 뜬다는 것을 어떻게 아는가?",
            "경험론, 회의주의, 인과성"
        });

        concepts.append({
            2,
            "게티어 문제",
            "Gettier Problem",
            "인식론",
            "Edmund Gettier",
            "정당화된 참된 믿음이 지식의 충분조건인지에 관한 문제.",
            "우연히 참인 믿음도 지식이라고 할 수 있는가?",
            "지식, 정당화, 믿음"
        });

        concepts.append({
            3,
            "정언명령",
            "Categorical Imperatrive",
            "윤리학",
            "Immanuel Kant",
            "특정한 목적이나 조건과 무관하게 따라야 하는 도덕적 명령.",
            "나의 행동 원칙이 보편적 법칙이 될 수 있는가?",
            "의무론, 도덕법칙, 자율성"
        });

        saveConcepts();
    }

    //목록 선택 시 상세 정보 표시
    connect(ui->conceptList,
            &QListWidget::currentItemChanged,
            this, &MainWindow::showDetail);

    // 검색어 변경 시 목록 갱신
    connect(ui->searchEdit,
            &QLineEdit::textChanged,
            this, &MainWindow::refreshList);

    //철학 분야 변경 시 목록 갱신
    connect(ui->categoryCombo,
            &QComboBox::currentTextChanged,
            this, &MainWindow::refreshList);

    //등록 버튼
    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::addConcept);

    //수정 버튼
    connect(ui->editButton, &QPushButton::clicked, this, &MainWindow::editConcept);

    //삭제 버튼
    connect(ui->deleteButton, &QPushButton::clicked, this, &MainWindow::deleteConcept);

    refreshList();
}

MainWindow::~MainWindow(){
    delete ui;
}





// 목록 갱신 및 검색 함수
void MainWindow::refreshList(){
    ui->conceptList->clear();
    ui->detailBrowser->clear();

    QString keyword = ui->searchEdit->text().trimmed();
    QString category = ui->categoryCombo->currentText();

    for(const Concept &c : concepts){
        bool matchKeyword= c.name.contains(keyword, Qt::CaseInsensitive) ||
                            c.englishName.contains(keyword, Qt::CaseInsensitive) ||
                            c.philosopher.contains(keyword, Qt::CaseInsensitive);

        bool matchCategory = category == "전체 분야" ||
                             c.category == category;

        if(matchKeyword && matchCategory){
            QListWidgetItem *item = new QListWidgetItem(c.name);
            item->setData(Qt::UserRole, c.id);
            ui->conceptList->addItem(item);
        }
    }

    if(ui->conceptList->count() > 0){
        ui->conceptList->setCurrentRow(0);
    }
}

//상세 정보 표시 함수
void MainWindow::showDetail(){
    QListWidgetItem *item = ui->conceptList->currentItem();

    if(!item){
        ui->detailBrowser->clear();
        return;
    }

    int id = item->data(Qt::UserRole).toInt();

    for(const Concept &c : concepts){
        if(c.id == id){
            QString html = QString(
                "<p>%1</p>"
                "<h1>%2</h1>"
                "<p><i>%3</i></p>"
                "<hr>"
                "<h3>관련 철학자</h3>"
                "<p>%4</p>"
                "<h3>개념 정의</h3>"
                "<p>%5</p>"
                "<h3>대표 질문</h3>"
                "<p>%6</p>"
                "<h3>관련 개념</h3>"
                "<p>%7</p>"
            ).arg(
                c.category.toHtmlEscaped(),
                c.name.toHtmlEscaped(),
                c.englishName.toHtmlEscaped(),
                c.philosopher.toHtmlEscaped(),
                c.definition.toHtmlEscaped(),
                c.question.toHtmlEscaped(),
                c.relatedConcepts.toHtmlEscaped()
            );

            ui->detailBrowser->setHtml(html);
            return;
        }
    }
}


void MainWindow::openConceptDialog(
    Concept c,
    bool isEdit,
    std::function<void(Concept)> onSaved){

    QDialog *dialog = new QDialog(this);

    dialog->setAttribute(Qt::WA_DeleteOnClose);

    dialog->setWindowTitle(
        isEdit ? "철학 개념 수정" : "철학 개념 등록");

    dialog->resize(500, 450);

    QVBoxLayout *layout = new QVBoxLayout(dialog);
    QFormLayout *form = new QFormLayout();

    // 입력 위젯 생성
    QLineEdit *nameEdit = new QLineEdit(c.name);
    QLineEdit *englishEdit = new QLineEdit(c.englishName);
    QLineEdit *philosopherEdit = new QLineEdit(c.philosopher);
    QLineEdit *questionEdit = new QLineEdit(c.question);
    QLineEdit *relatedEdit = new QLineEdit(c.relatedConcepts);

    QTextEdit *definitionEdit = new QTextEdit();
    definitionEdit->setPlainText(c.definition);

    QComboBox *categoryEdit = new QComboBox();

    categoryEdit->addItems({
        "인식론", "형이상학", "윤리학",
        "논리학", "정치철학", "미학", "기타"
    });

    categoryEdit->setCurrentText(c.category);

    // 입력 위젯 배치
    form->addRow("개념명", nameEdit);
    form->addRow("영문명", englishEdit);
    form->addRow("철학 분야", categoryEdit);
    form->addRow("관련 철학자", philosopherEdit);
    form->addRow("개념 정의", definitionEdit);
    form->addRow("대표 질문", questionEdit);
    form->addRow("관련 개념", relatedEdit);

    layout->addLayout(form);

    // 저장 및 취소 버튼
    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Save |
        QDialogButtonBox::Cancel);

    buttons->button(QDialogButtonBox::Save)->setText("저장");
    buttons->button(QDialogButtonBox::Cancel)->setText("취소");

    layout->addWidget(buttons);

    // 저장 버튼
    connect(buttons, &QDialogButtonBox::accepted,
            dialog, [=]() mutable {

        if(nameEdit->text().trimmed().isEmpty() ||
           definitionEdit->toPlainText().trimmed().isEmpty()){

            showMessage("입력 오류",
                        "개념명과 개념 정의를 입력하세요.");
            return;
        }

        c.name = nameEdit->text().trimmed();
        c.englishName = englishEdit->text().trimmed();
        c.category = categoryEdit->currentText();
        c.philosopher = philosopherEdit->text().trimmed();
        c.definition = definitionEdit->toPlainText().trimmed();
        c.question = questionEdit->text().trimmed();
        c.relatedConcepts = relatedEdit->text().trimmed();

        onSaved(c);

        dialog->accept();
    });

    // 취소 버튼
    connect(buttons, &QDialogButtonBox::rejected,
            dialog, &QDialog::reject);

    dialog->open();
}


//등록 기능 구현
void MainWindow::addConcept(){
    Concept c{};

    int maxId = 0;

    for(const Concept &item : concepts){
        if(item.id > maxId){
            maxId = item.id;
        }
    }

    c.id = maxId + 1;

    openConceptDialog(c, false, [this](Concept saved){

        concepts.append(saved);
        saveConcepts();

        ui->searchEdit->clear();
        ui->categoryCombo->setCurrentIndex(0);

        refreshList();

        ui->conceptList->setCurrentRow(
            ui->conceptList->count() - 1);

        showMessage("등록 완료",
                    "새로운 철학 개념이 등록되었습니다.");
    });
}


//수정 기능
void MainWindow::editConcept(){
    QListWidgetItem *item = ui->conceptList->currentItem();

    if(!item){
        showMessage("선택 오류",
                    "수정할 개념을 선택하세요.");
        return;
    }

    int id = item->data(Qt::UserRole).toInt();

    for(const Concept &c : concepts){
        if(c.id == id){

            openConceptDialog(c, true,
                              [this, id](Concept saved){

                for(Concept &target : concepts){
                    if(target.id == id){
                        target = saved;
                        break;
                    }
                }

                saveConcepts();
                refreshList();

                // 수정한 개념 다시 선택
                for(int i = 0;
                    i < ui->conceptList->count(); i++){

                    if(ui->conceptList->item(i)
                           ->data(Qt::UserRole).toInt() == id){

                        ui->conceptList->setCurrentRow(i);
                        break;
                    }
                }

                showMessage("수정 완료",
                            "철학 개념이 수정되었습니다.");
            });

            return;
        }
    }
}


//삭제 기능
void MainWindow::deleteConcept(){
    QListWidgetItem *item = ui->conceptList->currentItem();

    if(!item){
        showMessage("선택 오류",
                    "삭제할 개념을 선택하세요.");
        return;
    }

    int id = item->data(Qt::UserRole).toInt();

    QMessageBox *box = new QMessageBox(this);

    box->setWindowTitle("삭제 확인");

    box->setText(
        QString("'%1' 개념을 삭제하시겠습니까?")
            .arg(item->text()));

    box->setStandardButtons(
        QMessageBox::Yes | QMessageBox::No);

    box->setDefaultButton(QMessageBox::No);

    box->setAttribute(Qt::WA_DeleteOnClose);

    connect(box, &QMessageBox::finished,
            this, [this, id](int result){

        if(result != QMessageBox::Yes){
            return;
        }

        for(int i = 0; i < concepts.size(); i++){
            if(concepts[i].id == id){

                concepts.removeAt(i);

                saveConcepts();
                refreshList();

                showMessage("삭제 완료",
                            "철학 개념이 삭제되었습니다.");
                return;
            }
        }
    });

    box->open();
}

void MainWindow::saveConcepts(){
    #ifdef Q_OS_WASM
    return;
    #else
    QJsonArray array;

    for(const Concept &c : concepts){
        QJsonObject obj;

        obj["id"] = c.id;
        obj["name"] = c.name;
        obj["englishName"] = c.englishName;
        obj["category"] = c.category;
        obj["philosopher"] = c.philosopher;
        obj["definition"] = c.definition;
        obj["question"] = c.question;
        obj["relatedConcepts"] = c.relatedConcepts;

        array.append(obj);
    }

    QString path = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);

    QDir().mkpath(path);

    QSaveFile file(path + "/concepts.json");

    if(file.open(QIODevice::WriteOnly)){
        file.write(QJsonDocument(array).toJson());

        if(file.commit()){
            return;
        }
    }

        showMessage("저장 오류",
                "개념을 저장하지 못했습니다.");

    #endif
}

bool MainWindow::loadConcepts(){

#ifdef Q_OS_WASM
    return false;
#else

    QString path = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);

    QFile file(path + "/concepts.json");

    if(!file.exists()){
        return false;
    }

    if(!file.open(QIODevice::ReadOnly)){
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(
        file.readAll());

    if(!doc.isArray()){
        return false;
    }

    concepts.clear();

    for(const QJsonValue &value : doc.array()){
        QJsonObject obj = value.toObject();

        Concept c;

        c.id = obj["id"].toInt();
        c.name = obj["name"].toString();
        c.englishName = obj["englishName"].toString();
        c.category = obj["category"].toString();
        c.philosopher = obj["philosopher"].toString();
        c.definition = obj["definition"].toString();
        c.question = obj["question"].toString();
        c.relatedConcepts = obj["relatedConcepts"].toString();

        concepts.append(c);
    }

    return true;

#endif
}

void MainWindow::showMessage(const QString &title,
                             const QString &message){
    QMessageBox *box = new QMessageBox(this);

    box->setWindowTitle(title);
    box->setText(message);
    box->setStandardButtons(QMessageBox::Ok);
    box->setAttribute(Qt::WA_DeleteOnClose);

    box->open();
}

