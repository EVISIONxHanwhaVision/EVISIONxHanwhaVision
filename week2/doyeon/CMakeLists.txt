cmake_minimum_required(VERSION 3.19)
project(Philopedia LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(Philopedia
    WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mainwindow.ui
)

target_link_libraries(Philopedia
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS Philopedia
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Philopedia
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# ===== 웹 빌드에서 한글이 보이게 하는 설정 =====
set(EVISION_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../../assignments/_common")
target_include_directories(${PROJECT_NAME} PRIVATE "${EVISION_COMMON}")
if(EMSCRIPTEN)
    set(KOREAN_FONT "${EVISION_COMMON}/fonts/NanumGothic-Regular.ttf")
    set_source_files_properties("${KOREAN_FONT}" PROPERTIES QT_RESOURCE_ALIAS "NanumGothic-Regular.ttf")
    qt_add_resources(${PROJECT_NAME} "korean_font" PREFIX "/fonts" FILES "${KOREAN_FONT}")
    target_compile_definitions(${PROJECT_NAME} PRIVATE EMBED_KOREAN_FONT)
endif()
