#include <QApplication>

#include "KoreanFont.h"   // 웹 빌드용 한글 폰트 (assignments/_common/KoreanFont.h)
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setupKoreanFont();    // QApplication 바로 다음에 호출

    MainWindow window;
    window.show();

    return app.exec();
}
