cmake_minimum_required(VERSION 3.28)
project(jesd3c VERSION 0.0.1 DESCRIPTION "JESD3C Reader/Writer")

set(CMAKE_CXX_STANDARD 11)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g3 -Wall")

include_directories(${PROJECT_SOURCE_DIR})
add_executable(jesd3c src/main.cpp
        src/Reader.h
        src/jesd3c.h)
