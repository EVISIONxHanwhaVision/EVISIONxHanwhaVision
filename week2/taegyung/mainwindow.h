#pragma once
#include <QComboBox>
#include <QDateEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QProgressBar>
#include <QSpinBox>
#include <QTableWidget>
#include "cat.h"

//QT의 기본 창을 물려받아서 내 창을 만든다
class MainWindow : public QMainWindow
{
public:
    MainWindow();

private:
    //선택한 줄 번호를 알려줌. 없으면 -1
    int selectedRow() const;

    //-1이면 추가, 아니면 그 줄을 수정
    void save(int row);

    //표, 합계, 게이지, 고양이를 다시 계산
    void refresh();

    //테이블 구성
    QDate month = QDate::currentDate();
    QDateEdit *dateEdit;
    QComboBox *categoryBox;
    QLineEdit *memoEdit, *searchEdit;
    QSpinBox *amountBox;
    QTableWidget *table;
    QLabel *monthLabel, *speechLabel, *totalLabel;
    QProgressBar *gauge;
    Cat *cat;
};