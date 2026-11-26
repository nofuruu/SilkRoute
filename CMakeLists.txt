cmake_minimum_required(VERSION 3.16)
project(silkroute LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Library inti: TANPA dependensi GUI (bisa dipakai headless untuk benchmark / training ML)
add_library(silkroute_core
  src/router/router.cpp
  src/router/ordering.cpp
  src/core/verify.cpp
  src/core/generator.cpp
)
target_include_directories(silkroute_core PUBLIC src)
target_compile_options(silkroute_core PRIVATE -Wall -Wextra -O2)

# CLI demo: generate board acak -> route -> export SVG
add_executable(silkroute_cli src/app/cli_main.cpp)
target_link_libraries(silkroute_cli PRIVATE silkroute_core)

# Unit tests (Catch2 via FetchContent) + ctest
include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.5.3
)
FetchContent_MakeAvailable(Catch2)

add_executable(silkroute_tests
  tests/test_verify.cpp
)
target_link_libraries(silkroute_tests PRIVATE Catch2::Catch2WithMain silkroute_core)
target_include_directories(silkroute_tests PRIVATE src)

include(CTest)
add_test(NAME silkroute_tests COMMAND silkroute_tests)

# Minggu 2: tambahkan target GUI (Dear ImGui + GLFW + OpenGL) via FetchContent
