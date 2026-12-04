cmake_minimum_required(VERSION 4.5)

if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "only Linux hosts are supported for building (found '${CMAKE_HOST_SYSTEM_NAME}')")
endif()

project(minigames C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(minigames
    include/manifest.rc
    src/app-gol.c
    src/app-wfc.c
    src/assets.c
    src/launcher.c
    src/main.c
    src/render.c
)

target_include_directories(minigames PRIVATE include "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_options(minigames PRIVATE -Wall -Wconversion -Werror -Wextra -Wpedantic -Wsign-conversion)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LINUX_DEPS REQUIRED IMPORTED_TARGET wayland-client xkbcommon)
    pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
    find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)

    foreach(protocol viewporter xdg-shell)
        set(base "${CMAKE_CURRENT_BINARY_DIR}/${protocol}")
        set(xml "${WAYLAND_PROTOCOLS_DIR}/stable/${protocol}/${protocol}.xml")

        add_custom_command(
            OUTPUT "${base}-client-protocol.h" "${base}-protocol.c"
            COMMAND "${WAYLAND_SCANNER}" client-header "${xml}" "${base}-client-protocol.h"
            COMMAND "${WAYLAND_SCANNER}" private-code "${xml}" "${base}-protocol.c"
            DEPENDS "${xml}"
            VERBATIM
        )

        list(APPEND WAYLAND_GENERATED "${base}-client-protocol.h" "${base}-protocol.c")
    endforeach()

    target_sources(minigames PRIVATE ${WAYLAND_GENERATED})
    target_link_libraries(minigames PRIVATE PkgConfig::LINUX_DEPS)
    set_source_files_properties(src/main.c PROPERTIES OBJECT_DEPENDS "${WAYLAND_GENERATED}")
elseif(WIN32)
    target_link_libraries(minigames PRIVATE gdi32)
    target_link_options(minigames PRIVATE -s -municode -mwindows)
endif()
