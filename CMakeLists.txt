cmake_minimum_required(VERSION 3.10)
project(CacheSimulator)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 包含目录
include_directories(include)

# 添加可执行文件
add_executable(cache_simulator
    src/Cache.cpp
    main.cpp
)

# 设置编译器标志
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cache_simulator PRIVATE -Wall -Wextra -O2)
endif()

# 安装目标（可选）
install(TARGETS cache_simulator DESTINATION bin)