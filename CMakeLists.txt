cmake_minimum_required(VERSION 3.20)
project(RoseILoveYou LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ROSE_STANDALONE "Build a self-contained Windows executable with bundled static raylib" OFF)
if (ROSE_STANDALONE AND WIN32 AND MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    include(FetchContent)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 02566453880e06bec97f5b8160fa6fe1e98397ca
    )
    FetchContent_MakeAvailable(raylib)
else()
    find_package(raylib CONFIG QUIET)
endif()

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
    if (WIN32 AND NOT ROSE_STANDALONE AND DEFINED RAYLIB_ROOT AND EXISTS "${RAYLIB_ROOT}/lib/raylib.dll")
        add_custom_command(TARGET animation_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${RAYLIB_ROOT}/lib/raylib.dll" "$<TARGET_FILE_DIR:animation_test>")
    endif()
endif()

if (WIN32)
    target_link_libraries(RoseILoveYou PRIVATE winmm)
    if (NOT ROSE_STANDALONE AND DEFINED RAYLIB_ROOT AND EXISTS "${RAYLIB_ROOT}/lib/raylib.dll")
        add_custom_command(TARGET RoseILoveYou POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${RAYLIB_ROOT}/lib/raylib.dll"
                "$<TARGET_FILE_DIR:RoseILoveYou>"
        )
    endif()
endif()
