#include <QApplication>
#include "src/ui/mainwindow.h"
#include "KoreanFont.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 웹 빌드용 한글 폰트 설정
    setupKoreanFont();

    // 메인 화면 생성
    MainWindow window;

    // 프로그램 제목 설정
    window.setWindowTitle("StudyPlanner");

    // 프로그램 창 크기 설정
    window.resize(1100, 700);

    // 화면 표시
    window.show();

    return app.exec();
}
