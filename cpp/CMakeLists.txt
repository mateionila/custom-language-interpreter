cmake_minimum_required(VERSION 3.20)

project(custom_language_bytecode_vm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CUSTOM_LANG_VM_ENABLE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)

add_library(custom_lang_vm
    src/lexer.cpp
    src/parser.cpp
    src/value.cpp
    src/chunk.cpp
    src/compiler.cpp
    src/vm.cpp
)

target_include_directories(custom_lang_vm PUBLIC include)
target_compile_options(custom_lang_vm PRIVATE -Wall -Wextra -Wpedantic)

if(CUSTOM_LANG_VM_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(custom_lang_vm PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(custom_lang_vm PUBLIC -fsanitize=address,undefined)
endif()

add_executable(custom_lang src/main.cpp)
target_link_libraries(custom_lang PRIVATE custom_lang_vm)

enable_testing()

add_executable(custom_lang_vm_tests tests/vm_tests.cpp)
target_link_libraries(custom_lang_vm_tests PRIVATE custom_lang_vm)

add_executable(syntax_tests tests/syntax_tests.cpp)
target_link_libraries(syntax_tests PRIVATE custom_lang_vm)

add_executable(semantics_tests tests/semantics_tests.cpp)
target_link_libraries(semantics_tests PRIVATE custom_lang_vm)

add_executable(function_tests tests/function_tests.cpp)
target_link_libraries(function_tests PRIVATE custom_lang_vm)

add_test(NAME custom_lang_vm_tests COMMAND custom_lang_vm_tests)
add_test(NAME syntax_tests COMMAND syntax_tests)
add_test(NAME semantics_tests COMMAND semantics_tests)
add_test(NAME function_tests COMMAND function_tests)
add_test(
    NAME cli_smoke
    COMMAND ${CMAKE_COMMAND}
        -DCUSTOM_LANG_EXECUTABLE=$<TARGET_FILE:custom_lang>
        -DSOURCE_FILE=${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_smoke.lang
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_smoke.cmake
)
