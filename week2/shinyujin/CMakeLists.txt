cmake_minimum_required(VERSION 3.16)

project(LibraryManager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows(MSVC)에서 한글 문자열이 깨지지 않게 UTF-8로 읽기 (MinGW/GCC는 기본 UTF-8)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
qt_standard_project_setup()

# ---------------------------------------------------------------
# 핵심 로직(도서 데이터 관리): UI와 분리해서 테스트에서도 사용
# ---------------------------------------------------------------
qt_add_library(book_core STATIC
    src/core/Book.h
    src/core/BookStore.h src/core/BookStore.cpp
)
target_include_directories(book_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(book_core PUBLIC Qt6::Core)

# ---------------------------------------------------------------
# 실행 파일 (Qt Widgets GUI)
# ---------------------------------------------------------------
qt_add_executable(${PROJECT_NAME}
    src/main.cpp
    src/ui/MainWindow.h src/ui/MainWindow.cpp
)
target_link_libraries(${PROJECT_NAME} PRIVATE book_core Qt6::Widgets)

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

# ---------------------------------------------------------------
# 단위 테스트 (웹 빌드에서는 제외, Qt Test 모듈이 있을 때만)
# ---------------------------------------------------------------
if(NOT EMSCRIPTEN)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(TARGET Qt6::Test)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()

# ===== 아래 블록은 지우지 마세요: 웹 빌드에서 한글이 보이게 하는 설정 =====
set(EVISION_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../../assignments/_common")  # week2/이름/ 기준 경로
target_include_directories(${PROJECT_NAME} PRIVATE "${EVISION_COMMON}")
if(EMSCRIPTEN)
    set(KOREAN_FONT "${EVISION_COMMON}/fonts/NanumGothic-Regular.ttf")
    set_source_files_properties("${KOREAN_FONT}" PROPERTIES QT_RESOURCE_ALIAS "NanumGothic-Regular.ttf")
    qt_add_resources(${PROJECT_NAME} "korean_font" PREFIX "/fonts" FILES "${KOREAN_FONT}")
    target_compile_definitions(${PROJECT_NAME} PRIVATE EMBED_KOREAN_FONT)
endif()
# ==========================================================================
