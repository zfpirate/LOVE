cmake_minimum_required(VERSION 3.20)
project(RoseILoveYou LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(raylib CONFIG QUIET)

if (NOT TARGET raylib)
    set(RAYLIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/raylib-6.2_win64_msvc16/raylib-6.2_win64_msvc16")
    if (WIN32 AND EXISTS "${RAYLIB_ROOT}/include/raylib.h"
       AND EXISTS "${RAYLIB_ROOT}/lib/raylibdll.lib"
       AND EXISTS "${RAYLIB_ROOT}/lib/raylib.dll")
        add_library(raylib SHARED IMPORTED GLOBAL)
        set_target_properties(raylib PROPERTIES
            IMPORTED_IMPLIB "${RAYLIB_ROOT}/lib/raylibdll.lib"
            IMPORTED_LOCATION "${RAYLIB_ROOT}/lib/raylib.dll"
            INTERFACE_INCLUDE_DIRECTORIES "${RAYLIB_ROOT}/include"
        )
    else()
        find_package(raylib CONFIG REQUIRED)
    endif()
endif()

if (WIN32)
    add_executable(RoseILoveYou WIN32 main.cpp win_main.cpp)
    target_compile_definitions(RoseILoveYou PRIVATE ROSE_GUI_SUBSYSTEM)
else()
    add_executable(RoseILoveYou main.cpp)
endif()
target_link_libraries(RoseILoveYou PRIVATE raylib)

include(CTest)
if (BUILD_TESTING)
    add_executable(animation_test tests/animation_test.cpp)
    target_link_libraries(animation_test PRIVATE raylib)
    add_test(NAME animation_geometry COMMAND animation_test)
    if (WIN32 AND DEFINED RAYLIB_ROOT AND EXISTS "${RAYLIB_ROOT}/lib/raylib.dll")
        add_custom_command(TARGET animation_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${RAYLIB_ROOT}/lib/raylib.dll" "$<TARGET_FILE_DIR:animation_test>")
    endif()
endif()

if (WIN32)
    target_link_libraries(RoseILoveYou PRIVATE winmm)
    if (DEFINED RAYLIB_ROOT AND EXISTS "${RAYLIB_ROOT}/lib/raylib.dll")
        add_custom_command(TARGET RoseILoveYou POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${RAYLIB_ROOT}/lib/raylib.dll"
                "$<TARGET_FILE_DIR:RoseILoveYou>"
        )
    endif()
endif()
