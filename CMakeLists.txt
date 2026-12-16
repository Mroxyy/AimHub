cmake_minimum_required(VERSION 3.16)
project(aimhub LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Prevent Windows.h min/max macros from breaking std::min/std::max.
add_compile_definitions(NOMINMAX)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    # Tek dosyalık dagitim: libgcc, libstdc++, winpthread ve UCRT'yi exe'ye gom.
    add_link_options(-static -static-libgcc -static-libstdc++)
endif()

set(AIMHUB_SOURCES
    src/Config.cpp
    src/Stats.cpp
    ui/Renderer.cpp
    src/Modes.cpp
    src/Props.cpp
    src/Player.cpp
    src/World3D.cpp
    ui/App.cpp
    src/CrosshairCode.cpp
    src/Clipboard.cpp
)

add_library(aimhub_core STATIC ${AIMHUB_SOURCES})
target_include_directories(aimhub_core PUBLIC src ui)
target_link_libraries(aimhub_core PUBLIC user32 gdi32 d2d1 dwrite winmm)

add_executable(aimhub WIN32 src/main.cpp ui/resources.rc)
target_link_libraries(aimhub PRIVATE aimhub_core)

add_executable(aimhub_tests tests/test_logic.cpp)
target_link_libraries(aimhub_tests PRIVATE aimhub_core)
if(MSVC)
    target_compile_options(aimhub_tests PRIVATE /UNDEBUG)
else()
    target_compile_options(aimhub_tests PRIVATE -UNDEBUG)
endif()

enable_testing()
add_test(NAME aimhub_logic COMMAND aimhub_tests)
