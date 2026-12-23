#pragma once

#include <QMainWindow>

#include "reservationstore.h"

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addReservation();
    void updateReservation();
    void askRemoveReservation();
    void clearForm();
    void loadSelected();
    void refreshTable();
    void updateFee();

private:
    QWidget *createForm();
    QWidget *createList();
    void addSampleData();

    Reservation readForm() const;
    void showSaved(int id, const QString &message);
    void showMessage(const QString &text, bool isError = false);
    void updateButtons();

    ReservationStore m_store;
    int m_selectedId = 0;   // 0이면 선택된 예약이 없는 상태

    QComboBox *m_space = nullptr;
    QLineEdit *m_customer = nullptr;
    QLineEdit *m_phone = nullptr;
    QDateEdit *m_date = nullptr;
    QComboBox *m_start = nullptr;
    QComboBox *m_end = nullptr;
    QSpinBox *m_people = nullptr;
    QLabel *m_fee = nullptr;
    QLabel *m_message = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_updateButton = nullptr;
    QPushButton *m_removeButton = nullptr;

    QLineEdit *m_search = nullptr;
    QComboBox *m_filter = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_summary = nullptr;
};
