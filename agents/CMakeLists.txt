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
)
target_include_directories(silkroute_core PUBLIC src)
target_compile_options(silkroute_core PRIVATE -Wall -Wextra -O2)

# CLI demo: generate board acak -> route -> export SVG
add_executable(silkroute_cli src/app/cli_main.cpp)
target_link_libraries(silkroute_cli PRIVATE silkroute_core)

# Minggu 2: tambahkan target GUI (Dear ImGui + GLFW + OpenGL) via FetchContent
