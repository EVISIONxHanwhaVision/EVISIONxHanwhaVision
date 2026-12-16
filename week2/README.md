# [2주차] Qt 스터디

Qt는 C++ 기반의 GUI 프레임워크로, 임베디드 장비의 화면을 만들 때 많이 쓰입니다.
이후 라즈베리파이 단계에서 센서 값이나 카메라 영상을 화면에 띄울 때도 Qt를 활용할 예정이라, 이번 주에 기본기를 잡고 갑니다.

지난주에 공부한 C++을 바탕으로 **데이터 관리 프로그램을 직접 만들고**, 실제 협업처럼 **GitHub에 올려 자동 검사(CI)까지 통과**시키는 것이 목표입니다.

- 📊 제출 현황: https://evisionxhanwhavision.github.io/EVISIONxHanwhaVision/
- ⏰ 마감: **[MM/DD(요일) HH:MM]** — Actions 검사가 **통과한 시각(GitHub 서버 기준)** 으로 판정합니다

---

## 1. 환경 세팅

Qt 설치에 생각보다 시간이 걸리니 먼저 해 두세요. 참고: [[Qt] Qt 기본과 개발 환경](https://velog.io/@ebing/Qt-Qt-%EA%B8%B0%EB%B3%B8%EA%B3%BC-%EA%B0%9C%EB%B0%9C-%ED%99%98%EA%B2%BD)

- Qt Online Installer로 **Qt 6.12**, Qt Creator, CMake, Ninja 설치
- Windows는 **MinGW 64-bit** 도 함께 체크
- 설치 경로와 프로젝트 경로에 **한글·공백이 없게**
- 새 프로젝트를 만들 때 Build system은 반드시 **CMake** (qmake `.pro` 는 검사 불가)

## 2. 프로그램 만들기

**주제는 자유**입니다. 필수 조건은 두 가지예요.

- **Qt Widgets** 기반 GUI 프로그램
- 데이터 **입력 · 수정 · 삭제 · 검색** 기능을 모두 포함

예시 (각 폴더의 코드와 웹 데모를 참고하세요)

| 주제 | 코드 | 웹에서 실행 |
|---|---|---|
| 계좌 관리 | [week2/hyeseon](hyeseon) | [실행](https://evisionxhanwhavision.github.io/EVISIONxHanwhaVision/week2/hyeseon/) |
| 고객 관리 | week2/seongeun | [실행](https://evisionxhanwhavision.github.io/EVISIONxHanwhaVision/week2/seongeun/) |
| 미니 게임 | week2/soojin | [실행](https://evisionxhanwhavision.github.io/EVISIONxHanwhaVision/week2/soojin/) |
| 일정 관리 | [week2/chohyun](chohyun) | [실행](https://evisionxhanwhavision.github.io/EVISIONxHanwhaVision/week2-qt/chohyun/) |

처음부터 시작한다면 [`assignments/_template/qt-cmake`](../assignments/_template/qt-cmake) 를 복사해서 쓰면 됩니다.

## 3. GitHub에 제출하기

### ① 내 브랜치 만들기

브랜치 이름은 **`week2-qt/영문이름`** 입니다. 이름이 겹치면 성까지 붙여 주세요. (예: `week2-qt/seongeun`, `week2-qt/leeseongeun`)

```bash
git checkout main
git pull
git checkout -b week2-qt/영문이름
```

### ② 내 폴더에 과제 넣기

과제는 **레포 최상위의 `week2/영문이름/`** 폴더에 넣습니다. 브랜치 이름의 영문이름과 폴더 이름이 같아야 검사가 돌아갑니다.

```
week2/영문이름/
├── CMakeLists.txt   ← 필수
├── src/             ← 소스 코드 (폴더 구성은 자유)
├── resources/       ← 아이콘·폰트 등 (있으면)
├── tests/           ← 테스트 (있으면)
└── README.md        ← 내 프로그램 소개 (선택, 폴더를 열면 GitHub에 표시됨)
```

**기준은 "CMakeLists.txt가 불러오는 파일은 전부 넣고, 나머지는 빼기"** 입니다. 프로젝트 폴더를 통째로 끌어다 넣지 말고 필요한 것만 골라 넣어 주세요.

> ❌ 넣으면 안 되는 것: `.git`(숨김 폴더) · `.qtcreator` · `build` · `.github`
> `git add` 할 때 `warning: adding embedded git repository` 가 뜨면 `.git` 이 들어간 것이니 커밋하지 말고 물어봐 주세요.

### ③ 푸시하고 검사 결과 확인

```bash
git add week2/영문이름
git commit -m "week2 Qt 과제 - 영문이름"
git push -u origin week2-qt/영문이름
```

레포의 **Actions** 탭에서 내 브랜치 실행 결과를 확인합니다. 아래 세 개가 모두 ✅ 이면 통과이고, **Summary** 에 내 과제의 웹 주소가 나옵니다.

| 검사 | 확인하는 것 |
|---|---|
| 제출 규칙 확인 | 브랜치 이름이 맞는지, `week2/영문이름/` 밖의 파일을 건드리지 않았는지 |
| Linux 빌드 | 코드가 컴파일되는지 |
| 웹 빌드 + 배포 | WebAssembly로 빌드되는지 → 성공하면 웹 페이지로 배포 |

❌ 가 뜨면 해당 단계를 눌러 에러를 확인하고, 고쳐서 **같은 브랜치에 다시 푸시**하면 자동으로 재검사됩니다.

### ④ PR 올리기

검사가 모두 통과한 것을 확인한 뒤, GitHub 레포 페이지에서 **main으로 Pull Request** 를 올려 주세요.

- **직접 머지하지 마세요.** 머지는 마감 후 운영진이 일괄 처리합니다.
- 머지가 늦어도 괜찮습니다. 제출 판정은 **검사 통과 시각** 기준입니다.

---

## 자주 막히는 것

### 웹에서 한글이 네모(□)로 보여요

웹(WebAssembly)에서는 PC 폰트를 쓸 수 없어서 폰트를 앱에 넣어야 합니다. 두 군데만 추가하세요.

`CMakeLists.txt` 맨 아래:

```cmake
# ===== 웹 빌드에서 한글이 보이게 하는 설정 =====
set(EVISION_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../../assignments/_common")
target_include_directories(${PROJECT_NAME} PRIVATE "${EVISION_COMMON}")
if(EMSCRIPTEN)
    set(KOREAN_FONT "${EVISION_COMMON}/fonts/NanumGothic-Regular.ttf")
    set_source_files_properties("${KOREAN_FONT}" PROPERTIES QT_RESOURCE_ALIAS "NanumGothic-Regular.ttf")
    qt_add_resources(${PROJECT_NAME} "korean_font" PREFIX "/fonts" FILES "${KOREAN_FONT}")
    target_compile_definitions(${PROJECT_NAME} PRIVATE EMBED_KOREAN_FONT)
endif()
```

> 실행 파일 이름이 프로젝트 이름과 다르면 `${PROJECT_NAME}` 을 실행 파일 이름으로 바꿔 주세요.

`main.cpp`:

```cpp
#include "KoreanFont.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    setupKoreanFont();   // ← QApplication 바로 다음 줄
    ...
}
```

### 웹 빌드만 실패해요

웹 빌드는 싱글스레드이고 PC 파일 시스템이 없어서 아래 기능은 쓰지 않는 게 좋습니다.
AI에게 물어볼 때는 **"Qt for WebAssembly(싱글스레드)에서 돌아가게 고쳐줘"** 라고 하면 됩니다.

- 스레드(`QThread`, `std::thread`)
- 파일 저장/읽기 (웹에서는 새로고침하면 데이터가 사라짐)
- `QDialog::exec()`, `QMessageBox::exec()` 같은 모달 대기 → `open()` + 시그널 방식 권장
- 기본 모듈(Core, Gui, Widgets, Network) 외의 모듈 (Charts, Multimedia 등이 필요하면 운영진에게 먼저 알려 주세요)

### 커밋할 때 이상한 편집기 화면(Vim)이 떠요

`Esc` → `:wq` → `Enter` 를 누르면 저장하고 빠져나옵니다. 다음부터 메모장이 뜨게 하려면:

```bash
git config --global core.editor notepad
```

---

## 규칙

- `week2/영문이름/` **밖의 파일**(특히 `.github` 폴더)을 수정하지 말아주세요.
- 막히면 에러 화면을 캡처해서 PM에게 물어봐 주세요!
