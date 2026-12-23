cmake_minimum_required(VERSION 3.16)

# 프로젝트 이름은 자유롭게 바꿔도 됩니다 (실행 파일 이름이 됨)
project(SpaceRental VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows(MSVC)에서 한글 문자열이 깨지지 않게 UTF-8로 읽기
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 다른 Qt 모듈을 쓰면 여기에 추가 (예: Network, Sql)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

# 소스 파일을 추가하면 여기에 적어 주세요
qt_add_executable(${PROJECT_NAME}
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/reservation.h
    src/reservationstore.cpp
    src/reservationstore.h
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

# 테스트는 필요할 때만 빌드: cmake -DBUILD_APP_TESTS=ON
option(BUILD_APP_TESTS "Build tests" OFF)
if(BUILD_APP_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    qt_add_executable(test_app
        tests/test_app.cpp
        src/mainwindow.cpp
        src/mainwindow.h
        src/reservationstore.cpp
    )
    target_include_directories(test_app PRIVATE src)
    target_link_libraries(test_app PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME test_app COMMAND test_app)
endif()
