#include "mainwindow.h"
#include "KoreanFont.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setupKoreanFont();   // 웹 빌드에서 한글이 □ 로 보이지 않게

    MainWindow w;
    w.show();
    return app.exec();
}
