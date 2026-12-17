
cmake_minimum_required(VERSION 3.20)

project(ParaCL C CXX)

# --- C++ Standard ---
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

# --- Include Directories ---
include_directories(
    include
    src
    .
)

# --- LLVM ---
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

llvm_map_components_to_libnames(LLVM_LIBS
    Core
)

# --- Main Application Executable ---
add_executable(paracl_app
    src/main.cpp
    src/lexer.cpp
    src/parser.cpp
    src/leaf_nodes.cpp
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

# --- Google Test Framework via FetchContent ---
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# --- Unit Tests Executable ---
add_executable(paracl_tests
    src/lexer.cpp
    src/parser.cpp
    src/leaf_nodes.cpp
    src/codegen_context.cpp
    tests/test_lexer.cpp
    tests/test_parser.cpp
    tests/test_nodes.cpp
)

target_include_directories(paracl_tests SYSTEM PRIVATE
    ${LLVM_INCLUDE_DIRS}
)

target_link_libraries(paracl_tests PRIVATE
    GTest::gtest_main
    ${LLVM_LIBS}
)

add_test(
    NAME ParaCLUnitTests
    COMMAND paracl_tests
)

# --- E2E Integration Tests (Python) ---
find_package(Python3 REQUIRED)

add_test(
    NAME ParaCLE2ETests
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/full_test.py
)

set_tests_properties(ParaCLE2ETests PROPERTIES
    DEPENDS ParaCLUnitTests
)
