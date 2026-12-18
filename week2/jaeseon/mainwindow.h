#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <vector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QLineEdit;
class QComboBox;
class QDoubleSpinBox;
class QTableWidget;
class QLabel;

// 자동차 센서 정보를 저장하는 구조체
struct Sensor
{
    QString id;
    QString name;
    QString type;
    QString unit;

    double value;
    double minValue;
    double maxValue;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    Ui::MainWindow *ui;

    // 센서 데이터를 저장하는 벡터
    std::vector<Sensor> sensors;

    // 센서 정보 입력창
    QLineEdit *idInput;
    QLineEdit *nameInput;
    QComboBox *typeInput;
    QLineEdit *unitInput;

    QDoubleSpinBox *valueInput;
    QDoubleSpinBox *minInput;
    QDoubleSpinBox *maxInput;

    // 검색창 및 데이터 표시 영역
    QLineEdit *searchInput;
    QTableWidget *sensorTable;

    // 센서 통계 및 안내 메시지
    QLabel *totalLabel;
    QLabel *normalLabel;
    QLabel *warningLabel;
    QLabel *messageLabel;

    // GUI 구성
    void setupInterface();

    // 센서 관리 기능
    void addSensor();
    void updateSensor();
    void deleteSensor();
    void searchSensor();

    // 화면 및 입력 관리
    void refreshTable();
    void updateStatistics();
    void clearInputs();
    void loadSelectedSensor();

    // 데이터 검사 및 조회
    int findSensor(const QString &id) const;
    int selectedSensorIndex() const;
    bool readInput(Sensor &sensor);
    bool isNormal(const Sensor &sensor) const;

    void showMessage(const QString &message,
                     bool error = false);
};

#endif // MAINWINDOW_H