
#include "mainwindow.h"

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QColor>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupInterface();
    updateTable();
}

MainWindow::~MainWindow()
{
}

// GUI 화면 구성
void MainWindow::setupInterface()
{
    setWindowTitle("Certificate Manager");
    resize(1000, 700);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(15);

    // 프로그램 제목
    QLabel *title = new QLabel("디지털 인증서 관리 시스템");
    title->setObjectName("title");

    QLabel *subtitle = new QLabel(
        "Digital Certificate Management System");
    subtitle->setObjectName("subtitle");

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    // 인증서 통계 영역
    QHBoxLayout *statisticsLayout = new QHBoxLayout;

    totalLabel = new QLabel;
    validLabel = new QLabel;
    warningLabel = new QLabel;
    expiredLabel = new QLabel;

    totalLabel->setObjectName("total");
    validLabel->setObjectName("valid");
    warningLabel->setObjectName("warning");
    expiredLabel->setObjectName("expired");

    QVector<QLabel *> labels = {
        totalLabel, validLabel, warningLabel, expiredLabel
    };

    for (QLabel *label : labels)
    {
        label->setAlignment(Qt::AlignCenter);
        label->setMinimumHeight(75);
        statisticsLayout->addWidget(label);
    }

    mainLayout->addLayout(statisticsLayout);

    // 인증서 정보 입력 영역
    QGroupBox *inputGroup = new QGroupBox("인증서 정보");
    QGridLayout *inputLayout = new QGridLayout(inputGroup);

    idInput = new QLineEdit;
    domainInput = new QLineEdit;
    issuerInput = new QLineEdit;
    expiryInput = new QDateEdit;

    idInput->setPlaceholderText("예: CERT001");
    domainInput->setPlaceholderText("예: example.com");
    issuerInput->setPlaceholderText("예: DigiCert");

    expiryInput->setCalendarPopup(true);
    expiryInput->setDisplayFormat("yyyy-MM-dd");
    expiryInput->setDate(QDate::currentDate().addYears(1));

    inputLayout->addWidget(new QLabel("인증서 ID"), 0, 0);
    inputLayout->addWidget(idInput, 0, 1);

    inputLayout->addWidget(new QLabel("도메인"), 0, 2);
    inputLayout->addWidget(domainInput, 0, 3);

    inputLayout->addWidget(new QLabel("발급 기관"), 1, 0);
    inputLayout->addWidget(issuerInput, 1, 1);

    inputLayout->addWidget(new QLabel("만료일"), 1, 2);
    inputLayout->addWidget(expiryInput, 1, 3);

    mainLayout->addWidget(inputGroup);

    // 등록, 수정, 삭제 버튼
    QHBoxLayout *buttonLayout = new QHBoxLayout;

    QPushButton *addButton = new QPushButton("등록");
    QPushButton *editButton = new QPushButton("수정");
    QPushButton *deleteButton = new QPushButton("삭제");
    QPushButton *clearButton = new QPushButton("입력 초기화");

    addButton->setObjectName("addButton");
    deleteButton->setObjectName("deleteButton");

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(editButton);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addWidget(clearButton);

    mainLayout->addLayout(buttonLayout);

    // 검색 영역
    QHBoxLayout *searchLayout = new QHBoxLayout;

    searchInput = new QLineEdit;
    searchInput->setPlaceholderText(
        "인증서 ID, 도메인 또는 발급 기관 검색");

    QPushButton *searchButton = new QPushButton("검색");
    QPushButton *allButton = new QPushButton("전체 조회");
    QPushButton *sortButton = new QPushButton("만료일순 정렬");

    searchLayout->addWidget(searchInput, 1);
    searchLayout->addWidget(searchButton);
    searchLayout->addWidget(allButton);
    searchLayout->addWidget(sortButton);

    mainLayout->addLayout(searchLayout);

    // 인증서 목록 테이블
    certificateTable = new QTableWidget;

    certificateTable->setColumnCount(6);
    certificateTable->setHorizontalHeaderLabels({
        "인증서 ID",
        "도메인",
        "발급 기관",
        "만료일",
        "남은 일수",
        "상태"
    });

    certificateTable->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    certificateTable->verticalHeader()->setVisible(false);

    certificateTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    certificateTable->setSelectionMode(
        QAbstractItemView::SingleSelection);

    certificateTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    certificateTable->setAlternatingRowColors(true);

    mainLayout->addWidget(certificateTable, 1);

    // 안내 메시지 영역
    messageLabel = new QLabel("인증서 정보를 등록해 주세요.");
    mainLayout->addWidget(messageLabel);

    // 버튼과 함수 연결
    connect(addButton, &QPushButton::clicked,
            this, &MainWindow::addCertificate);

    connect(editButton, &QPushButton::clicked,
            this, &MainWindow::editCertificate);

    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteCertificate);

    connect(clearButton, &QPushButton::clicked,
            this, &MainWindow::clearInputs);

    connect(searchButton, &QPushButton::clicked,
            this, &MainWindow::searchCertificate);

    connect(allButton, &QPushButton::clicked,
            this, &MainWindow::showAllCertificates);

    connect(sortButton, &QPushButton::clicked,
            this, &MainWindow::sortCertificates);

    connect(searchInput, &QLineEdit::returnPressed,
            this, &MainWindow::searchCertificate);

    connect(certificateTable, &QTableWidget::cellClicked,
            this, &MainWindow::loadSelectedCertificate);

    // 프로그램 디자인 설정
    setStyleSheet(R"(
        QMainWindow {
            background-color: #f1f5f9;
        }

        QWidget {
            font-size: 13px;
            color: #243447;
        }

        QLabel#title {
            font-size: 26px;
            font-weight: bold;
            color: #172b4d;
        }

        QLabel#subtitle {
            color: #64748b;
            font-size: 13px;
        }

        QLabel#total {
            background: #dbeafe;
            color: #1d4ed8;
            border-radius: 8px;
            font-weight: bold;
            font-size: 17px;
        }

        QLabel#valid {
            background: #dcfce7;
            color: #15803d;
            border-radius: 8px;
            font-weight: bold;
            font-size: 17px;
        }

        QLabel#warning {
            background: #fef3c7;
            color: #b45309;
            border-radius: 8px;
            font-weight: bold;
            font-size: 17px;
        }

        QLabel#expired {
            background: #fee2e2;
            color: #b91c1c;
            border-radius: 8px;
            font-weight: bold;
            font-size: 17px;
        }

        QGroupBox {
            background: white;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            margin-top: 12px;
            padding: 16px;
            font-weight: bold;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 5px;
        }

        QLineEdit, QDateEdit {
            background: white;
            border: 1px solid #cbd5e1;
            border-radius: 5px;
            padding: 8px;
        }

        QPushButton {
            background: #475569;
            color: white;
            border: none;
            border-radius: 5px;
            padding: 10px;
            font-weight: bold;
        }

        QPushButton:hover {
            background: #334155;
        }

        QPushButton#addButton {
            background: #2563eb;
        }

        QPushButton#addButton:hover {
            background: #1d4ed8;
        }

        QPushButton#deleteButton {
            background: #dc2626;
        }

        QPushButton#deleteButton:hover {
            background: #b91c1c;
        }

        QTableWidget {
            background: white;
            alternate-background-color: #f8fafc;
            border: 1px solid #cbd5e1;
            gridline-color: #e2e8f0;
            selection-background-color: #bfdbfe;
            selection-color: #172b4d;
        }

        QHeaderView::section {
            background: #1e3a5f;
            color: white;
            padding: 10px;
            border: none;
            font-weight: bold;
        }
    )");
}

