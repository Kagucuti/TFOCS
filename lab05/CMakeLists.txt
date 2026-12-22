cmake_minimum_required(VERSION 3.20)
project(lab05 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab05
    src/main.cpp
    src/bplus_tree/BPlusTree.cpp
    src/binomial_heap/BinomialHeap.cpp
    src/benchmarks/TreeBenchmark.cpp
    src/benchmarks/HeapBenchmark.cpp
)

target_include_directories(lab05 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(lab05_tests
    tests/tests.cpp
    src/bplus_tree/BPlusTree.cpp
    src/binomial_heap/BinomialHeap.cpp
)

target_include_directories(lab05_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
