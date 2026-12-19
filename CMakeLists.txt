cmake_minimum_required(VERSION 3.16)
project(NonBinary_io C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(NonBinary_io
    src/main.c
    src/input.c
    src/audio.c
    src/entities.c
    src/spatial_grid.c
    src/weapons.c
    src/items.c
    src/wave_director.c
    src/map.c
    src/renderer.c
    src/save_system.c
    src/leaderboard.c
    src/settings.c
)

target_include_directories(NonBinary_io PRIVATE include)

if(POLICY CMP0144)
    cmake_policy(SET CMP0144 NEW)
endif()

set(RAYLIB_ROOT "" CACHE PATH "Optional raylib installation prefix")
set(RAYLIB_SOURCE_DIR "" CACHE PATH "Optional raylib source/header directory")
find_package(raylib CONFIG QUIET)

if(TARGET raylib)
    set(NonBinary_RAYLIB_TARGET raylib)
elseif(TARGET raylib::raylib)
    set(NonBinary_RAYLIB_TARGET raylib::raylib)
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(RAYLIB QUIET IMPORTED_TARGET raylib)
    endif()

    if(TARGET PkgConfig::RAYLIB)
        set(NonBinary_RAYLIB_TARGET PkgConfig::RAYLIB)
    else()
        find_path(RAYLIB_INCLUDE_DIR
            NAMES raylib.h
            HINTS "${RAYLIB_ROOT}" ENV RAYLIB_ROOT
            PATH_SUFFIXES include
        )
        find_path(RAYMATH_INCLUDE_DIR
            NAMES raymath.h
            HINTS
                "${RAYLIB_ROOT}"
                "${RAYLIB_SOURCE_DIR}"
                "${RAYLIB_ROOT}/../raylib"
                ENV RAYLIB_ROOT
            PATH_SUFFIXES include src raylib/src
        )
        find_library(RAYLIB_LIBRARY
            NAMES raylib
            HINTS "${RAYLIB_ROOT}" ENV RAYLIB_ROOT
            PATH_SUFFIXES lib lib64
        )

        if(NOT RAYLIB_INCLUDE_DIR OR NOT RAYMATH_INCLUDE_DIR OR NOT RAYLIB_LIBRARY)
            message(FATAL_ERROR
                "raylib headers/library were not found. Install its CMake/pkg-config "
                "package, or set RAYLIB_ROOT and (if needed) RAYLIB_SOURCE_DIR."
            )
        endif()

        add_library(NonBinary_raylib UNKNOWN IMPORTED)
        set_target_properties(NonBinary_raylib PROPERTIES
            IMPORTED_LOCATION "${RAYLIB_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${RAYLIB_INCLUDE_DIR};${RAYMATH_INCLUDE_DIR}"
        )
        target_include_directories(NonBinary_io PRIVATE
            "${RAYLIB_INCLUDE_DIR}"
            "${RAYMATH_INCLUDE_DIR}"
        )
        set(NonBinary_RAYLIB_TARGET NonBinary_raylib)
    endif()
endif()

target_link_libraries(NonBinary_io PRIVATE ${NonBinary_RAYLIB_TARGET})

if(WIN32)
    target_link_libraries(NonBinary_io PRIVATE opengl32 gdi32 winmm)
elseif(APPLE)
    target_link_libraries(NonBinary_io PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
elseif(UNIX)
    find_package(Threads REQUIRED)
    target_link_libraries(NonBinary_io PRIVATE m Threads::Threads ${CMAKE_DL_LIBS})

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        find_package(X11 QUIET)
        if(X11_FOUND)
            target_link_libraries(NonBinary_io PRIVATE X11::X11)
        endif()
        find_library(RT_LIBRARY rt)
        if(RT_LIBRARY)
            target_link_libraries(NonBinary_io PRIVATE "${RT_LIBRARY}")
        endif()
    endif()
endif()