// ID를 이용하여 인증서 위치 검색
int MainWindow::findCertificate(const QString &id) const
{
    for (int i = 0; i < certificates.size(); i++)
    {
        if (certificates[i].id == id)
            return i;
    }

    return -1;
}

// 새로운 인증서 등록
void MainWindow::addCertificate()
{
    QString id = idInput->text().trimmed();
    QString domain = domainInput->text().trimmed();
    QString issuer = issuerInput->text().trimmed();

    // 빈 입력 검사
    if (id.isEmpty() || domain.isEmpty() || issuer.isEmpty())
    {
        showMessage("모든 인증서 정보를 입력해 주세요.", true);
        return;
    }

    // 중복 ID 검사
    if (findCertificate(id) != -1)
    {
        showMessage("이미 등록된 인증서 ID입니다.", true);
        return;
    }

    Certificate cert;

    cert.id = id;
    cert.domain = domain;
    cert.issuer = issuer;
    cert.expiryDate = expiryInput->date();

    certificates.push_back(cert);

    searchInput->clear();
    clearInputs();
    updateTable();

    showMessage("인증서가 등록되었습니다.");
}

// 선택한 인증서 수정
void MainWindow::editCertificate()
{
    int index = findCertificate(selectedId);

    if (index == -1)
    {
        showMessage("수정할 인증서를 선택해 주세요.", true);
        return;
    }

    QString id = idInput->text().trimmed();
    QString domain = domainInput->text().trimmed();
    QString issuer = issuerInput->text().trimmed();

    if (id.isEmpty() || domain.isEmpty() || issuer.isEmpty())
    {
        showMessage("모든 정보를 입력해 주세요.", true);
        return;
    }

    int duplicateIndex = findCertificate(id);

    if (duplicateIndex != -1 && duplicateIndex != index)
    {
        showMessage("이미 사용 중인 인증서 ID입니다.", true);
        return;
    }

    certificates[index].id = id;
    certificates[index].domain = domain;
    certificates[index].issuer = issuer;
    certificates[index].expiryDate = expiryInput->date();

    searchInput->clear();
    clearInputs();
    updateTable();

    showMessage("인증서 정보가 수정되었습니다.");
}

