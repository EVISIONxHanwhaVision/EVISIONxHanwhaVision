#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QGroupBox>
#include <QBrush>
#include <QColor>
#include <QAbstractItemView>

// 생성자
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // GUI 초기화
    setupInterface();

    // 실습용 초기 센서 데이터
    sensors.push_back({
        "S001", "Coolant Temperature",
        "Temperature", "C", 85, 70, 105
    });

    sensors.push_back({
        "S002", "Tire Pressure",
        "Pressure", "PSI", 32, 30, 35
    });

    sensors.push_back({
        "S003", "Ultrasonic Distance",
        "Distance", "cm", 45, 20, 200
    });

    sensors.push_back({
        "S004", "Battery Voltage",
        "Voltage", "V", 10.2, 12, 14.5
    });

    refreshTable();
}

// 소멸자
MainWindow::~MainWindow()
{
    delete ui;
}

// 프로그램 화면 구성
void MainWindow::setupInterface()
{
    setWindowTitle("Vehicle Sensor Manager");
    resize(1150, 650);

    QWidget *central = centralWidget();

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(16);

    // 프로그램 제목
    QLabel *title = new QLabel("VEHICLE SENSOR MANAGER");

    title->setStyleSheet(
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #E2E8F0;"
        );

    QLabel *subtitle = new QLabel(
        "Vehicle Sensor Monitoring & Data Management"
        );

    subtitle->setStyleSheet("color: #94A3B8;");

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    // 센서 통계 영역
    QHBoxLayout *statisticsLayout = new QHBoxLayout;

    totalLabel = new QLabel;
    normalLabel = new QLabel;
    warningLabel = new QLabel;

    totalLabel->setStyleSheet(
        "background-color: #1E293B;"
        "color: #38BDF8;"
        "padding: 18px;"
        "font-size: 18px;"
        "font-weight: bold;"
        "border-radius: 8px;"
        );

    normalLabel->setStyleSheet(
        "background-color: #1E293B;"
        "color: #34D399;"
        "padding: 18px;"
        "font-size: 18px;"
        "font-weight: bold;"
        "border-radius: 8px;"
        );

    warningLabel->setStyleSheet(
        "background-color: #1E293B;"
        "color: #FB7185;"
        "padding: 18px;"
        "font-size: 18px;"
        "font-weight: bold;"
        "border-radius: 8px;"
        );

    statisticsLayout->addWidget(totalLabel);
    statisticsLayout->addWidget(normalLabel);
    statisticsLayout->addWidget(warningLabel);

    mainLayout->addLayout(statisticsLayout);

    // 입력 영역과 센서 목록 영역
    QHBoxLayout *contentLayout = new QHBoxLayout;

    // 센서 정보 입력 영역
    QGroupBox *inputGroup = new QGroupBox("Sensor Information");
    QVBoxLayout *inputLayout = new QVBoxLayout(inputGroup);
    QFormLayout *formLayout = new QFormLayout;

    idInput = new QLineEdit;
    nameInput = new QLineEdit;
    typeInput = new QComboBox;
    unitInput = new QLineEdit;

    idInput->setPlaceholderText("S005");
    nameInput->setPlaceholderText("Sensor name");
    unitInput->setPlaceholderText("C, V, PSI, cm");

    typeInput->addItems({
        "Temperature",
        "Pressure",
        "Distance",
        "Voltage",
        "Speed",
        "Other"
    });

    valueInput = new QDoubleSpinBox;
    minInput = new QDoubleSpinBox;
    maxInput = new QDoubleSpinBox;

    // 측정값 입력 범위 설정
    for (QDoubleSpinBox *spinBox :
         {valueInput, minInput, maxInput})
    {
        spinBox->setRange(-1000000, 1000000);
        spinBox->setDecimals(3);
    }

    formLayout->addRow("Sensor ID", idInput);
    formLayout->addRow("Sensor Name", nameInput);
    formLayout->addRow("Sensor Type", typeInput);
    formLayout->addRow("Unit", unitInput);
    formLayout->addRow("Value", valueInput);
    formLayout->addRow("Min Value", minInput);
    formLayout->addRow("Max Value", maxInput);

    inputLayout->addLayout(formLayout);

    // 센서 관리 버튼 생성
    QPushButton *addButton = new QPushButton("Add Sensor");
    QPushButton *updateButton = new QPushButton("Update Sensor");
    QPushButton *deleteButton = new QPushButton("Delete Sensor");
    QPushButton *clearButton = new QPushButton("Clear Inputs");

    addButton->setStyleSheet(
        "background-color: #0284C7;"
        "color: white;"
        );

    deleteButton->setStyleSheet(
        "background-color: #BE123C;"
        "color: white;"
        );

    inputLayout->addWidget(addButton);
    inputLayout->addWidget(updateButton);
    inputLayout->addWidget(deleteButton);
    inputLayout->addWidget(clearButton);
    inputLayout->addStretch();

    contentLayout->addWidget(inputGroup, 1);

    // 센서 목록 영역
    QGroupBox *listGroup = new QGroupBox("Sensor List");
    QVBoxLayout *listLayout = new QVBoxLayout(listGroup);
    QHBoxLayout *searchLayout = new QHBoxLayout;

    searchInput = new QLineEdit;

    searchInput->setPlaceholderText(
        "Search by sensor ID or name"
        );

    QPushButton *searchButton = new QPushButton("Search");
    QPushButton *showAllButton = new QPushButton("Show All");

    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchButton);
    searchLayout->addWidget(showAllButton);

    listLayout->addLayout(searchLayout);

    // 센서 데이터를 표시하는 테이블
    sensorTable = new QTableWidget;

    sensorTable->setColumnCount(8);

    sensorTable->setHorizontalHeaderLabels({
        "ID",
        "Name",
        "Type",
        "Value",
        "Unit",
        "Min",
        "Max",
        "Status"
    });

    sensorTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
        );

    sensorTable->setSelectionMode(
        QAbstractItemView::SingleSelection
        );

    sensorTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
        );

    sensorTable->verticalHeader()->setVisible(false);
    sensorTable->setAlternatingRowColors(true);

    // 테이블 열 너비 설정
    QHeaderView *header = sensorTable->horizontalHeader();

    header->setStretchLastSection(false);
    header->setSectionResizeMode(QHeaderView::Interactive);

    sensorTable->setColumnWidth(0, 65);  // ID
    sensorTable->setColumnWidth(1, 170); // Name
    sensorTable->setColumnWidth(2, 110); // Type
    sensorTable->setColumnWidth(3, 65);  // Value
    sensorTable->setColumnWidth(4, 55);  // Unit
    sensorTable->setColumnWidth(5, 55);  // Min
    sensorTable->setColumnWidth(6, 55);  // Max
    sensorTable->setColumnWidth(7, 90);  // Status

    // 남은 공간을 센서 이름 열에 할당
    header->setSectionResizeMode(1, QHeaderView::Stretch);

    listLayout->addWidget(sensorTable);

    contentLayout->addWidget(listGroup, 3);
    mainLayout->addLayout(contentLayout, 1);

    // 작업 결과를 표시하는 안내 영역
    messageLabel = new QLabel("System ready.");
    messageLabel->setWordWrap(true);

    mainLayout->addWidget(messageLabel);

    // 전체 프로그램 스타일 지정
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #0F172A;
            color: #E2E8F0;
            font-size: 13px;
        }

        QGroupBox {
            border: 1px solid #334155;
            border-radius: 8px;
            margin-top: 14px;
            padding: 12px;
            font-weight: bold;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 5px;
            color: #38BDF8;
        }

        QLineEdit, QComboBox, QDoubleSpinBox {
            background-color: #1E293B;
            border: 1px solid #475569;
            border-radius: 5px;
            padding: 7px;
            color: #F1F5F9;
        }

        QPushButton {
            background-color: #334155;
            border: none;
            border-radius: 5px;
            padding: 9px;
            color: white;
        }

        QPushButton:hover {
            border: 1px solid #38BDF8;
        }

        QTableWidget {
            background-color: #1E293B;
            alternate-background-color: #172033;
            gridline-color: #334155;
            border: 1px solid #334155;
            selection-background-color: #1D4ED8;
            selection-color: white;
        }

        QHeaderView::section {
            background-color: #334155;
            color: #F1F5F9;
            padding: 8px;
            border: none;
        }
    )");

    // 버튼 클릭과 기능 연결
    connect(addButton, &QPushButton::clicked,
            this, &MainWindow::addSensor);

    connect(updateButton, &QPushButton::clicked,
            this, &MainWindow::updateSensor);

    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteSensor);

    connect(clearButton, &QPushButton::clicked,
            this, &MainWindow::clearInputs);

    connect(searchButton, &QPushButton::clicked,
            this, &MainWindow::searchSensor);

    connect(searchInput, &QLineEdit::returnPressed,
            this, &MainWindow::searchSensor);

    connect(showAllButton, &QPushButton::clicked,
            this, [this]()
            {
                searchInput->clear();
                refreshTable();
                showMessage("Showing all sensors.");
            });

    // 테이블에서 선택한 센서 정보를 입력창에 표시
    connect(sensorTable,
            &QTableWidget::itemSelectionChanged,
            this, &MainWindow::loadSelectedSensor);
}

