#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Number Guessing Game");

    connect(ui->lineEdit, &QLineEdit::returnPressed,
            this, &MainWindow::on_btnCheck_clicked);

    newGame();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::newGame()
{
    answer = QRandomGenerator::global()->bounded(1, 101);
    count = 0;
    ui->labelResult->setText("Guess the Numbers from 1 to 100!");
    ui->lineEdit->clear();
    ui->lineEdit->setEnabled(true);
    ui->btnCheck->setEnabled(true);
    ui->lineEdit->setFocus();
}

void MainWindow::on_btnCheck_clicked()
{
    bool ok;
    int guess = ui->lineEdit->text().toInt(&ok);

    if (!ok || guess < 1 || guess > 100) {
        ui->labelResult->setText("Type the numbers between 1 to 100.");
        return;
    }

    count++;

    if (guess < answer) {
        ui->labelResult->setText(QString("It's bigger than %1! (UP) - try %2").arg(guess).arg(count));
    } else if (guess > answer) {
        ui->labelResult->setText(QString("It's smaller than %1! (DOWN) - try %2").arg(guess).arg(count));
    } else {
        ui->labelResult->setText(QString("Corret! You got it correct in %1 tries!").arg(count));
        ui->lineEdit->setEnabled(false);
        ui->btnCheck->setEnabled(false);
    }

    ui->lineEdit->clear();
    ui->lineEdit->setFocus();
}

void MainWindow::on_btnReset_clicked()
{
    newGame();
}