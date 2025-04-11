cmake_minimum_required(VERSION 3.17.5)

option(WITH_DEBUG_LOG "print debug statements" OFF)

project(placeholder VERSION 1.0.1 DESCRIPTION "placeholder description")

include(FetchContent)


# Setup the basic C++ Compiler flags
if (APPLE)
    message(STATUS "Detecting Apple")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fPIC")
endif (APPLE)

if (UNIX AND NOT APPLE)
    message(STATUS "Detecting UNIX (!Apple)")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic -shared -pthread -fPIC -Wl,--no-as-needed -ldl")
endif ()

if (WITH_DEBUG_LOG)
    add_definitions(-DDEBUG)
endif()

add_library(placeholder SHARED
    src/interface/native/posix_filesystem.cpp
    src/interface/passthrough/passthrough_handler.cpp
    src/logging/logger.cpp
    src/persistance_manager/persistance_manager.cpp
    src/worker/worker.cpp
    src/persistance_manager/persistance_stratagies/persist_on_all_neighbours/persist_on_all_neighbours.cpp
    src/persistance_manager/persistance_stratagies/persistance_stratagies.cpp
    )


#==============================================yaml-cpp===========================================

FetchContent_Declare(
  yaml-cpp
  GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
  # GIT_TAG yaml-cpp-0.6.3 # Can be a tag (yaml-cpp-x.x.x), a commit hash, or a branch name (master)
)
FetchContent_MakeAvailable(yaml-cpp)

target_link_libraries(placeholder PUBLIC yaml-cpp::yaml-cpp) # The library or executable that require yaml-cpp library

#==============================================yaml-cpp===========================================


target_include_directories(placeholder PRIVATE .)