// 센서 ID로 벡터 내부 인덱스 찾기
int MainWindow::findSensor(const QString &id) const
{
    for (int i = 0;
         i < static_cast<int>(sensors.size()); i++)
    {
        if (sensors[i].id.compare(
                id, Qt::CaseInsensitive) == 0)
        {
            return i;
        }
    }

    return -1;
}

// 현재 선택된 센서의 인덱스 찾기
int MainWindow::selectedSensorIndex() const
{
    int row = sensorTable->currentRow();

    if (row < 0 || sensorTable->selectedItems().isEmpty())
        return -1;

    QTableWidgetItem *item = sensorTable->item(row, 0);

    if (item == nullptr)
        return -1;

    return findSensor(item->text());
}

// 입력값 확인 및 센서 정보 저장
bool MainWindow::readInput(Sensor &sensor)
{
    sensor.id = idInput->text().trimmed();
    sensor.name = nameInput->text().trimmed();
    sensor.type = typeInput->currentText();
    sensor.unit = unitInput->text().trimmed();

    sensor.value = valueInput->value();
    sensor.minValue = minInput->value();
    sensor.maxValue = maxInput->value();

    // 필수 정보 입력 여부 검사
    if (sensor.id.isEmpty() ||
        sensor.name.isEmpty() ||
        sensor.unit.isEmpty())
    {
        showMessage(
            "Please enter ID, name and unit.", true
            );

        return false;
    }

    // 정상 범위 유효성 검사
    if (sensor.minValue > sensor.maxValue)
    {
        showMessage(
            "Min value cannot exceed max value.", true
            );

        return false;
    }

    return true;
}

