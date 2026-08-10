cmake_minimum_required(VERSION 3.20)
project(myminjson LANGUAGES CXX)

# ========== 修改这里：C++20 ==========
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(myminjson STATIC
    src/myminjson.h
    src/myminjson.cpp
)

target_include_directories(myminjson PUBLIC ${PROJECT_SOURCE_DIR}/src)

add_executable(myminjson_test test/main.cpp)
target_link_libraries(myminjson_test PRIVATE myminjson)

set_target_properties(myminjson_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)