cmake_minimum_required(VERSION 3.10...3.31 FATAL_ERROR)

option(BUILD_DOC_OPTION "Build Docs" OFF)
option(BUILD_INSTALLER_OPTION "Build installer" OFF)

if(ANDROID)
    message(STATUS "=== Android Build ===")
    message(STATUS "Required: NDK 27.0.12077973")
    message(STATUS "Install via SDK Manager:")
    message(STATUS "  sdkmanager --install \"ndk;27.0.12077973\"")
    message(STATUS "Or set ANDROID_NDK_HOME to your NDK path")
elseif(UNIX AND NOT APPLE)
    message(STATUS "=== Linux Build ===")
    message(STATUS "Required dependencies:")
    message(STATUS "  Debian/Ubuntu: sudo apt install libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev")
    message(STATUS "  Fedora:        sudo dnf install SDL2-devel SDL2_image-devel SDL2_mixer-devel")
    message(STATUS "  Arch:          sudo pacman -S sdl2 sdl2_image sdl2_mixer")
elseif(WIN32)
    message(STATUS "=== Windows Build ===")
    message(STATUS "SDL2 is bundled in thirdparty/SDL2-2.0.16")
endif()

set(VIDEO_WAYLAND OFF CACHE BOOL "" FORCE)

if(NOT UNIX AND NOT WIN32 AND NOT ANDROID)
    message(FATAL_ERROR "Unsupported operation system detected")
endif()

set(GAME_NAME WinMoBubbles)
if(NOT ANDROID)
    set(EXECUTABLE_NAME "${GAME_NAME}")
else()
    set(EXECUTABLE_NAME "main")
endif()
set(ENGINE_LIB_NAME engine)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# set version
include(${CMAKE_CURRENT_LIST_DIR}/version/version.cmake)

project(${GAME_NAME} 
            DESCRIPTION "Match-3 game from Windows Mobile"
            VERSION ${PROJECT_VERSION} 
            LANGUAGES CXX)

set(GAME_INSTALL_PATH "/home/games/${GAME_NAME}") #${CMAKE_INSTALL_BINDIR}/${GAME_NAME}  # GNU /bin folder

if(NOT ANDROID)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/libs")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/libs")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/libs")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/libs")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin")
endif()

set(CMAKE_MODULE_PATH "${CMAKE_BINARY_DIR}" ${CMAKE_MODULE_PATH})

# configure build
set(CMAKE_SUPPRESS_REGENERATION true)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
add_definitions( -D_CRT_SECURE_NO_WARNINGS )

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    message(STATUS "Added parallel build arguments to CMAKE_CXX_FLAGS: ${CMAKE_CXX_FLAGS}")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /MP")
    message(STATUS "Added parallel build arguments to CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -stdlib=libc++")
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fPIC")

# turn off cmake extentions
if(NOT CMAKE_CXX_EXTENSIONS)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/thirdparty/SDL2-2.0.16)
include_directories(${CMAKE_CURRENT_LIST_DIR}/thirdparty/SDL2-2.0.16/include)

if(ANDROID)
    target_compile_options(SDL2 PRIVATE -Wno-error=declaration-after-statement)
    target_compile_options(SDL2-static PRIVATE -Wno-error=declaration-after-statement)
    target_compile_options(SDL2 PRIVATE
        -include ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/sdl2_android_compat.h)
    target_compile_options(SDL2-static PRIVATE
        -include ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/sdl2_android_compat.h)
endif()

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/utils)
include_directories(${CMAKE_CURRENT_LIST_DIR}/utils/include)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/engine)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/data)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/game)

# Docs build as an option and set it to ON by default
if(BUILD_DOC_OPTION AND NOT ANDROID)
    message(STATUS "Docs build started")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/docs)
endif()

# installer build as an option and set it to ON by default
if(BUILD_INSTALLER_OPTION)
    message(STATUS "Installer build started")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/installer)
endif()
