cmake_minimum_required(VERSION 3.21)
project(OopLab01 VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
# Qt 6.8 добавляет старый AGL, которого нет в новых macOS SDK.
# Для этого Widgets-приложения достаточно стандартной зависимости OpenGL.
if(APPLE AND Qt6_VERSION VERSION_LESS 6.9 AND TARGET WrapOpenGL::WrapOpenGL)
    set_property(TARGET WrapOpenGL::WrapOpenGL PROPERTY
        INTERFACE_LINK_LIBRARIES OpenGL::GL)
endif()
add_executable(oop_lab01 MACOSX_BUNDLE
    main.cpp mainwindow.cpp mainwindow.h mainwindow.ui eventarea.cpp eventarea.h)
target_link_libraries(oop_lab01 PRIVATE Qt6::Widgets)
if(MSVC)
    target_compile_options(oop_lab01 PRIVATE /W4 /utf-8)
else()
    target_compile_options(oop_lab01 PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    add_executable(lab01_tests tests.cpp mainwindow.cpp mainwindow.h
        mainwindow.ui eventarea.cpp eventarea.h)
    target_link_libraries(lab01_tests PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME lab01_tests COMMAND lab01_tests -platform offscreen)
endif()
