cmake_minimum_required(VERSION 3.14)
project(log_analyzer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)
include_directories(include)

add_executable(log_analyzer src/main.cpp)
target_link_libraries(log_analyzer Threads::Threads)

add_executable(parser_tests tests/parser_tests.cpp)
target_link_libraries(parser_tests Threads::Threads)

enable_testing()
add_test(NAME parser_tests COMMAND parser_tests)
