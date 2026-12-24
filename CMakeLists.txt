cmake_minimum_required(VERSION 3.20)
project(sudoku VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SUDOKU_WERROR "Treat compiler warnings as errors" OFF)

if(MSVC)
    add_compile_options(/W4 /permissive- $<$<BOOL:${SUDOKU_WERROR}>:/WX>)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion
                        $<$<BOOL:${SUDOKU_WERROR}>:-Werror>)
endif()

add_library(sudoku_core src/board.cpp src/solver.cpp src/generator.cpp)
target_include_directories(sudoku_core PUBLIC include)

add_executable(sudoku_cli src/main.cpp)
set_target_properties(sudoku_cli PROPERTIES OUTPUT_NAME sudoku)
target_link_libraries(sudoku_cli PRIVATE sudoku_core)

add_executable(sudoku_bench bench/bench.cpp)
target_link_libraries(sudoku_bench PRIVATE sudoku_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(sudoku_tests tests/test_sudoku.cpp)
    target_link_libraries(sudoku_tests PRIVATE sudoku_core)
    add_test(NAME unit COMMAND sudoku_tests)

    add_test(NAME cli_help COMMAND sudoku_cli --help)
    add_test(NAME cli_generate COMMAND sudoku_cli generate --difficulty hard --seed 42)
    set_tests_properties(cli_generate PROPERTIES PASS_REGULAR_EXPRESSION "clues: 26")
    add_test(NAME cli_solve COMMAND sudoku_cli solve
        53..7....6..195....98....6.8...6...34..8.3..17...2...6.6....28....419..5....8..79)
    set_tests_properties(cli_solve PROPERTIES PASS_REGULAR_EXPRESSION
        "solution: 534678912672195348198342567859761423426853791713924856961537284287419635345286179")

    add_test(NAME cli_rejects_short_puzzle COMMAND sudoku_cli solve 123)
    add_test(NAME cli_rejects_bad_seed COMMAND sudoku_cli generate --seed -1)
    add_test(NAME cli_rejects_unknown_command COMMAND sudoku_cli frobnicate)
    set_tests_properties(cli_rejects_short_puzzle cli_rejects_bad_seed cli_rejects_unknown_command
        PROPERTIES WILL_FAIL TRUE)
endif()
