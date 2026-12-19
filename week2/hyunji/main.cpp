#include "mainwindow.h"
#include <QApplication>

#ifdef EMBED_KOREAN_FONT
#include "KoreanFont.h"
#endif

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 웹 환경에서 한글 폰트 설정
#ifdef EMBED_KOREAN_FONT
    setupKoreanFont();
#endif

    MainWindow w;
    w.show();

    return a.exec();
}