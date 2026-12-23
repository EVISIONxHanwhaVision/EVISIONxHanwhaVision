#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QLineEdit;
class QComboBox;
class QTableWidget;
class QLabel;

// 카메라 장비 관리 프로그램의 메인 화면.
// 장비 목록을 표로 보여주고, 입력/수정/삭제/검색 기능을 담는다.
class MainWindow : public QWidget
{
    Q_OBJECT   // 시그널/슬롯을 쓰기 위한 매크로

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAdd();              // 폼의 내용을 새 장비로 추가
    void onUpdate();           // 선택한 장비를 폼 내용으로 수정
    void onDelete();           // 선택한 장비를 삭제
    void onClearForm();        // 입력 폼 비우기
    void onRowSelected();      // 표에서 행을 고르면 폼에 채워 넣기
    void onSearch(const QString &text);  // 검색어로 표를 거르기

private:
    bool validateForm();       // 입력값이 올바른지 검사
    void setStatusMessage(const QString &msg, bool isError = false);

    // --- 입력 폼 위젯 ---
    QLineEdit *m_nameEdit;
    QLineEdit *m_ipEdit;
    QLineEdit *m_locationEdit;
    QComboBox *m_statusCombo;

    // --- 목록/검색/버튼 ---
    QTableWidget *m_table;
    QLineEdit *m_searchEdit;
    QLabel *m_statusLabel;

    enum Column { Col_Name = 0, Col_Ip, Col_Location, Col_Status, Col_Count };
};

#endif // MAINWINDOW_H
