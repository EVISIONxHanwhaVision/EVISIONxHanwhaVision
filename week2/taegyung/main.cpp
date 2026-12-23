#include <QApplication>
#include "KoreanFont.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    //Qt 앱을 준비
    QApplication app(argc, argv);
    setupKoreanFont();

    app.setStyle("Fusion");

    //글꼴, 배경색 정하기
    app.setStyleSheet(R"(
        QWidget { background: #f7f8fc; color: #222; font-size: 13px; }
        QLineEdit, QComboBox, QDateEdit, QSpinBox {
            background: white; border: 1px solid #d8dbe8;
            border-radius: 8px; padding: 6px;
        }
        QPushButton {
            background: #5b67e8; color: white;
            border: none; border-radius: 8px; padding: 8px 18px;
        }
        QPushButton:hover { background: #4652d1; }
        QTableWidget {
            background: white; border: 1px solid #e3e5ef;
            selection-background-color: #e4e7ff; selection-color: #222;
        }
        QHeaderView::section {
            background: #eceefa; border: none; padding: 8px; font-weight: bold;
        }
    )");

    //창을 만들고,
    MainWindow window;
    //창을 보여줌
    window.show();

    //창을 닫을 때까지 클릭과 입력을 기다림
    return app.exec();
}