// 센서 측정값의 정상 여부 판별
bool MainWindow::isNormal(const Sensor &sensor) const
{
    return sensor.value >= sensor.minValue &&
           sensor.value <= sensor.maxValue;
}

// 새로운 센서 등록
void MainWindow::addSensor()
{
    Sensor sensor;

    if (!readInput(sensor))
        return;

    // 센서 ID 중복 확인
    if (findSensor(sensor.id) != -1)
    {
        showMessage("Sensor ID already exists.", true);
        return;
    }

    sensors.push_back(sensor);

    searchInput->clear();
    refreshTable();
    clearInputs();

    showMessage("Sensor added successfully.");
}

// 기존 센서 정보 수정
void MainWindow::updateSensor()
{
    int index = selectedSensorIndex();

    if (index == -1)
    {
        showMessage("Select a sensor to update.", true);
        return;
    }

    Sensor sensor;

    if (!readInput(sensor))
        return;

    int duplicateIndex = findSensor(sensor.id);

    // 다른 센서와 ID가 중복되는지 확인
    if (duplicateIndex != -1 && duplicateIndex != index)
    {
        showMessage("Sensor ID already exists.", true);
        return;
    }

    sensors[index] = sensor;

    searchInput->clear();
    refreshTable();
    clearInputs();

    showMessage("Sensor updated successfully.");
}

