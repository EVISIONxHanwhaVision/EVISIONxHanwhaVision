#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QVector>

#include <functional>

QT_BEGIN_NAMESPACE
namespace Ui{
class MainWindow;
}
QT_END_NAMESPACE

//철학 개념 데이터구조
struct Concept{
    int id;
    QString name;
    QString englishName;
    QString category;
    QString philosopher;
    QString definition;
    QString question;
    QString relatedConcepts;
};

class MainWindow : public QMainWindow{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    QVector<Concept> concepts;

    void refreshList();
    void showDetail();

    void addConcept();
    void editConcept();
    void deleteConcept();

    void openConceptDialog(
    Concept c,
    bool isEdit,
    std::function<void(Concept)> onSaved
    );

    void showMessage(const QString &title, const QString &message);

    void saveConcepts();
    bool loadConcepts();
};

#endif // MAINWINDOW_H
