#pragma once

#include <QApplication>
#include <QFont>
#include <QFontDatabase>

// 웹(WebAssembly)에서는 PC에 설치된 폰트를 쓸 수 없어서 한글이 네모(□)로 보입니다.
// 웹 빌드일 때만 앱 안에 넣어 둔 나눔고딕을 기본 폰트로 지정합니다.
// 데스크톱(Windows/Mac/Linux) 빌드에서는 아무 일도 하지 않습니다.
//
// 사용법: main()에서 QApplication을 만든 바로 다음 줄에 setupKoreanFont(); 호출
inline void setupKoreanFont()
{
#ifdef EMBED_KOREAN_FONT
    const int id = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/NanumGothic-Regular.ttf"));
    const QStringList families = QFontDatabase::applicationFontFamilies(id);
    if (!families.isEmpty()) {
        QFont font(families.first());
        font.setPointSize(10);
        QApplication::setFont(font);
    } else {
        qWarning("한글 폰트를 불러오지 못했습니다.");
    }
#endif
}
