cmake_minimum_required(VERSION 3.16)

project(installer VERSION ${PROJECT_VERSION})

set(CMAKE_CURRENT_BINARY_DIR ${PROJECT_BINARY_DIR}/output)

if(WIN32)
    include(${CMAKE_CURRENT_LIST_DIR}/win.cmake)
endif()

if(UNIX AND NOT ANDROID)
    include(${CMAKE_CURRENT_LIST_DIR}/unix.cmake)
endif()

if(ANDROID)
    include(${CMAKE_CURRENT_LIST_DIR}/android.cmake)
endif()
