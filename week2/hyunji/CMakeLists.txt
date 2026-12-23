cmake_minimum_required(VERSION 3.19)
project(CertificateManager LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(CertificateManager
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    README.md
)

target_link_libraries(CertificateManager
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS CertificateManager
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET CertificateManager
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# 웹 빌드에서 한글 폰트 지원
set(EVISION_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../../assignments/_common")

if(EXISTS "${EVISION_COMMON}/KoreanFont.h")
    target_include_directories(${PROJECT_NAME} PRIVATE "${EVISION_COMMON}")

    if(EMSCRIPTEN)
        set(KOREAN_FONT "${EVISION_COMMON}/fonts/NanumGothic-Regular.ttf")

        set_source_files_properties("${KOREAN_FONT}"
            PROPERTIES QT_RESOURCE_ALIAS "NanumGothic-Regular.ttf")

        qt_add_resources(${PROJECT_NAME} "korean_font"
            PREFIX "/fonts"
            FILES "${KOREAN_FONT}")

        target_compile_definitions(${PROJECT_NAME}
            PRIVATE EMBED_KOREAN_FONT)
    endif()
elseif(EMSCRIPTEN)
    message(FATAL_ERROR "Korean font support files not found")
endif()