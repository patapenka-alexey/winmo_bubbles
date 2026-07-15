cmake_minimum_required(VERSION 3.16)

project(WinMoBubbles)

if(NOT SDL2_SRC_DIR)
    set(SDL2_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../thirdparty/SDL2-2.0.16)
endif()
add_subdirectory(${SDL2_SRC_DIR} SDL2_${ANDROID_ABI})

target_compile_options(SDL2 PRIVATE -Wno-error=declaration-after-statement)
target_compile_options(SDL2-static PRIVATE -Wno-error=declaration-after-statement)
target_compile_options(SDL2 PRIVATE
    -include ${CMAKE_CURRENT_SOURCE_DIR}/../thirdparty/sdl2_android_compat.h)
target_compile_options(SDL2-static PRIVATE
    -include ${CMAKE_CURRENT_SOURCE_DIR}/../thirdparty/sdl2_android_compat.h)

add_library(game SHARED
    ## game
    ../game/main.cxx
    ../game/game.hxx
    ../game/game.cxx
    ../game/global_variables.hxx
    ../game/global_variables.cxx
    ## game components
    ../game/components/block.hxx
    ../game/components/block.cxx
    ../game/components/field.hxx
    ../game/components/field.cxx
    ../game/components/counter.hxx
    ../game/components/counter.cxx
    ../game/components/progress_desk.hxx
    ../game/components/progress_desk.cxx
    ../game/components/number.hxx
    ../game/components/number.cxx
    ## game states
    ../game/states/select_mode_state.hxx
    ../game/states/select_mode_state.cxx
    ../game/states/classic_state.hxx
    ../game/states/classic_state.cxx
    ../game/states/extreme_state.hxx
    ../game/states/extreme_state.cxx
    ../game/states/level_complete_state.hxx
    ../game/states/level_complete_state.cxx
    ../game/states/game_over_state.hxx
    ../game/states/game_over_state.cxx
    ## engine
    ../engine/engine.cxx
    ../engine/color.cxx
    ../engine/sound_buffer.cxx
    ../engine/random_generator.cxx
    ../engine/math_structures.cxx
    ../engine/texture.cxx
    ../engine/ani2d.cxx
    ## engine headers
    ../engine/include/engine.hxx
    ../engine/include/state.hxx
    ../engine/include/color.hxx
    ../engine/include/sound_buffer.hxx
    ../engine/include/random_generator.hxx
    ../engine/include/math_structures.hxx
    ../engine/include/texture.hxx
    ../engine/include/vertex_buffer.hxx
    ../engine/include/ani2d.hxx
    ## utils
    ../utils/file_operations.cxx
    ../utils/ini_handler.cxx
    ../utils/include/file_operations.hxx
    ../utils/include/ini_handler.hxx
    ../utils/include/membuf.hxx
)

target_include_directories(game PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
    ${CMAKE_CURRENT_SOURCE_DIR}/../engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../utils/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../game
)

target_include_directories(game PRIVATE ${SDL2_SRC_DIR}/include)

target_link_libraries(game
    android
    SDL2
    SDL2main
    EGL
    GLESv2
    OpenSLES
    -ldl
    log
)

set_target_properties(game PROPERTIES ENABLE_EXPORTS TRUE)
target_compile_features(game PRIVATE cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -stdlib=libc++")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")
endif()
