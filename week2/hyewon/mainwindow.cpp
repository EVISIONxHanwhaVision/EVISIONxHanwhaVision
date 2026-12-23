#include "mainwindow.h"

#include <QLineEdit>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(tr("카메라 장비 관리"));
    resize(720, 520);

    // ---------- 입력 폼 ----------
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText(tr("예: 정문 카메라"));

    m_ipEdit = new QLineEdit;
    m_ipEdit->setPlaceholderText(tr("예: 192.168.0.10"));

    m_locationEdit = new QLineEdit;
    m_locationEdit->setPlaceholderText(tr("예: 1층 로비"));

    m_statusCombo = new QComboBox;
    m_statusCombo->addItems({tr("온라인"), tr("오프라인")});

    auto *formLayout = new QFormLayout;
    formLayout->addRow(tr("이름"), m_nameEdit);
    formLayout->addRow(tr("IP 주소"), m_ipEdit);
    formLayout->addRow(tr("위치"), m_locationEdit);
    formLayout->addRow(tr("상태"), m_statusCombo);

    auto *addBtn = new QPushButton(tr("추가"));
    auto *updateBtn = new QPushButton(tr("수정"));
    auto *deleteBtn = new QPushButton(tr("삭제"));
    auto *clearBtn = new QPushButton(tr("폼 비우기"));

    auto *btnLayout = new QHBoxLayout;
    btnLayout->addWidget(addBtn);
    btnLayout->addWidget(updateBtn);
    btnLayout->addWidget(deleteBtn);
    btnLayout->addWidget(clearBtn);

    auto *formBox = new QGroupBox(tr("장비 정보"));
    auto *formBoxLayout = new QVBoxLayout(formBox);
    formBoxLayout->addLayout(formLayout);
    formBoxLayout->addLayout(btnLayout);

    // ---------- 검색 ----------
    m_searchEdit = new QLineEdit;
    m_searchEdit->setPlaceholderText(tr("이름 / IP / 위치로 검색"));
    m_searchEdit->setClearButtonEnabled(true);

    auto *searchLayout = new QHBoxLayout;
    searchLayout->addWidget(new QLabel(tr("검색")));
    searchLayout->addWidget(m_searchEdit);

    // ---------- 목록(표) ----------
    m_table = new QTableWidget(0, Col_Count);
    m_table->setHorizontalHeaderLabels(
        {tr("이름"), tr("IP 주소"), tr("위치"), tr("상태")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // ---------- 상태 메시지 ----------
    m_statusLabel = new QLabel;
    setStatusMessage(tr("장비 정보를 입력하고 '추가'를 눌러 보세요."));

    // ---------- 전체 배치 ----------
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(formBox);
    mainLayout->addLayout(searchLayout);
    mainLayout->addWidget(m_table, 1);
    mainLayout->addWidget(m_statusLabel);

    // ---------- 시그널 연결 ----------
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(updateBtn, &QPushButton::clicked, this, &MainWindow::onUpdate);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDelete);
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::onClearForm);
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onRowSelected);
    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &MainWindow::onSearch);

    // 예시 데이터 한 건 (바로 동작을 확인할 수 있게)
    m_nameEdit->setText(tr("정문 카메라"));
    m_ipEdit->setText("192.168.0.10");
    m_locationEdit->setText(tr("1층 정문"));
    onAdd();
}

// 이름과 IP는 필수. 비어 있으면 상태줄에 알리고 멈춘다.
bool MainWindow::validateForm()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        setStatusMessage(tr("이름을 입력하세요."), true);
        m_nameEdit->setFocus();
        return false;
    }
    if (m_ipEdit->text().trimmed().isEmpty()) {
        setStatusMessage(tr("IP 주소를 입력하세요."), true);
        m_ipEdit->setFocus();
        return false;
    }
    return true;
}

void MainWindow::onAdd()
{
    if (!validateForm())
        return;

    const int row = m_table->rowCount();
    m_table->insertRow(row);
    m_table->setItem(row, Col_Name, new QTableWidgetItem(m_nameEdit->text().trimmed()));
    m_table->setItem(row, Col_Ip, new QTableWidgetItem(m_ipEdit->text().trimmed()));
    m_table->setItem(row, Col_Location, new QTableWidgetItem(m_locationEdit->text().trimmed()));
    m_table->setItem(row, Col_Status, new QTableWidgetItem(m_statusCombo->currentText()));

    setStatusMessage(tr("추가됨: %1").arg(m_nameEdit->text().trimmed()));
    onClearForm();
}

void MainWindow::onUpdate()
{
    const int row = m_table->currentRow();
    if (row < 0) {
        setStatusMessage(tr("수정할 행을 먼저 선택하세요."), true);
        return;
    }
    if (!validateForm())
        return;

    m_table->item(row, Col_Name)->setText(m_nameEdit->text().trimmed());
    m_table->item(row, Col_Ip)->setText(m_ipEdit->text().trimmed());
    m_table->item(row, Col_Location)->setText(m_locationEdit->text().trimmed());
    m_table->item(row, Col_Status)->setText(m_statusCombo->currentText());

    setStatusMessage(tr("수정됨: %1").arg(m_nameEdit->text().trimmed()));
}

void MainWindow::onDelete()
{
    const int row = m_table->currentRow();
    if (row < 0) {
        setStatusMessage(tr("삭제할 행을 먼저 선택하세요."), true);
        return;
    }
    const QString name = m_table->item(row, Col_Name)->text();

    // 삭제 전에 한 번 더 확인
    auto *box = new QMessageBox(QMessageBox::Question, tr("삭제 확인"),
                                tr("'%1' 장비를 삭제할까요?").arg(name),
                                QMessageBox::Yes | QMessageBox::No, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    connect(box, &QMessageBox::finished, this, [this, row, name](int result) {
        if (result == QMessageBox::Yes) {
            m_table->removeRow(row);
            setStatusMessage(tr("삭제됨: %1").arg(name));
            onClearForm();
        }
    });
    box->open();
}

void MainWindow::onClearForm()
{
    m_nameEdit->clear();
    m_ipEdit->clear();
    m_locationEdit->clear();
    m_statusCombo->setCurrentIndex(0);
}

// 선택한 행의 값을 폼으로 옮겨, 바로 수정할 수 있게 한다.
void MainWindow::onRowSelected()
{
    const int row = m_table->currentRow();
    if (row < 0)
        return;
    m_nameEdit->setText(m_table->item(row, Col_Name)->text());
    m_ipEdit->setText(m_table->item(row, Col_Ip)->text());
    m_locationEdit->setText(m_table->item(row, Col_Location)->text());
    const int idx = m_statusCombo->findText(m_table->item(row, Col_Status)->text());
    if (idx >= 0)
        m_statusCombo->setCurrentIndex(idx);
}

// 검색어가 이름/IP/위치 중 하나라도 들어있으면 그 행을 보여준다.
void MainWindow::onSearch(const QString &text)
{
    const QString needle = text.trimmed();
    int shown = 0;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        bool match = needle.isEmpty();
        if (!match) {
            for (int col : {Col_Name, Col_Ip, Col_Location}) {
                if (m_table->item(row, col)->text().contains(needle, Qt::CaseInsensitive)) {
                    match = true;
                    break;
                }
            }
        }
        m_table->setRowHidden(row, !match);
        if (match)
            ++shown;
    }
    setStatusMessage(tr("검색 결과: %1건").arg(shown));
}

void MainWindow::setStatusMessage(const QString &msg, bool isError)
{
    m_statusLabel->setText(msg);
    m_statusLabel->setStyleSheet(isError ? "color: #c0392b;" : "color: #555;");
}
