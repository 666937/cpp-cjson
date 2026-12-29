cmake_minimum_required(VERSION 3.20)
project(myminjson LANGUAGES CXX)

# ========== AddressSanitizer 开关 ==========
# 用法: cmake -S . -B build\asan -DMYJSON_ASAN=ON
option(MYJSON_ASAN "enable AddressSanitizer" OFF)
if(MYJSON_ASAN)
    # 所有 target 统一用静态运行时，exe 不再依赖 asan DLL
    # 注意：必须写在所有 add_library/add_executable 之前才生效
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
	add_compile_options(/utf-8)
endif()
set(MYJSON_POOL_THRESHOLD "65536" CACHE STRING
    "池启用阈值(字节)：65536=默认 | 0=强制全走池(回归测试) | SIZE_MAX=完全关池(基准对比)")


add_library(myminjson STATIC
    src/myminjson.h
    src/myminjson.cpp
    src/memorypool.h
    src/memorypool.cpp
    src/validate.h
    src/validate.cpp     
 "src/sax.h" )

target_include_directories(myminjson PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(myminjson PRIVATE MYJSON_POOL_THRESHOLD=${MYJSON_POOL_THRESHOLD})

if(MYJSON_ASAN)
    # PUBLIC：库和所有链接它的 exe 都启用 ASan 插桩
   if(MSVC)
        target_compile_options(myminjson PUBLIC /fsanitize=address)
    else()
        target_compile_options(myminjson PUBLIC -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(myminjson PUBLIC -fsanitize=address)
    endif()
endif()

add_executable(myminjson_test test/main.cpp  "src/sax.h" )
target_link_libraries(myminjson_test PRIVATE myminjson)

set_target_properties(myminjson_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== JSONTestSuite runner ==========
add_executable(jsontest_runner test/runner.cpp  "src/sax.h" )
target_link_libraries(jsontest_runner PRIVATE myminjson)

set_target_properties(jsontest_runner PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== MemoryPool 调试可执行文件 ==========
add_executable(memorypool_debug test/memorypool_debug.cpp  "src/sax.h" )
target_link_libraries(memorypool_debug PRIVATE myminjson)

set_target_properties(memorypool_debug PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== 解析基准测试（用 Release 构建跑） ==========
add_executable(jsonbench test/bench.cpp  "src/sax.h")
target_link_libraries(jsonbench PRIVATE myminjson)

set_target_properties(jsonbench PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
#=============测试==============
add_executable(sax_bench test/sax_bench.cpp "src/sax.h") 
 target_link_libraries(sax_bench PRIVATE myminjson) 
 set_target_properties(sax_bench PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
#=============reset_test.cpp测试==================
add_executable(reset_test test/reset_test.cpp "src/sax.h")
target_link_libraries(reset_test PRIVATE myminjson)
set_target_properties(reset_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
#=================replace===========
add_executable(replace_test test/replace_test.cpp "src/sax.h")
target_link_libraries(replace_test PRIVATE myminjson)
set_target_properties(replace_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== round-trip consistency test ==========
add_executable(roundtrip test/roundtrip.cpp  "src/sax.h" )
target_link_libraries(roundtrip PRIVATE myminjson)
set_target_properties(roundtrip PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
# ========== CLI ==========
add_executable(jsoncli test/cli.cpp  "src/sax.h" )
target_link_libraries(jsoncli PRIVATE myminjson)
set_target_properties(jsoncli PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin" )

# ========== SAX 测试（独立 target， 新增） ==========
add_executable(sax_test test/sax_text.cpp)
target_link_libraries(sax_test PRIVATE myminjson)
set_target_properties(sax_test PROPERTIES
RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
enable_testing()

add_test(NAME sax_test COMMAND sax_test)
add_test(NAME reset_test COMMAND reset_test)
add_test(NAME replace_test COMMAND replace_test)
