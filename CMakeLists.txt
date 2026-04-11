cmake_minimum_required(VERSION 3.20)
project(heart_a_mari VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(HEART_A_MARI_BUILD_TESTS "Build unit tests" ON)

include(CTest)

set(HEART_A_MARI_PUBLIC_HEADERS
    include/heart_a_mari/types.hpp
    include/heart_a_mari/config.hpp
    include/heart_a_mari/palette.hpp
    include/heart_a_mari/mesh_builder.hpp
    include/heart_a_mari/simulator.hpp
    include/heart_a_mari/renderer_gl.hpp
    include/heart_a_mari/engine.hpp)

set(HEART_A_MARI_SOURCES
    src/core/config.cpp
    src/core/palette.cpp
    src/core/mesh_builder.cpp
    src/core/simulator.cpp
    src/core/renderer_gl.cpp
    src/core/engine.cpp)

add_library(heart_a_mari_core STATIC
    ${HEART_A_MARI_PUBLIC_HEADERS}
    ${HEART_A_MARI_SOURCES})

target_include_directories(heart_a_mari_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_compile_definitions(heart_a_mari_core
    PRIVATE
        $<$<PLATFORM_ID:Darwin>:GL_SILENCE_DEPRECATION>)

if(APPLE)
    find_library(OPENGL_FRAMEWORK OpenGL REQUIRED)
    target_link_libraries(heart_a_mari_core PUBLIC ${OPENGL_FRAMEWORK})
elseif(WIN32)
    target_link_libraries(heart_a_mari_core PUBLIC opengl32)
elseif(UNIX)
    find_package(OpenGL REQUIRED)
    target_link_libraries(heart_a_mari_core PUBLIC OpenGL::GL)
endif()

if(APPLE)
    enable_language(OBJCXX)
    add_library(heart-a-mari MODULE
        src/platform/macos/HeartAMariSaver.h
        src/platform/macos/HeartAMariSaver.mm)
    set_target_properties(heart-a-mari PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION saver
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/resources/macos/Info.plist.in
        OUTPUT_NAME "heart-a-mari"
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/dist
        PREFIX "")
    target_link_libraries(heart-a-mari
        PRIVATE
            heart_a_mari_core
            "-framework ScreenSaver"
            "-framework Cocoa"
            "-framework OpenGL")
    target_compile_definitions(heart-a-mari PRIVATE GL_SILENCE_DEPRECATION)
    install(TARGETS heart-a-mari
        BUNDLE DESTINATION .
        LIBRARY DESTINATION .)
elseif(WIN32)
    add_executable(heart-a-mari WIN32
        src/platform/windows/main.cpp
        src/platform/windows/resource.h
        src/platform/windows/resources.rc
        src/platform/windows/screensaver.def)
    set_target_properties(heart-a-mari PROPERTIES SUFFIX ".scr")
    target_link_libraries(heart-a-mari PRIVATE heart_a_mari_core Scrnsave comdlg32 advapi32 gdi32 user32)
    install(TARGETS heart-a-mari
        RUNTIME DESTINATION .)
elseif(UNIX)
    find_package(X11 REQUIRED)
    add_executable(heart-a-mari
        src/platform/linux/main.cpp)
    target_link_libraries(heart-a-mari PRIVATE heart_a_mari_core X11::X11)
    install(TARGETS heart-a-mari
        RUNTIME DESTINATION bin)
endif()

if(BUILD_TESTING AND HEART_A_MARI_BUILD_TESTS)
    add_executable(heart-a-mari-tests tests/test_main.cpp)
    target_link_libraries(heart-a-mari-tests PRIVATE heart_a_mari_core)
    add_test(NAME heart-a-mari-tests COMMAND heart-a-mari-tests)
endif()
