cmake_minimum_required(VERSION 3.17.5)

project(placeholder VERSION 1.0.1 DESCRIPTION "placeholder description")

# Setup the basic C++ Compiler flags
if (APPLE)
    message(STATUS "Detecting Apple")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fPIC")
endif (APPLE)

if (UNIX AND NOT APPLE)
    message(STATUS "Detecting UNIX (!Apple)")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic -pthread -fPIC -Wl,--no-as-needed -ldl")


endif ()


add_library(placeholder SHARED
    src/interface/native/posix_filesystem.cpp
    )

target_include_directories(placeholder PRIVATE .)


