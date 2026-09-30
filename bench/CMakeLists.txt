cmake_minimum_required(VERSION 3.14)
project(DSP_Benchmark C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 11)

include(FetchContent)

FetchContent_Declare(
    google_benchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.8.3
)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(google_benchmark)

add_executable(run_bench 
    ../test_bench.cpp 
    ../../test/dft.c 
    ../../test/fft.c
)

target_include_directories(run_bench PRIVATE ../../test)
target_link_libraries(run_bench PRIVATE benchmark::benchmark pthread)