// 선택한 센서 삭제
void MainWindow::deleteSensor()
{
    int index = selectedSensorIndex();

    if (index == -1)
    {
        showMessage("Select a sensor to delete.", true);
        return;
    }

    sensors.erase(sensors.begin() + index);

    refreshTable();
    clearInputs();

    showMessage("Sensor deleted successfully.");
}

// 센서 검색
void MainWindow::searchSensor()
{
    refreshTable();

    if (sensorTable->rowCount() == 0)
    {
        showMessage("No matching sensors found.", true);
    }
    else
    {
        showMessage(
            QString("%1 sensor(s) found.")
                .arg(sensorTable->rowCount())
            );
    }
}

// 센서 목록 갱신
void MainWindow::refreshTable()
{
    QString keyword = searchInput->text().trimmed();

    sensorTable->setRowCount(0);

    for (const Sensor &sensor : sensors)
    {
        // ID 또는 이름에 검색어가 포함되어 있는지 확인
        if (!keyword.isEmpty() &&
            !sensor.id.contains(keyword, Qt::CaseInsensitive) &&
            !sensor.name.contains(keyword, Qt::CaseInsensitive))
        {
            continue;
        }

        int row = sensorTable->rowCount();

        sensorTable->insertRow(row);

        sensorTable->setItem(
            row, 0, new QTableWidgetItem(sensor.id)
            );

        sensorTable->setItem(
            row, 1, new QTableWidgetItem(sensor.name)
            );

        sensorTable->setItem(
            row, 2, new QTableWidgetItem(sensor.type)
            );

        sensorTable->setItem(
            row, 3, new QTableWidgetItem(
                QString::number(sensor.value))
            );

        sensorTable->setItem(
            row, 4, new QTableWidgetItem(sensor.unit)
            );

        sensorTable->setItem(
            row, 5, new QTableWidgetItem(
                QString::number(sensor.minValue))
            );

        sensorTable->setItem(
            row, 6, new QTableWidgetItem(
                QString::number(sensor.maxValue))
            );

        // 측정값에 따른 정상 및 이상 상태 표시
        bool normal = isNormal(sensor);

        QTableWidgetItem *statusItem =
            new QTableWidgetItem(
                normal ? "NORMAL" : "WARNING"
                );

        statusItem->setForeground(
            QBrush(QColor(
                normal ? "#34D399" : "#FB7185"
                ))
            );

        sensorTable->setItem(row, 7, statusItem);
    }

    updateStatistics();
}

// 전체 센서 및 상태별 개수 계산
void MainWindow::updateStatistics()
{
    int normal = 0;
    int warning = 0;

    for (const Sensor &sensor : sensors)
    {
        if (isNormal(sensor))
            normal++;
        else
            warning++;
    }

    totalLabel->setText(
        QString("TOTAL: %1")
            .arg(static_cast<int>(sensors.size()))
        );

    normalLabel->setText(
        QString("NORMAL: %1").arg(normal)
        );

    warningLabel->setText(
        QString("WARNING: %1").arg(warning)
        );
}

// 입력창 초기화
void MainWindow::clearInputs()
{
    idInput->clear();
    nameInput->clear();
    unitInput->clear();

    typeInput->setCurrentIndex(0);

    valueInput->setValue(0);
    minInput->setValue(0);
    maxInput->setValue(0);

    sensorTable->clearSelection();
    idInput->setFocus();
}

// 선택한 센서의 정보를 입력창에 불러오기
void MainWindow::loadSelectedSensor()
{
    int index = selectedSensorIndex();

    if (index == -1)
        return;

    const Sensor &sensor = sensors[index];

    idInput->setText(sensor.id);
    nameInput->setText(sensor.name);
    typeInput->setCurrentText(sensor.type);
    unitInput->setText(sensor.unit);

    valueInput->setValue(sensor.value);
    minInput->setValue(sensor.minValue);
    maxInput->setValue(sensor.maxValue);
}

// 작업 결과 또는 오류 메시지 표시
void MainWindow::showMessage(
    const QString &message, bool error)
{
    messageLabel->setText(message);

    if (error)
    {
        messageLabel->setStyleSheet(
            "color: #FB7185;"
            "padding: 6px;"
            );
    }
    else
    {
        messageLabel->setStyleSheet(
            "color: #34D399;"
            "padding: 6px;"
            );
    }
}