// 선택한 인증서 삭제
void MainWindow::deleteCertificate()
{
    int index = findCertificate(selectedId);

    if (index == -1)
    {
        showMessage("삭제할 인증서를 선택해 주세요.", true);
        return;
    }

    certificates.removeAt(index);

    searchInput->clear();
    clearInputs();
    updateTable();

    showMessage("인증서가 삭제되었습니다.");
}

// 인증서 검색
void MainWindow::searchCertificate()
{
    QString keyword = searchInput->text().trimmed();

    clearInputs();
    updateTable(keyword);

    showMessage(QString("검색 결과: %1개")
                    .arg(certificateTable->rowCount()));
}

// 전체 인증서 조회
void MainWindow::showAllCertificates()
{
    searchInput->clear();
    clearInputs();
    updateTable();

    showMessage("전체 인증서 목록입니다.");
}

// 만료일이 가까운 순서로 정렬
void MainWindow::sortCertificates()
{
    std::sort(certificates.begin(), certificates.end(),
              [](const Certificate &a, const Certificate &b)
              {
                  if (a.expiryDate == b.expiryDate)
                      return a.id < b.id;

                  return a.expiryDate < b.expiryDate;
              });

    clearInputs();
    updateTable(searchInput->text().trimmed());

    showMessage("만료일이 가까운 순서로 정렬했습니다.");
}

// 인증서 만료 상태 판단
QString MainWindow::getStatus(const QDate &expiryDate) const
{
    qint64 days = QDate::currentDate().daysTo(expiryDate);

    if (days < 0)
        return "만료";

    if (days <= 30)
        return "만료 임박";

    return "정상";
}

// 인증서 목록 갱신
void MainWindow::updateTable(const QString &keyword)
{
    certificateTable->setRowCount(0);

    for (const Certificate &cert : certificates)
    {
        // 검색 조건 확인
        if (!keyword.isEmpty() &&
            !cert.id.contains(keyword, Qt::CaseInsensitive) &&
            !cert.domain.contains(keyword, Qt::CaseInsensitive) &&
            !cert.issuer.contains(keyword, Qt::CaseInsensitive))
        {
            continue;
        }

        int row = certificateTable->rowCount();
        certificateTable->insertRow(row);

        qint64 days = QDate::currentDate()
                          .daysTo(cert.expiryDate);

        QString status = getStatus(cert.expiryDate);

        QStringList values = {
            cert.id,
            cert.domain,
            cert.issuer,
            cert.expiryDate.toString("yyyy-MM-dd"),
            QString::number(days),
            status
        };

        for (int col = 0; col < values.size(); col++)
        {
            QTableWidgetItem *item =
                new QTableWidgetItem(values[col]);

            item->setTextAlignment(Qt::AlignCenter);

            // 상태에 따른 색상 설정
            if (col == 5)
            {
                if (status == "만료")
                    item->setForeground(QColor("#dc2626"));

                else if (status == "만료 임박")
                    item->setForeground(QColor("#b45309"));

                else
                    item->setForeground(QColor("#15803d"));
            }

            certificateTable->setItem(row, col, item);
        }
    }

    updateStatistics();
}

// 상태별 인증서 개수 계산
void MainWindow::updateStatistics()
{
    int valid = 0;
    int warning = 0;
    int expired = 0;

    for (const Certificate &cert : certificates)
    {
        QString status = getStatus(cert.expiryDate);

        if (status == "만료")
            expired++;

        else if (status == "만료 임박")
            warning++;

        else
            valid++;
    }

    totalLabel->setText(
        QString("전체 인증서\n%1개").arg(certificates.size()));

    validLabel->setText(
        QString("정상\n%1개").arg(valid));

    warningLabel->setText(
        QString("만료 임박\n%1개").arg(warning));

    expiredLabel->setText(
        QString("만료\n%1개").arg(expired));
}

// 입력창 초기화
void MainWindow::clearInputs()
{
    idInput->clear();
    domainInput->clear();
    issuerInput->clear();

    expiryInput->setDate(
        QDate::currentDate().addYears(1));

    selectedId.clear();
    certificateTable->clearSelection();
}

// 선택한 인증서 정보를 입력창에 표시
void MainWindow::loadSelectedCertificate()
{
    int row = certificateTable->currentRow();

    if (row < 0)
        return;

    QTableWidgetItem *item = certificateTable->item(row, 0);

    if (item == nullptr)
        return;

    selectedId = item->text();

    int index = findCertificate(selectedId);

    if (index == -1)
        return;

    const Certificate &cert = certificates[index];

    idInput->setText(cert.id);
    domainInput->setText(cert.domain);
    issuerInput->setText(cert.issuer);
    expiryInput->setDate(cert.expiryDate);

    showMessage("선택한 인증서 정보를 불러왔습니다.");
}

// 안내 및 오류 메시지 표시
void MainWindow::showMessage(const QString &message, bool error)
{
    messageLabel->setText(message);

    if (error)
        messageLabel->setStyleSheet(
            "color: #dc2626; font-weight: bold;");

    else
        messageLabel->setStyleSheet(
            "color: #15803d; font-weight: bold;");
}
