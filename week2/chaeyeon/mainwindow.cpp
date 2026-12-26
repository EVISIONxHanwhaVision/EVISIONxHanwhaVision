#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QColor>
#include <QBrush>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_addButton_clicked()
{
    QString name = ui->nameEdit->text().trimmed();
    QString system = ui->systemEdit->text().trimmed();
    QString severity = ui->severityCombo->currentText();
    QString status = ui->statusCombo->currentText();

    if (name.isEmpty() || system.isEmpty()) {
        statusBar()->showMessage("입력 항목을 확인해 주세요.", 3000);
        return;
    }

    int row = ui->tableWidget->rowCount();

    ui->tableWidget->insertRow(row);
    ui->tableWidget->setItem(row, 0, new QTableWidgetItem(name));
    ui->tableWidget->setItem(row, 1, new QTableWidgetItem(system));
    ui->tableWidget->setItem(row, 2, new QTableWidgetItem(severity));
    ui->tableWidget->setItem(row, 3, new QTableWidgetItem(status));

    setSeverityColor(row);

    ui->nameEdit->clear();
    ui->systemEdit->clear();

    statusBar()->showMessage("등록되었습니다.", 3000);
}

void MainWindow::on_tableWidget_cellClicked(int row, int column)
{
    ui->nameEdit->setText(ui->tableWidget->item(row, 0)->text());
    ui->systemEdit->setText(ui->tableWidget->item(row, 1)->text());
    ui->severityCombo->setCurrentText(ui->tableWidget->item(row, 2)->text());
    ui->statusCombo->setCurrentText(ui->tableWidget->item(row, 3)->text());
}

void MainWindow::on_editButton_clicked()
{
    int row = ui->tableWidget->currentRow();

    if (row == -1) {
        statusBar()->showMessage("수정할 항목을 선택해 주세요.", 3000);
        return;
    }

    if (ui->nameEdit->text().trimmed().isEmpty() ||
        ui->systemEdit->text().trimmed().isEmpty()) {
        statusBar()->showMessage("입력 항목을 확인해 주세요.", 3000);
        return;
    }

    ui->tableWidget->item(row, 0)->setText(ui->nameEdit->text().trimmed());
    ui->tableWidget->item(row, 1)->setText(ui->systemEdit->text().trimmed());
    ui->tableWidget->item(row, 2)->setText(ui->severityCombo->currentText());
    ui->tableWidget->item(row, 3)->setText(ui->statusCombo->currentText());

    setSeverityColor(row);

    statusBar()->showMessage("수정되었습니다.", 3000);
}

void MainWindow::on_deleteButton_clicked()
{
    int row = ui->tableWidget->currentRow();

    if (row == -1) {
        statusBar()->showMessage("삭제할 항목을 선택해 주세요.", 3000);
        return;
    }

    ui->tableWidget->removeRow(row);

    ui->nameEdit->clear();
    ui->systemEdit->clear();
    ui->severityCombo->setCurrentIndex(0);
    ui->statusCombo->setCurrentIndex(0);

    statusBar()->showMessage("삭제되었습니다.", 3000);
}

void MainWindow::on_searchButton_clicked()
{
    QString keyword = ui->searchEdit->text().trimmed();

    ui->tableWidget->clearSelection();
    ui->tableWidget->setCurrentCell(-1, -1);

    for (int row = 0; row < ui->tableWidget->rowCount(); row++) {
        QString name = ui->tableWidget->item(row, 0)->text();
        QString system = ui->tableWidget->item(row, 1)->text();

        bool matched = name.contains(keyword, Qt::CaseInsensitive)
                       || system.contains(keyword, Qt::CaseInsensitive);

        ui->tableWidget->setRowHidden(row, !matched);
    }
}

void MainWindow::setSeverityColor(int row)
{
    QTableWidgetItem *item = ui->tableWidget->item(row, 2);

    if (item->text() == "High") {
        item->setForeground(QBrush(QColor("#C62828")));
    }
    else if (item->text() == "Medium") {
        item->setForeground(QBrush(QColor("#E28A00")));
    }
    else {
        item->setForeground(QBrush(QColor("#2E7D32")));
    }
}