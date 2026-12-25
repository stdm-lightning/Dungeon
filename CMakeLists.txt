cmake_minimum_required(VERSION 4.3)
project(dynamic_array_project C)

set(CMAKE_C_STANDARD 11)

include_directories(.)

add_executable(dynamic_array_project
        dynamic_array.c
        dynamic_array.h
        main.c)
