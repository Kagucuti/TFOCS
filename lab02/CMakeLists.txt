cmake_minimum_required(VERSION 3.20)
project(lab02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab02
    main.cpp
    sorting/quick_sort.cpp
    sorting/bucket_sort.cpp
    searching/binary_search.cpp
    searching/interpolation_search.cpp
    data/array_generator.cpp
    benchmark/benchmark.cpp
)

target_include_directories(lab02 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
