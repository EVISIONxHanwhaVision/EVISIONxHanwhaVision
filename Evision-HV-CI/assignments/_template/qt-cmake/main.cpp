#include <QApplication>
#include <QLabel>
#include <QMainWindow>

#include "KoreanFont.h"   // 웹 빌드용 한글 폰트 (assignments/_common/KoreanFont.h)

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setupKoreanFont();    // QApplication 바로 다음에 호출

    QMainWindow window;
    auto *label = new QLabel(QStringLiteral("안녕하세요, Qt!"));
    label->setAlignment(Qt::AlignCenter);
    window.setCentralWidget(label);
    window.resize(400, 300);
    window.setWindowTitle(QStringLiteral("MyQtApp"));
    window.show();

    return app.exec();
}
