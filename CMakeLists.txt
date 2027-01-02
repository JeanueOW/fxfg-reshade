cmake_minimum_required(VERSION 3.21)
project(fxfg_reshade VERSION 0.2.1 LANGUAGES CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

math(EXPR compiler_bits "8 * ${CMAKE_SIZEOF_VOID_P}")
enable_language(C)
enable_language(RC)
include(cmake/Includes.cmake)
if(NOT MSVC OR (DEFINED FXFG_BITS AND NOT compiler_bits EQUAL FXFG_BITS))
    message(FATAL_ERROR "Select the matching MSVC environment with tools/build.ps1")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/.deps" CACHE PATH "Dependency cache")
include(cmake/Dependencies.cmake)
include(CTest)

add_subdirectory(third_party/frayxel)

add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/utf-8>")
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)

add_subdirectory(src/core)
configure_file(src/addon/version.rc.in version.rc @ONLY)
add_library(fxfg MODULE
    "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
    src/addon/addon.cpp src/addon/config.cpp src/addon/language.cpp
    src/hook/common.cpp src/hook/dxgi.cpp
    src/present/session.cpp src/present/engine.cpp src/present/output.cpp)
# One source file per graphics API. Shorten the list to build without the others.
set(FXFG_APIS d3d9 d3d10 d3d11 d3d12 opengl vulkan CACHE STRING "Capture backends to build")
foreach(api IN LISTS FXFG_APIS)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/hook/${api}.cpp")
        target_sources(fxfg PRIVATE src/hook/${api}.cpp)
    endif()
endforeach()
target_include_directories(fxfg SYSTEM PRIVATE "${imgui_SOURCE_DIR}" "${reshade_sdk_SOURCE_DIR}/include")
target_include_directories(fxfg SYSTEM PRIVATE "$ENV{VULKAN_SDK}/Include")
target_link_libraries(fxfg PRIVATE fxfg_core minhook user32 avrt dwmapi version advapi32)
target_link_options(fxfg PRIVATE /PDBALTPATH:%_PDB%)
set_target_properties(fxfg PROPERTIES PREFIX "" SUFFIX ".addon${compiler_bits}")
if(BUILD_TESTING)
    add_subdirectory(tests/unit)
endif()
