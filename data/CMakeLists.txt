cmake_minimum_required(VERSION 3.16)

project(data)

# for cpack
install(DIRECTORY ${CMAKE_SOURCE_DIR}/data
        DESTINATION opt/WinMoBubbles
        COMPONENT winmo_data
        PATTERN CMakeLists.txt EXCLUDE
        PATTERN winmobubbles.desktop EXCLUDE
)

install(FILES ${CMAKE_CURRENT_LIST_DIR}/winmobubbles.desktop
        DESTINATION usr/share/applications
        COMPONENT winmo_desktop
)
