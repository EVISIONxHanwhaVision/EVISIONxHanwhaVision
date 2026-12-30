#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_addButton_clicked();
    void on_tableWidget_cellClicked(int row, int column);
    void on_editButton_clicked();
    void on_deleteButton_clicked();
    void on_searchButton_clicked();

private:
    Ui::MainWindow *ui;
    void setSeverityColor(int row);
};

#endif // MAINWINDOW_H