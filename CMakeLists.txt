cmake_minimum_required(VERSION 3.22)
project(ccalc VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GUI "Build the Raylib GUI application/library" ON)
option(BUILD_TESTS "Build the unit test suite" ON)

add_library(ccalc_warnings INTERFACE)
if(MSVC)
    target_compile_options(ccalc_warnings INTERFACE /W4)
else()
    target_compile_options(ccalc_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Core pure C++20 expression & calculator engine (Raylib-free)
add_library(ccalc_core STATIC
    src/engine.cpp
)
target_include_directories(ccalc_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(ccalc_core PRIVATE ccalc_warnings)

if(BUILD_GUI)
    if(ANDROID)
        add_library(ccalc SHARED
            src/main.cpp
            src/ui.cpp
        )
        target_compile_definitions(ccalc PRIVATE PLATFORM_ANDROID)

        find_library(LOG_LIB log REQUIRED)
        find_library(ANDROID_LIB android REQUIRED)
        find_library(GLESV2_LIB GLESv2 REQUIRED)
        find_library(EGL_LIB EGL REQUIRED)

        find_package(raylib QUIET)
        if(TARGET raylib)
            set(CCALC_RAYLIB_TARGET raylib)
        else()
            find_library(RAYLIB_LIB raylib REQUIRED)
            set(CCALC_RAYLIB_TARGET ${RAYLIB_LIB})
        endif()

        target_link_libraries(ccalc
            PRIVATE
                ccalc_core
                ccalc_warnings
                ${CCALC_RAYLIB_TARGET}
                ${LOG_LIB}
                ${ANDROID_LIB}
                ${GLESV2_LIB}
                ${EGL_LIB}
        )
    else()
        find_package(raylib 5.5 QUIET)
        if(TARGET raylib)
            set(CCALC_RAYLIB_TARGET raylib)
        else()
            find_package(PkgConfig REQUIRED)
            pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)
            set(CCALC_RAYLIB_TARGET PkgConfig::RAYLIB)
        endif()

        add_executable(ccalc
            src/main.cpp
            src/ui.cpp
        )
        target_link_libraries(ccalc
            PRIVATE
                ccalc_core
                ccalc_warnings
                ${CCALC_RAYLIB_TARGET}
        )
    endif()
endif()

include(CTest)
if(BUILD_TESTS AND BUILD_TESTING)
    add_executable(ccalc_tests
        tests/test_engine.cpp
    )
    target_link_libraries(ccalc_tests
        PRIVATE
            ccalc_core
            ccalc_warnings
    )
    add_test(NAME ccalc_tests COMMAND ccalc_tests)
endif()
