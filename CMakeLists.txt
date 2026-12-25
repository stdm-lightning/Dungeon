cmake_minimum_required(VERSION 3.16)
project(task3_immutable_array LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MINGW)
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

add_executable(task3_immutable_array
    main.cpp
    immutable_array.cpp
    immutable_array.h
)
