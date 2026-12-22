#pragma once
#include <QMainWindow>
#include <QDateTime>
#include <QList>
#include <QMap>

class QLabel;
class QTimer;

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    struct Step {
        QString text;
        bool checked = false;
    };
    // 과제의 end는 마감 일시, 일정의 end는 종료 일시
    struct Entry {
        bool task = true;
        QString title, subject, memo;
        QDateTime start, end;
        bool completed = false;
        QList<Step> steps;
        bool inProgress() const { return task && !completed; }
        bool overdueAt(const QDateTime &now) const {
            return inProgress() && end.isValid() && end <= now;
        }
        QDate firstVisibleDate() const {
            return task && completed ? end.date() : start.date();
        }
        bool includes(QDate date) const {
            return firstVisibleDate() <= date && date <= end.date();
        }
        QDateTime sortTime() const { return task ? end : start; }
    };
    Ui::MainWindow *ui;
    QList<Entry> entries;
    QString query;
    QDateTime listTime;
    void refresh(int editing = -1, bool newTask = true, QWidget *draft = nullptr);
    void showEditor(int index, bool task);
    void showRow(int index, bool expanded);
    void showDate(QDate date, int editing = -1);
    int deadlinePage = 0;
    int overduePage = 0;
    QMap<int, QLabel *> countdowns;
    void updateSubjects();
    QTimer *deadlineClock = nullptr;
    void updateDeadlines();
    void updateCounts();
    void saveData(); //과제 및 일정 데이터 저장
    void loadData(); //저장된 데이터 불러오기
};
