#include "mainwindow.h"
#include "KoreanFont.h"

#include <QApplication>
#include <QFontDatabase>
#include <QFont>
#include <QDebug>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    setupKoreanFont();

#ifdef Q_OS_WASM
    qDebug() << "Font exists:"
             << QFile::exists(":/fonts/NanumGothic-Regular.ttf");

    int fontId = QFontDatabase::addApplicationFont(
        ":/fonts/NanumGothic-Regular.ttf");

    qDebug() << "Font ID:" << fontId;

    QStringList families =
        QFontDatabase::applicationFontFamilies(fontId);

    qDebug() << "Font families:" << families;

    if (!families.isEmpty()) {
        a.setFont(QFont(families.first(), 9));
    }
#endif

    MainWindow w;
    w.show();

    return a.exec();
}
