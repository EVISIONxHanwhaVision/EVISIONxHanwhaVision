#pragma once
#include "schedulestore.h"
#include <QMainWindow>

class QLineEdit;
class QDateTimeEdit;
class QTableWidget;
class QCheckBox;
class QCalendarWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSearchChanged();
    void onRowSelected();

private:
    int selectedId() const;
    void refreshTable();

    ScheduleStore m_store;
    QLineEdit *m_titleEdit;
    QDateTimeEdit *m_startEdit;
    QLineEdit *m_memoEdit;
    QLineEdit *m_searchEdit;
    QCheckBox *m_dateFilter;
    QCalendarWidget *m_calendar;
    QTableWidget *m_table;
};
