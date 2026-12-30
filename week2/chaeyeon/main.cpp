#include "mainwindow.h"
#include "KoreanFont.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    setupKoreanFont();

    MainWindow w;
    w.show();

    return QApplication::exec();
}