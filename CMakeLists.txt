cmake_minimum_required(VERSION 4.4)

if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "only Linux hosts are supported for building (found '${CMAKE_HOST_SYSTEM_NAME}')")
endif()

project(minigames C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(minigames
    include/manifest.rc
    src/a_gol.c
    src/a_menu.c
    src/a_wfc.c
    src/font.c
    src/main.c
    src/render.c
)

target_include_directories(minigames PRIVATE include)
target_compile_options(minigames PRIVATE -Wall -Wextra)
target_link_libraries(minigames PRIVATE gdi32)
target_link_options(minigames PRIVATE -s -municode -mwindows)
