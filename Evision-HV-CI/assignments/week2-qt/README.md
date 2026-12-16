# 2주차 Qt 과제 제출 방법

푸시하면 GitHub Actions가 자동으로 과제를 검사합니다.
**세 가지 검사가 모두 ✅ 이면 제출 완료**이고, 웹 링크가 생겨서 누구나 브라우저에서 바로 실행해 볼 수 있습니다.

| 검사 | 확인하는 것 |
|---|---|
| 제출 규칙 확인 | 브랜치 이름이 규칙에 맞는지, 본인 폴더만 수정했는지 |
| Linux 빌드 | 코드가 컴파일되는지 |
| 웹 빌드 + 배포 | WebAssembly로 빌드되는지 → 성공하면 웹 페이지로 배포 |

- 전체 제출 목록: https://chohyunkang.github.io/Evision-HV/
- 내 과제 주소: `https://chohyunkang.github.io/Evision-HV/week2-qt/본인이름/`

> 📌 **main에 머지하지 않습니다.** 본인 브랜치에 푸시만 하면 됩니다.
> 📌 **마감 판정은 Actions가 실행된 시각(GitHub 서버 기준)으로 합니다.** 커밋 시각이 아닙니다.

---

## 1. 브랜치 만들기 (처음 한 번)

브랜치 이름은 **`week2-qt/본인이름`** 으로 정확히 맞춰 주세요. 본인이름은 영문 소문자로 씁니다 (예: `hyeseon`).

```bash
git checkout main
git pull                          # 최신 main 받기 (CI 설정이 들어 있음)
git checkout -b week2-qt/hyeseon  # 본인 브랜치 만들기
```

## 2. 본인 폴더에 과제 넣기

과제는 반드시 **`assignments/week2-qt/본인이름/`** 폴더 안에 넣어 주세요. 브랜치 이름과 폴더 이름이 같아야 검사가 돌아갑니다.

```
assignments/week2-qt/hyeseon/
├── CMakeLists.txt   ← 필수
├── main.cpp
└── ... (나머지 소스 파일)
```

**새로 만드는 경우:** `assignments/_template/qt-cmake/` 폴더를 통째로 복사해서 시작하세요.

**Qt Creator로 이미 만든 프로젝트가 있는 경우:** 프로젝트 폴더를 본인 폴더로 옮긴 다음 두 군데만 추가하면 됩니다.

① `CMakeLists.txt` 맨 아래에 추가

```cmake
# ===== 웹 빌드에서 한글이 보이게 하는 설정 =====
set(EVISION_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../../_common")
target_include_directories(${PROJECT_NAME} PRIVATE "${EVISION_COMMON}")
if(EMSCRIPTEN)
    set(KOREAN_FONT "${EVISION_COMMON}/fonts/NanumGothic-Regular.ttf")
    set_source_files_properties("${KOREAN_FONT}" PROPERTIES QT_RESOURCE_ALIAS "NanumGothic-Regular.ttf")
    qt_add_resources(${PROJECT_NAME} "korean_font" PREFIX "/fonts" FILES "${KOREAN_FONT}")
    target_compile_definitions(${PROJECT_NAME} PRIVATE EMBED_KOREAN_FONT)
endif()
```

> 실행 파일 이름이 프로젝트 이름과 다르면 `${PROJECT_NAME}` 을 실행 파일 이름으로 바꿔 주세요.

② `main.cpp` 에 추가

```cpp
#include "KoreanFont.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    setupKoreanFont();   // ← QApplication 바로 다음 줄
    ...
}
```

## 3. 커밋하고 푸시하기

```bash
git add assignments/week2-qt/hyeseon
git commit -m "week2 Qt 과제 - hyeseon"
git push -u origin week2-qt/hyeseon
```

## 4. 결과 확인하기

1. 레포의 **Actions** 탭에서 본인 브랜치의 실행 결과를 누릅니다.
2. 세 개 모두 ✅ 이면 제출 완료입니다. **Summary** 에 내 과제 웹 주소가 나옵니다.
3. ❌ 가 뜨면 해당 단계를 눌러 에러 메시지를 보고 고친 다음 **다시 푸시**하면 자동으로 다시 검사합니다.

---

## ⚠️ 주의 사항

- **본인 폴더 밖의 파일은 수정하지 마세요.** 다른 사람 폴더나 `.github/` 를 건드리면 검사에서 떨어집니다.
- **빌드 폴더는 올리지 마세요.** `build/`, `CMakeLists.txt.user` 는 `.gitignore` 로 자동 제외됩니다.
- **CMake 프로젝트만 됩니다.** Qt Creator에서 새 프로젝트를 만들 때 Build system을 **CMake** 로 고르세요. (qmake `.pro` 는 검사 불가)
- **Qt 6.12** 기준으로 검사합니다. 로컬에서 다른 버전을 써도 대부분 괜찮지만, 6.12에 없는 기능은 쓰지 마세요.

### 웹(WebAssembly)에서 안 되는 것들

웹 빌드에서 실패하거나, 빌드는 되는데 웹에서 이상하게 동작하면 아래를 확인하세요. AI에게 물어볼 때도 **"Qt for WebAssembly(싱글스레드)에서 돌아가게 고쳐줘"** 라고 말하면 됩니다.

- **스레드(`QThread`, `std::thread`)** 를 쓰면 안 됩니다. 싱글스레드 빌드입니다.
- **파일 저장/읽기**: 웹에는 PC 파일 시스템이 없어서 새로고침하면 데이터가 사라집니다.
- **`QDialog::exec()`, `QMessageBox::exec()` 같은 모달 대기**는 웹에서 문제가 될 수 있습니다. `open()` + 시그널 방식을 권장합니다.
- **기본 모듈(Core, Gui, Widgets, Network 등) 외의 모듈**(Charts, Multimedia 등)을 쓰고 싶으면 미리 말해 주세요. CI에 추가해야 합니다.
