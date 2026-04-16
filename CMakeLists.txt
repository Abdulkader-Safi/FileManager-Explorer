cmake_minimum_required(VERSION 3.25)
project(SafiFiles C OBJC)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_OBJC_FLAGS "-fobjc-arc")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# --------------------------------------------------------------------------
# microui — user's fork
# --------------------------------------------------------------------------
FetchContent_Declare(microui
  GIT_REPOSITORY https://github.com/Abdulkader-Safi/microui
  GIT_TAG        master
  GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(microui)

# microui may not have its own CMakeLists — build it as a static lib
if(NOT TARGET microui)
  file(GLOB MICROUI_SOURCES "${microui_SOURCE_DIR}/src/*.c")
  add_library(microui STATIC ${MICROUI_SOURCES})
  target_include_directories(microui PUBLIC "${microui_SOURCE_DIR}/src")
endif()

# --------------------------------------------------------------------------
# SDL3
# --------------------------------------------------------------------------
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL
  GIT_TAG        main
  GIT_SHALLOW    TRUE)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON  CACHE BOOL "" FORCE)
set(SDL_TEST   OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3)

# --------------------------------------------------------------------------
# System dependencies (brew install libssh libarchive)
# --------------------------------------------------------------------------
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBSSH REQUIRED IMPORTED_TARGET libssh)

# libarchive is keg-only on macOS — give CMake explicit hints
set(LibArchive_ROOT "/opt/homebrew/opt/libarchive" CACHE PATH "libarchive prefix")
list(PREPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/libarchive")
find_package(LibArchive REQUIRED)

# --------------------------------------------------------------------------
# Source files
# --------------------------------------------------------------------------
file(GLOB_RECURSE C_SOURCES
  "${CMAKE_SOURCE_DIR}/src/*.c")

file(GLOB_RECURSE OBJC_SOURCES
  "${CMAKE_SOURCE_DIR}/src/*.m")

# --------------------------------------------------------------------------
# Executable
# --------------------------------------------------------------------------
add_executable(SafiFiles
  ${C_SOURCES}
  ${OBJC_SOURCES})

target_include_directories(SafiFiles PRIVATE
  "${CMAKE_SOURCE_DIR}/include"
  "${microui_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/lib/stb")

target_compile_options(SafiFiles PRIVATE
  -Wall -Wextra -Wno-unused-parameter
  $<$<COMPILE_LANGUAGE:OBJC>:-fobjc-arc>)

target_link_libraries(SafiFiles PRIVATE
  SDL3::SDL3-static
  microui
  PkgConfig::LIBSSH
  LibArchive::LibArchive
  "-framework Cocoa"
  "-framework IOKit"
  "-framework CoreFoundation"
  "-framework CoreServices")   # FSEvents lives here

# --------------------------------------------------------------------------
# Copy resources to build tree
# --------------------------------------------------------------------------
add_custom_command(TARGET SafiFiles POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/resources"
    "$<TARGET_FILE_DIR:SafiFiles>/resources"
  COMMENT "Copying resources")
