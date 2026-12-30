# Own engine for Funk-Flitzer (engine/, app/, tests/), next to the matching decompilation in src/, which builds with
# tools/build_match.py and Visual C++ 6.0 and is not part of this CMake project.
# Windows XP SP3 (32 bit) and later: Visual Studio 2022 with toolset v141_xp, Win32, C++17, static runtime.
#   cmake -S . -B .local/build -G "Visual Studio 17 2022" -A Win32 -T v141_xp
#   cmake --build .local/build --config Release
# macOS (Apple Silicon, native arm64): Apple clang, SDL2 from Homebrew, the window and input come from anvil::sdl.
#   cmake -S . -B .local/build-mac -DCMAKE_BUILD_TYPE=Release
#   cmake --build .local/build-mac
# Linux: the same SDL program and launcher as on the Mac (docs/building.md).
cmake_minimum_required(VERSION 3.20)
project(funkflitzer VERSION 0.1.0 LANGUAGES CXX C)

# The check builds of tools/check.py (RE_CHECK = asan or leak) run with v143 and Ninja.
if(MSVC)
  if(NOT RE_CHECK AND (NOT CMAKE_GENERATOR_TOOLSET STREQUAL "v141_xp" OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4))
    message(FATAL_ERROR "Configure with Visual Studio 2022, -A Win32 -T v141_xp")
  endif()
elseif(WIN32)
  message(FATAL_ERROR "On Windows only Visual Studio 2022, -A Win32 -T v141_xp")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  # Static runtime: the exe runs without an installed VC redistributable.
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

  # /Zc:threadSafeInit-: thread-safe static locals need TLS calls that XP does not have.
  add_compile_options(/utf-8 "$<$<COMPILE_LANGUAGE:CXX>:/EHsc;/Zc:threadSafeInit-;/Zc:__cplusplus>")
  add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0501 WINVER=0x0501 UNICODE _UNICODE
                          _CRT_SECURE_NO_WARNINGS)
  # /permissive- breaks with SDK 7.1A (objbase.h) and is for the v143 check builds only.
  if(RE_CHECK)
    add_compile_options(/permissive-)
  endif()
else()
  # Native arm64 on the Mac; the x87-exact rounding of the simulation is done in code (F() and D()), not by the CPU.
  if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
  endif()
  # anvil::sdl is the platform layer of the Mac build (window, input, image output).
  set(ANVIL_SDL ON)
endif()

# Check builds (asan, leak) after our own settings, because they replace the runtime.
include(cmake/ReCheck.cmake)
# /MP only in the normal build: Ninja spreads the check builds itself, and clang-tidy reports the switch per file.
if(MSVC AND NOT RE_CHECK)
  add_compile_options(/MP4)
endif()

# Shared code of the rebuilds, always on a fixed tag. Local checkout: -DFETCHCONTENT_SOURCE_DIR_ANVIL=<path>.
include(FetchContent)
FetchContent_Declare(anvil GIT_REPOSITORY https://github.com/maluramichael/anvil.git GIT_TAG v0.12.0)
set(ANVIL_BUILD_TESTS OFF)
FetchContent_MakeAvailable(anvil)

# Code of others (stb_vorbis, public domain), compiled before our warnings as errors apply.
add_subdirectory(third_party/stb_vorbis)

# Warnings as errors for our own code only (after anvil, which sets its own).
if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Werror)
endif()

set(FUNKFLITZER_VERSION "dev" CACHE STRING "Version shown by the launcher, the setup and the Apps entry")

add_subdirectory(engine)
add_subdirectory(app)
add_subdirectory(launcher)
if(WIN32)
  add_subdirectory(setup)
endif()
add_subdirectory(tests)
