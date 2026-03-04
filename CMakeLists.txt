cmake_minimum_required(VERSION 3.10)
project(Lab4_Threading)

set(CMAKE_CXX_STANDARD 17)

# Основная программа
add_executable(lab4
    main.cpp
    task1.cpp
    task2.cpp
    task3.cpp
)

# Бенчмарки (требуется Google Benchmark)
option(BUILD_BENCHMARKS "Build benchmarks" OFF)

if(BUILD_BENCHMARKS)
    find_package(benchmark REQUIRED)
    add_executable(benchmark_task1 benchmark_task1.cpp)
    target_link_libraries(benchmark_task1 benchmark::benchmark)
endif()
