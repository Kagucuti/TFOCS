cmake_minimum_required(VERSION 3.20)
project(lab04 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab04
    main.cpp
    BST.cpp
    AVL.cpp
    Benchmark.cpp
)

target_include_directories(lab04 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
