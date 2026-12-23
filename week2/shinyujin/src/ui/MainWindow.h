#pragma once

#include "core/BookStore.h"

#include <QMainWindow>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

// 도서 관리 메인 화면
//  - 위쪽: 검색 (검색 대상 + 키워드 + 대출 상태 필터)
//  - 왼쪽: 도서 목록 표
//  - 오른쪽: 입력 폼과 추가 / 수정 / 삭제 / 새로 입력 버튼
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addBook();
    void updateBook();
    void deleteBook();
    void clearForm();
    void refreshTable();
    void onSelectionChanged();
    void onStatusChanged();

private:
    void buildUi();
    void loadSampleData();
    Book bookFromForm() const;
    void fillForm(const Book &book);
    int selectedId() const;
    void selectRowById(int id);
    void showMessage(const QString &title, const QString &text);

    BookStore m_store;

    // 검색 영역
    QComboBox *m_searchField = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_statusFilter = nullptr;
    QLabel *m_countLabel = nullptr;

    // 목록
    QTableWidget *m_table = nullptr;

    // 입력 폼
    QLineEdit *m_titleEdit = nullptr;
    QLineEdit *m_authorEdit = nullptr;
    QComboBox *m_genreCombo = nullptr;
    QSpinBox *m_yearSpin = nullptr;
    QComboBox *m_statusCombo = nullptr;
    QLineEdit *m_borrowerEdit = nullptr;

    QPushButton *m_addButton = nullptr;
    QPushButton *m_updateButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_clearButton = nullptr;
};
