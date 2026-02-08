cmake_minimum_required(VERSION 3.16)
project(set5_a3_hll CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(hll
    src/main.cpp
    src/stream/random_stream_gen.cpp
    src/hash/hash_func_gen.cpp
    src/hll/hyperloglog.cpp
    src/hll/hyperloglog_packed.cpp
)

target_include_directories(hll PRIVATE src)
if (MSVC)
    target_compile_options(hll PRIVATE /O2)
else()
    target_compile_options(hll PRIVATE -O2 -Wall -Wextra -Wpedantic)
endif()
