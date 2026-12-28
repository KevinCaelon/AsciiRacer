cmake_minimum_required(VERSION 4.3)
project(AsciiRacer_tests LANGUAGES CXX)
enable_testing()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

find_package(GTest QUIET)

if (NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.17.0
            GIT_SHALLOW TRUE
    )
    set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

set(GAME_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Game implementation files without src/main.cpp so tests link cleanly
# against GTest::gtest_main and never start the interactive game loop.
set(GAME_SOURCES
        ${GAME_DIR}/src/cars.cpp
        ${GAME_DIR}/src/environment.cpp
        ${GAME_DIR}/src/render.cpp
        ${GAME_DIR}/src/terminal.cpp
)

add_executable(
        AsciiRacer_tests
        ${GAME_SOURCES}
        test_terminal.cpp
        test_cars.cpp
        test_environment.cpp
        test_render.cpp
        test_game_data.cpp
)

target_include_directories(AsciiRacer_tests PRIVATE ${GAME_DIR}/src)

if (MSVC)
    target_compile_options(AsciiRacer_tests PRIVATE /utf-8)
endif()

target_link_libraries(AsciiRacer_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(AsciiRacer_tests)
