cmake_minimum_required(VERSION 3.20)

project(custom_language_bytecode_vm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LOXVM_ENABLE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)

add_library(loxvm
    src/lexer.cpp
    src/parser.cpp
    src/value.cpp
    src/chunk.cpp
    src/compiler.cpp
    src/vm.cpp
)

target_include_directories(loxvm PUBLIC include)
target_compile_options(loxvm PRIVATE -Wall -Wextra -Wpedantic)

if(LOXVM_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(loxvm PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(loxvm PUBLIC -fsanitize=address,undefined)
endif()

add_executable(lox src/main.cpp)
target_link_libraries(lox PRIVATE loxvm)

enable_testing()

add_executable(loxvm_tests tests/vm_tests.cpp)
target_link_libraries(loxvm_tests PRIVATE loxvm)

add_test(NAME loxvm_tests COMMAND loxvm_tests)
add_test(
    NAME cli_smoke
    COMMAND ${CMAKE_COMMAND}
        -DLOX_EXECUTABLE=$<TARGET_FILE:lox>
        -DSOURCE_FILE=${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_smoke.lox
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_smoke.cmake
)
