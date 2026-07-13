cmake_minimum_required(VERSION 3.16)

project(installer_unix VERSION ${PROJECT_VERSION})

set(WIX_INSTALLER_PLATFORM_NAME "UNIX")

set(CMAKE_CURRENT_BINARY_DIR ${PROJECT_BINARY_DIR}/output)

set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Alexey Potapenko")
set(CPACK_PROJECT_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_FILE_NAME "${EXECUTABLE_NAME}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Match3 game")
set(CPACK_PACKAGE_NAME "${EXECUTABLE_NAME}")
set(CPACK_PACKAGE_VENDOR "GrottansBarn")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md")
set(CPACK_CMAKE_GENERATOR "Unix Makefiles")
set(CPACK_OUTPUT_CONFIG_FILE "${CMAKE_CURRENT_BINARY_DIR}/CPackConfig.cmake")
set(CPACK_SOURCE_OUTPUT_CONFIG_FILE "${CMAKE_CURRENT_BINARY_DIR}/CPackSourceConfig.cmake")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "/opt/WinMoBubbles")
set(CPACK_PACKAGING_INSTALL_PREFIX "/")

set(CPACK_ARCHIVE_COMPONENT_INSTALL OFF)
set(CPACK_GENERATOR "TGZ;DEB")

# Debian packaging configuration
set(CPACK_DEBIAN_PACKAGE_SECTION "games")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libsdl2-2.0-0 (>= 2.0.16)")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION "Match-3 game from Windows Mobile
 A match-3 puzzle game originally developed for Windows Mobile,
 now ported to Linux and Windows.")

set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
    "${CMAKE_CURRENT_LIST_DIR}/postinst"
)

# List of four values that specify what project to install. 
# The four values are: Build directory, Project Name, Project Component, Directory. 
# If omitted, CPack will build an installer that installs everything.
set(CPACK_INSTALL_CMAKE_PROJECTS 
    "${CMAKE_BINARY_DIR}/game;game;ALL;/"
    "${CMAKE_BINARY_DIR}/data;data;ALL;/"
)

set(CPACK_COMPONENTS_ALL
    winmo_bin
    winmo_data
    winmo_desktop
)

include(CPack)

# hotfix SDL2 build problem
add_custom_target(LINK_TARGET
    COMMAND ${CMAKE_COMMAND} -E create_symlink 
        ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/libSDL2-2.0.so.0.16.0 
        ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/SDL2-2.0.16/libSDL2.so
)

# unused by task build
add_custom_target(PACKAGING
    COMMAND cpack
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}/output
        COMMENT "-- Run CPack for UNIX package build (TGZ + DEB)"
)

add_custom_target(installer)

add_dependencies(installer PACKAGING)
