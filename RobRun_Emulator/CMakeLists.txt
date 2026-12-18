# robrun_eac_emu/CMakeLists.txt
cmake_minimum_required(VERSION 3.20)

project(robrun_eac_emu VERSION 1.0.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "robrun_eac_emu targets Windows only.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "robrun_eac_emu requires a 64-bit (x64) Windows target.")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(version SHARED
    src/dllmain.cpp
    src/proxy_version.cpp
    include/detour.hpp
    src/detour.cpp
    include/eos_ac_hooks.hpp
    src/eos_ac_hooks.cpp
    src/heartbeat_relay.cpp
    src/version.def
)

target_include_directories(version PRIVATE include)

set_target_properties(version PROPERTIES
    OUTPUT_NAME "version"
    PREFIX ""
    SUFFIX ".dll"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

target_compile_definitions(version PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)

if(MSVC)
    target_compile_options(version PRIVATE
        /W4
        /permissive-
        /EHsc
        /Zc:__cplusplus
        $<$<NOT:$<CONFIG:Debug>>:/O2>
    )
    target_link_options(version PRIVATE
        /SUBSYSTEM:WINDOWS
        /MACHINE:X64
    )
else()
    message(FATAL_ERROR "robrun_eac_emu requires the MSVC toolset.")
endif()

target_link_libraries(version PRIVATE
    ws2_32
)
