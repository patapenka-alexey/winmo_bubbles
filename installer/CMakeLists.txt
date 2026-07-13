cmake_minimum_required(VERSION 3.16)

project(installer VERSION ${PROJECT_VERSION})

set(CMAKE_CURRENT_BINARY_DIR ${PROJECT_BINARY_DIR}/output)

if(WIN32)
    include(${CMAKE_CURRENT_LIST_DIR}/win.cmake)
endif()

if(UNIX)
    include(${CMAKE_CURRENT_LIST_DIR}/unix.cmake)
endif()
