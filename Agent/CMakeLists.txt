cmake_minimum_required(VERSION 3.25)
project(Freenix.Agent LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
add_executable(Freenix.Agent WIN32
        main.cpp
        ETW/ETW.cpp
        Loader/Loader.cpp
        Loader/Loader.hpp)

target_sources(Freenix.Agent PRIVATE "../Assets/FreeNix.rc")
target_include_directories(Freenix.Agent PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Assets")

if(MSVC)
    target_link_options(Freenix.Agent PRIVATE "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'" /ENTRY:mainCRTStartup)
endif()