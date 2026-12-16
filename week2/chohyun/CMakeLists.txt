cmake_minimum_required(VERSION 3.16)

project(ScheduleManager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows(MSVC)에서 한글 문자열이 깨지지 않게 UTF-8로 읽기
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(${PROJECT_NAME}
    src/main.cpp
    src/schedule.h
    src/schedulestore.h
    src/schedulestore.cpp
    src/mainwindow.h
    src/mainwindow.cpp
)
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets)

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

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
