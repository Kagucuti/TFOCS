cmake_minimum_required(VERSION 3.20)
project(lab03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab03
    main.cpp
    HashTable.cpp
)

target_include_directories(lab03 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
