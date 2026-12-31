cmake_minimum_required(VERSION 3.25)
project(NovyLany VERSION 0.1.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# SDL3 (zlib licence), linked statically: the screen saver is one file.
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON  CACHE BOOL "" FORCE)
foreach(sub TEST_LIBRARY TESTS EXAMPLES INSTALL UNINSTALL GPU RENDER CAMERA HAPTIC HIDAPI_LIBUSB SENSOR DIALOG POWER OPENGLES)
  set(SDL_${sub} OFF CACHE BOOL "" FORCE)
endforeach()
set(SDL_OPENGL ON CACHE BOOL "" FORCE)
set(SDL_JOYSTICK ON CACHE BOOL "" FORCE)   # flight sticks and game pads
set(SDL_HIDAPI ON CACHE BOOL "" FORCE)     # (those of the consoles are read by it)
FetchContent_Declare(SDL3
  URL      https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-3.4.16.tar.gz
  URL_HASH SHA256=7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(SDL3)

# The world itself, without a window: the land, what stands on it, and the shapes of it all.
set_source_files_properties(src/world/gnmhead.S PROPERTIES COMPILE_OPTIONS "-Wa,-I${CMAKE_CURRENT_SOURCE_DIR}/src/world" OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/world/gnmhead.bin")
configure_file(docs/licences/GNM-Apache-2.0.txt "${CMAKE_BINARY_DIR}/GNM-Apache-2.0.txt" COPYONLY)
add_library(lany STATIC src/world/gnmhead.S
  src/world/land.cpp src/world/village.cpp src/world/nature.cpp src/world/leaves.cpp src/world/stuff.cpp src/world/shore.cpp src/world/life.cpp src/world/people.cpp src/world/beasts.cpp src/world/head.cpp src/world/face.cpp src/world/props.cpp src/world/atlas.cpp src/world/fortress.cpp src/world/place.cpp src/world/ornament.cpp
  src/core/jobs.cpp src/core/log.cpp src/core/paths.cpp src/core/profiler.cpp)
target_include_directories(lany PUBLIC src third_party)
target_compile_definitions(lany PUBLIC MC_VERSION="${PROJECT_VERSION}" MC_PROFILER=0 MC_DEBUG_FEATURES=0 UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_compile_options(lany PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(lany PUBLIC SDL3::SDL3)

# Draws the map and measures the walk (for the makers).
add_executable(lanymap tools/map.cpp)
target_link_libraries(lanymap PRIVATE lany SDL3::SDL3 ws2_32 -static)
add_executable(lanyfaces tools/faces.cpp)
target_link_libraries(lanyfaces PRIVATE lany SDL3::SDL3 ws2_32 -static)

# The screen saver: NovyLany.exe, and the same file as NovyLany.scr.
add_executable(NovyLany WIN32 src/saver/main.cpp src/saver/world.cpp src/saver/lab.cpp src/saver/render.cpp src/saver/sound.cpp src/gfx/gl.cpp src/render/textpage.cpp src/vr/vr.cpp res/novylany.rc)
target_include_directories(NovyLany PRIVATE src/saver)
target_include_directories(NovyLany SYSTEM PRIVATE third_party)
target_compile_options(NovyLany PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(NovyLany PRIVATE lany SDL3::SDL3 opengl32 gdi32 user32 advapi32 shell32 ws2_32)
target_link_options(NovyLany PRIVATE -static -static-libgcc -static-libstdc++ $<$<CONFIG:Release>:-s> -Wl,--dynamicbase -Wl,--nxcompat -Wl,--high-entropy-va -Wl,--insert-timestamp)
add_custom_command(TARGET NovyLany POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:NovyLany> $<TARGET_FILE_DIR:NovyLany>/NovyLany.scr)
