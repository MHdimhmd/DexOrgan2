cmake_minimum_required(VERSION 3.21)
project(DexOrgan VERSION 2.0.0 LANGUAGES CXX)
if(WIN32)
    enable_language(RC)
endif()

option(DEXORGAN_BUILD_GUI "Build the Qt 6 desktop interface" ON)
option(DEXORGAN_REQUIRE_GUI "Fail configuration if the requested desktop GUI cannot be built" ${WIN32})
option(DEXORGAN_BUILD_TESTS "Build the core test suite" ON)
option(DEXORGAN_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)

add_library(dexorgan_core
    src/core/file_scanner.cpp
    src/core/rule_engine.cpp
    src/core/organizer.cpp
    src/core/history_store.cpp
    src/core/desktop_paths.cpp
    src/core/icon_catalog.cpp
)
target_include_directories(dexorgan_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(dexorgan_core PUBLIC SQLite::SQLite3)
target_compile_definitions(dexorgan_core PUBLIC DEXORGAN_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(dexorgan_core PRIVATE /W4 /permissive- /EHsc)
    target_compile_definitions(dexorgan_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    target_compile_options(dexorgan_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DEXORGAN_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(dexorgan_core PRIVATE /WX)
    else()
        target_compile_options(dexorgan_core PRIVATE -Werror)
    endif()
endif()

add_executable(dexorgan_cli src/app/cli_main.cpp)
target_link_libraries(dexorgan_cli PRIVATE dexorgan_core)

if(DEXORGAN_BUILD_GUI)
    if(DEXORGAN_REQUIRE_GUI)
        find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)
    else()
        find_package(Qt6 6.4 COMPONENTS Widgets QUIET)
    endif()
    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTOUIC ON)
        set(CMAKE_AUTORCC ON)
        add_executable(DexOrgan WIN32
            src/app/gui_main.cpp
            assets/logo/dexorgan.rc
            src/ui/main_window.cpp
            src/ui/main_window.hpp
            src/ui/glass_surface.cpp
            src/ui/glass_surface.hpp
        )
        target_link_libraries(DexOrgan PRIVATE dexorgan_core Qt6::Widgets)
        target_include_directories(DexOrgan PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/ui)
        if(WIN32)
            target_link_libraries(DexOrgan PRIVATE dwmapi shell32 ole32 uuid)
            target_compile_definitions(DexOrgan PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
            if(MSVC)
                target_compile_options(DexOrgan PRIVATE /W4 /permissive- /EHsc)
            else()
                target_compile_options(DexOrgan PRIVATE -Wall -Wextra -Wpedantic)
            endif()
        endif()
        install(TARGETS DexOrgan RUNTIME DESTINATION .)
    elseif(DEXORGAN_REQUIRE_GUI)
        message(FATAL_ERROR "DexOrgan GUI is required but Qt 6 Widgets 6.4+ was not found. Set CMAKE_PREFIX_PATH to your Qt MSVC x64 installation.")
    else()
        message(WARNING "Qt 6 Widgets was not found. The native GUI target is skipped; dexorgan_core and dexorgan_cli remain buildable.")
    endif()
endif()

if(DEXORGAN_BUILD_TESTS)
    enable_testing()
    add_executable(dexorgan_tests tests/core_tests.cpp)
    target_link_libraries(dexorgan_tests PRIVATE dexorgan_core)
    add_test(NAME DexOrgan.Core COMMAND dexorgan_tests)
endif()

install(TARGETS dexorgan_core dexorgan_cli)
install(DIRECTORY assets config docs DESTINATION .)

if(MINGW)
    target_link_options(dexorgan_cli PRIVATE -municode)
endif()
