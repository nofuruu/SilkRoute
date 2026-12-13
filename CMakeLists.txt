cmake_minimum_required(VERSION 3.16)
project(silkroute LANGUAGES C CXX)

# CMake 4.x menghapus kompatibilitas < 3.5; glad memakai cmake_minimum_required lama.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Batas versi kebijakan CMake untuk subproyek lama" FORCE)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Opsi: bangun GUI (Dear ImGui + GLFW + OpenGL 3.3). Default ON.
option(SILKROUTE_BUILD_GUI "Bangun target GUI (ImGui + GLFW + OpenGL)" ON)
# Opsi: bangun unit test (Catch2). Dimatikan untuk cross-build installer.
option(SILKROUTE_BUILD_TESTS "Bangun unit test Catch2" ON)

# Library inti: TANPA dependensi GUI (bisa dipakai headless untuk benchmark / training ML)
add_library(silkroute_core
  src/router/router.cpp
  src/router/params.cpp
  src/router/ordering.cpp
  src/core/verify.cpp
  src/core/drc.cpp
  src/core/generator.cpp
  src/core/io/board_io.cpp
)
target_include_directories(silkroute_core PUBLIC src)
target_compile_options(silkroute_core PRIVATE -Wall -Wextra -O2)

# Fitur ML ringan (heatmap) tanpa dependensi GUI/ONNX.
add_library(silkroute_ml src/ml/heatmap.cpp)
target_link_libraries(silkroute_ml PUBLIC silkroute_core)
target_include_directories(silkroute_ml PUBLIC src)
target_compile_options(silkroute_ml PRIVATE -Wall -Wextra -O2)

# Ekspor dataset heatmap kemacetan (dipakai ml_training/train_congestion.py).
add_executable(silkroute_export_heatmap src/ml/export_heatmap.cpp)
target_link_libraries(silkroute_export_heatmap PRIVATE silkroute_ml)

# Inference prediktor kemacetan (ONNX Runtime opsional). Tanpa ONNX Runtime,
# target tetap dibangun tetapi load() gagal dan bias = nol.
set(ONNXRUNTIME_ROOT "" CACHE PATH "Lokasi ONNX Runtime (berisi include/ dan lib/)")
find_path(ONNXRUNTIME_INCLUDE_DIR onnxruntime_cxx_api.h
  HINTS "${ONNXRUNTIME_ROOT}/include" "${CMAKE_BINARY_DIR}/onnxruntime/include")
find_library(ONNXRUNTIME_LIB onnxruntime
  HINTS "${ONNXRUNTIME_ROOT}/lib" "${CMAKE_BINARY_DIR}/onnxruntime/lib")

add_library(silkroute_inference src/ml/inference/congestion.cpp)
target_link_libraries(silkroute_inference PUBLIC silkroute_ml)
target_include_directories(silkroute_inference PUBLIC src)
target_compile_options(silkroute_inference PRIVATE -Wall -Wextra -O2)
if(ONNXRUNTIME_INCLUDE_DIR AND ONNXRUNTIME_LIB)
  message(STATUS "ONNX Runtime ditemukan: ${ONNXRUNTIME_LIB}")
  target_include_directories(silkroute_inference PUBLIC ${ONNXRUNTIME_INCLUDE_DIR})
  target_link_libraries(silkroute_inference PUBLIC ${ONNXRUNTIME_LIB})
  target_compile_definitions(silkroute_inference PUBLIC SILKROUTE_HAVE_ONNX=1)
else()
  message(WARNING "ONNX Runtime tidak ditemukan; inference congestion jadi stub "
                  "(bias nol). Pasang lewat ml_training/install_onnxruntime.sh")
endif()

add_executable(silkroute_bench_bias src/ml/bench_bias.cpp)
target_link_libraries(silkroute_bench_bias PRIVATE silkroute_inference)
set_target_properties(silkroute_bench_bias PROPERTIES
  BUILD_RPATH "${CMAKE_BINARY_DIR}/onnxruntime/lib")

# CLI demo: generate board acak -> route -> export SVG
add_executable(silkroute_cli src/app/cli_main.cpp)
target_link_libraries(silkroute_cli PRIVATE silkroute_core)

# Unit tests (Catch2 via FetchContent) + ctest
include(FetchContent)
if(SILKROUTE_BUILD_TESTS)
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.3
  )
  FetchContent_MakeAvailable(Catch2)

  add_executable(silkroute_tests
    tests/test_verify.cpp
  )
  target_link_libraries(silkroute_tests PRIVATE Catch2::Catch2WithMain silkroute_core silkroute_ml)
  target_include_directories(silkroute_tests PRIVATE src)

  include(CTest)
  add_test(NAME silkroute_tests COMMAND silkroute_tests)
endif()

# === Target GUI (hanya jika SILKROUTE_BUILD_GUI=ON) ===
if(SILKROUTE_BUILD_GUI)
  find_package(OpenGL REQUIRED)
  # Dear ImGui
  FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.4-docking
  )
  FetchContent_MakeAvailable(imgui)

  # GLFW
  FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
  )
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(glfw)

  # glad (OpenGL loader) — pakai subdir cmake yang menyediakan glad_add_library
  FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.4
    SOURCE_SUBDIR cmake
  )
  FetchContent_MakeAvailable(glad)
  glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

  add_executable(silkroute_gui
    src/app/gui_main.cpp
    src/ui/app_ui.cpp
    src/ui/nav_panel.cpp
    src/ui/routing_panel.cpp
    src/ui/board_panel.cpp
    src/ui/canvas_panel.cpp
    src/ui/status_bar.cpp
    src/ui/file_dialogs.cpp
    src/ui/native_dialog.cpp
    src/ui/theme.cpp
    src/render/renderer.cpp
    src/render/board_renderer.cpp
    src/render/component_renderer.cpp
    src/render/overlay_renderer.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  )
  target_link_libraries(silkroute_gui PRIVATE
    silkroute_core
    glfw
    glad_gl_core_33
    OpenGL::GL
  )
  target_include_directories(silkroute_gui PRIVATE src ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
  target_compile_definitions(silkroute_gui PRIVATE SILKROUTE_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")
  target_compile_options(silkroute_gui PRIVATE -Wall -Wextra -O2)

  # Windows GUI subsystem: tidak memunculkan jendela konsol + ikon/versi exe.
  if(WIN32)
    target_link_options(silkroute_gui PRIVATE -mwindows)
    target_sources(silkroute_gui PRIVATE assets/win_resource.rc)
    target_link_libraries(silkroute_gui PRIVATE comdlg32)
  endif()
  # Installer Windows harus mandiri: tautkan runtime MinGW secara statis.
  if(MINGW)
    target_link_options(silkroute_gui PRIVATE
      -static -static-libgcc -static-libstdc++)
  endif()

  install(TARGETS silkroute_gui RUNTIME DESTINATION .)
  install(DIRECTORY assets/fonts DESTINATION assets)
  install(FILES assets/icon.ico README.md DESTINATION .)
  install(FILES docs/DEMO.md docs/ML.md DESTINATION docs)
endif()
