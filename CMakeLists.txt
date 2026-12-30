
cmake_minimum_required(VERSION 3.20)

project(ParaCL C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

include_directories(
    include
    src
    .
)

# LLVM backend

# LLVM backend: automatic discovery

# If LLVM_DIR was not explicitly provided, try to locate llvm-config.
if(NOT LLVM_DIR)
    # Homebrew installation on macOS
    if(APPLE)
        find_program(HOMEBREW_EXECUTABLE brew)

        if(HOMEBREW_EXECUTABLE)
            execute_process(
                COMMAND ${HOMEBREW_EXECUTABLE} --prefix llvm
                OUTPUT_VARIABLE HOMEBREW_LLVM_PREFIX
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
        endif()
    endif()

    find_program(LLVM_CONFIG_EXECUTABLE
        NAMES
            llvm-config
            llvm-config-23
            llvm-config-22
            llvm-config-21
            llvm-config-20
            llvm-config-19
        HINTS
            "${HOMEBREW_LLVM_PREFIX}/bin"
    )

    if(LLVM_CONFIG_EXECUTABLE)
        execute_process(
            COMMAND ${LLVM_CONFIG_EXECUTABLE} --cmakedir
            OUTPUT_VARIABLE LLVM_CMAKE_DIR
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )

        set(LLVM_DIR "${LLVM_CMAKE_DIR}" CACHE PATH "LLVM CMake directory")
    endif()
endif()

find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")


message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

llvm_map_components_to_libnames(LLVM_LIBS
    Core
)

# Application
add_executable(paracl_app
    src/main.cpp
    src/lexer.cpp
    src/parser.cpp
    src/codegen_context.cpp
    src/code_generator.cpp
)

target_include_directories(paracl_app SYSTEM PRIVATE
    ${LLVM_INCLUDE_DIRS}
)

target_compile_definitions(paracl_app PRIVATE
    ${LLVM_DEFINITIONS}
)

target_link_libraries(paracl_app PRIVATE
    ${LLVM_LIBS}
)

# Google Test
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Unit tests: frontend, AST nodes, and LLVM IR generation
add_executable(paracl_tests
    src/lexer.cpp
    src/parser.cpp
    src/codegen_context.cpp
    tests/test_lexer.cpp
    tests/test_parser.cpp
    tests/test_node.cpp
    tests/test_nodes.cpp
    tests/test_leaf_nodes.cpp
    tests/test_operator_nodes.cpp
    tests/test_control_nodes.cpp
    tests/test_llvm.cpp
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    foreach(LLVM_INCLUDE_DIR ${LLVM_INCLUDE_DIRS})
        target_compile_options(paracl_tests PRIVATE
            "-idirafter${LLVM_INCLUDE_DIR}"
        )
    endforeach()
else()
    target_include_directories(paracl_tests SYSTEM PRIVATE
        ${LLVM_INCLUDE_DIRS}
    )
endif()

target_compile_definitions(paracl_tests PRIVATE
    ${LLVM_DEFINITIONS}
)

target_link_libraries(paracl_tests PRIVATE
    GTest::gtest_main
    ${LLVM_LIBS}
)

add_test(
    NAME ParaCLUnitTests
    COMMAND paracl_tests
)

# LLVM clang is used by E2E tests to compile generated output.ll.
find_package(Python3 REQUIRED COMPONENTS Interpreter)


find_program(LLVM_CLANG_EXECUTABLE
    NAMES
        clang-23
        clang-22
        clang-21
        clang-20
        clang-19
        clang
    HINTS "${LLVM_TOOLS_BINARY_DIR}"
    REQUIRED
)

message(STATUS "Using LLVM clang: ${LLVM_CLANG_EXECUTABLE}")


add_test(
    NAME ParaCLLLVME2ETests
    COMMAND
        ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/full_test.py
        --app $<TARGET_FILE:paracl_app>
        --clang ${LLVM_CLANG_EXECUTABLE}
)

set_tests_properties(ParaCLLLVME2ETests PROPERTIES
    DEPENDS ParaCLUnitTests
    TIMEOUT 120
)
