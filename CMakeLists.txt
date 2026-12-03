cmake_minimum_required(VERSION 3.5...4.0)
project(mymuduo)

set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

# Debug 构建 + 关闭优化 + 调试信息
set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type")
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 强制编译参数：-g 调试符号，-O0 无优化
add_compile_options(-g -O0)

aux_source_directory(. SRC_LIST)
add_library(mymuduo SHARED ${SRC_LIST})
