cmake_minimum_required(VERSION 3.20)
project(myminjson LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(myminjson STATIC
    src/myminjson.h
    src/myminjson.cpp
    src/memorypool.h
    src/memorypool.cpp
 )

target_include_directories(myminjson PUBLIC ${PROJECT_SOURCE_DIR}/src)

add_executable(myminjson_test test/main.cpp )
target_link_libraries(myminjson_test PRIVATE myminjson)

set_target_properties(myminjson_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== JSONTestSuite runner ==========
add_executable(jsontest_runner test/runner.cpp )
target_link_libraries(jsontest_runner PRIVATE myminjson)

set_target_properties(jsontest_runner PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== MemoryPool 调试可执行文件 ==========
add_executable(memorypool_debug test/memorypool_debug.cpp )
target_link_libraries(memorypool_debug PRIVATE myminjson)

set_target_properties(memorypool_debug PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)