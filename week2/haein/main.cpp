#include "mainwindow.h"
#include <QApplication>
#include "KoreanFont.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    setupKoreanFont();
    MainWindow w;
    w.show();
    return QApplication::exec();
}
