
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QDate>
#include <QVector>
#include <QLineEdit>
#include <QDateEdit>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>

// 인증서 정보를 저장하는 구조체
struct Certificate
{
    QString id;       // 인증서 ID
    QString domain;   // 도메인
    QString issuer;   // 발급 기관
    QDate expiryDate; // 만료일
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    // 인증서 데이터를 저장하는 벡터
    QVector<Certificate> certificates;

    // 데이터 입력 위젯
    QLineEdit *idInput;
    QLineEdit *domainInput;
    QLineEdit *issuerInput;
    QDateEdit *expiryInput;
    QLineEdit *searchInput;

    // 인증서 목록 테이블
    QTableWidget *certificateTable;

    // 상태별 인증서 개수 표시
    QLabel *totalLabel;
    QLabel *validLabel;
    QLabel *warningLabel;
    QLabel *expiredLabel;
    QLabel *messageLabel;

    // GUI 구성 함수
    void setupInterface();

    // 인증서 관리 함수
    void addCertificate();
    void editCertificate();
    void deleteCertificate();
    void searchCertificate();
    void showAllCertificates();
    void sortCertificates();

    // 보조 함수
    void updateTable(const QString &keyword = QString());
    void updateStatistics();
    void clearInputs();
    void loadSelectedCertificate();
    int findCertificate(const QString &id) const;
    QString getStatus(const QDate &expiryDate) const;
    void showMessage(const QString &message, bool error = false);

    QString selectedId;
};

#endif // MAINWINDOW_H
