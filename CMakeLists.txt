cmake_minimum_required(VERSION 3.14)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(SudokuConsoleGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(ftxui URL https://github.com/ArthurSonzogni/FTXUI/archive/refs/tags/v5.0.0.zip)
FetchContent_MakeAvailable(ftxui)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

add_executable(sudoku_game main.cpp)
target_link_libraries(sudoku_game PRIVATE ftxui::screen ftxui::component ftxui::dom)

enable_testing()
add_executable(test_runner tests.cpp)
target_compile_definitions(test_runner PRIVATE BUILD_TESTS)
target_link_libraries(test_runner PRIVATE ftxui::screen ftxui::component ftxui::dom)

add_test(NAME AllTests COMMAND test_runner)