#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QTableWidget>
#include <QPushButton>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QLineEdit *nameInput;
    QLineEdit *phoneInput;
    QLineEdit *searchInput;
    QTableWidget *table;

    void addContact();
    void editContact();
    void deleteContact();
    void searchContact();
    void showAll();
    void selectContact();
};

#endif