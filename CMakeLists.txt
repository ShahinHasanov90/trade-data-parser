cmake_minimum_required(VERSION 3.14)
project(trade_data_parser C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler warnings
add_compile_options(-Wall -Wextra -Wpedantic)

# Source files
set(LIB_SOURCES
    src/csv_parser.c
    src/fixed_parser.c
    src/edifact_parser.c
    src/field.c
    src/mmap_reader.c
    src/writer.c
    src/validate.c
)

# Library
add_library(tdparser STATIC ${LIB_SOURCES})
target_include_directories(tdparser PUBLIC include src)

# Main executable
add_executable(trade-parser src/main.c)
target_link_libraries(trade-parser tdparser)

# Tests
add_executable(run_tests
    tests/test_main.c
    tests/test_csv.c
    tests/test_field.c
    tests/test_validate.c
)
target_link_libraries(run_tests tdparser)
enable_testing()
add_test(NAME unit_tests COMMAND run_tests)

# Benchmark (see `make bench`)
add_executable(gen_trade_csv bench/gen_trade_csv.c)
add_executable(bench_csv bench/bench_csv.c)
target_link_libraries(bench_csv tdparser)
