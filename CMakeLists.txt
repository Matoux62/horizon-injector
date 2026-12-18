cmake_minimum_required(VERSION 3.25)
project(Horizon LANGUAGES CXX)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(NOT MSVC)
    message(FATAL_ERROR "Horizon only supports MSVC.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Horizon must be built for x64 (-A x64).")
endif()

add_library(horizon_options INTERFACE)
target_compile_features(horizon_options INTERFACE cxx_std_23)
target_compile_options(horizon_options INTERFACE /W4 /permissive- /utf-8)
target_compile_definitions(horizon_options INTERFACE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_subdirectory(core)
add_subdirectory(cli)
add_subdirectory(testdll)