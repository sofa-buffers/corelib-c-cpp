# Builds the corelib the way a user's project does: as a subdirectory (what
# FetchContent does) or as an installed package. Driven by run.sh.
cmake_minimum_required(VERSION 3.10)

option(CONSUMER_CXX "Build the C++20 wrapper consumer instead of the C one" OFF)
if(CONSUMER_CXX)
    project(sofab_consumer LANGUAGES C CXX)
else()
    project(sofab_consumer LANGUAGES C)
endif()

if(CONSUMER_INSTALLED)
    find_package(sofa-buffers-corelib-c-cpp CONFIG REQUIRED)
else()
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. sofab)
endif()

if(CONSUMER_CXX)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    add_executable(consumer main.cpp)
else()
    add_executable(consumer main.c)
endif()
target_link_libraries(consumer PRIVATE sofa-buffers::corelib)
