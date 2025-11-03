cmake_minimum_required(VERSION 3.17.5)

option(WITH_DEBUG_LOG "print debug statements" OFF)
option(WITH_NATIVE_WRITE "do native operations" OFF)

project(placeholder VERSION 1.0.1 DESCRIPTION "placeholder description")

list(APPEND CMAKE_PREFIX_PATH $ENV{INSTALL_DIR})

message(STATUS "Install directory: $ENV{INSTALL_DIR}")

# Setup the basic C++ Compiler flags
if (APPLE)
    message(STATUS "Detecting Apple")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fPIC")
endif (APPLE)

if (UNIX AND NOT APPLE)
    message(STATUS "Detecting UNIX (!Apple)")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -pthread -fPIC -Wl,--no-as-needed -ldl -fpermissive")

endif ()

if (WITH_DEBUG_LOG)
    add_definitions(-DDEBUG)
endif()
if (LOG_BYTES)
    add_definitions(-DLOG_BYTES)
endif()
if (WITH_NATIVE_WRITE)
    add_definitions(-DDO_NATIVE_OPERATION)
endif()

add_library(${CMAKE_PROJECT_NAME} SHARED
    src/interface/native/posix_filesystem.cpp
    src/interface/passthrough/passthrough_handler_strategy.cpp
    src/interface/passthrough/passthrough_handler_strategies/simple_passthrough.cpp
    src/interface/passthrough/passthrough_handler_strategies/optimized_passthrough.cpp
    src/interface/passthrough/passthrough_handler_strategies/analysis_passthrough.cpp
    src/logging/logger.cpp
    src/operation_counter/operation_counter.cpp
    src/persistance_manager/persistance_manager.cpp
    src/worker/worker.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_all_neighbours.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_neighbours_synch.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_all_neighbours_asynch.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_next_neighbour.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/persist_pfs.cpp
    src/persistance_manager/persistance_strategy/persistance_strategies/sharded_persist.cpp
    src/mercury/mercury_engine.cpp
    src/storage_hierarchy/storage_hierarchy.cpp
    src/mercury/persistance_RPC.cpp
    src/mercury/close_fd_on_target_RPC.cpp
    src/checkpoint_info/checkpoint_info.cpp
)

add_executable(separate_files
    src/utils/separate_files.cpp
)

add_executable(separate_files_sharded
    src/utils/separate_files_sharded.cpp
)

add_executable(unshard
    src/utils/unshard.cpp
)

find_package(
    mercury REQUIRED
    PATHS
    $ENV{INSTALL_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/local
)

target_link_libraries(
    ${CMAKE_PROJECT_NAME}
    mercury
)


target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE .)

