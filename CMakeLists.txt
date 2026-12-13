cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(Musictify VERSION 2.0.4)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Alpha's UI Pack headers are fetched at a pinned revision for reproducible builds.
include(FetchContent)
FetchContent_Declare(
    alphas_ui_pack_headers
    GIT_REPOSITORY https://github.com/Alphalaneous/Alphas-UI-Pack.git
    GIT_TAG 530351e8d1e90d157cad05a20000a7b46b58f0a3
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(alphas_ui_pack_headers)
if (NOT alphas_ui_pack_headers_POPULATED)
    FetchContent_Populate(alphas_ui_pack_headers)
endif()
target_include_directories(${PROJECT_NAME} PRIVATE "${alphas_ui_pack_headers_SOURCE_DIR}")

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable.")
else()
    message(STATUS "Found Geode SDK: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})
