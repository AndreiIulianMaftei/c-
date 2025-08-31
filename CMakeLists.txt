cmake_minimum_required(VERSION 3.20)
project(untitled)

set(CMAKE_CXX_STANDARD 17)

# Main executable
add_executable(untitled main.cpp Table.cpp Command.cpp Table.h Command.h)

# Test executable with Catch2
add_executable(tests
    tests/test_main.cpp
    tests/test_table.cpp
    tests/test_command.cpp
    Table.cpp
    Command.cpp
    Table.h
    Command.h
        tests/test_table.cpp
        input/test_database.txt
)

# Download and include Catch2
include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.4.0
)
FetchContent_MakeAvailable(Catch2)

target_link_libraries(tests PRIVATE Catch2::Catch2WithMain)

# Enable testing
enable_testing()
add_test(NAME unit_tests COMMAND tests)
