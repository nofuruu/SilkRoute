#!/usr/bin/env bash
#==============================================================================
# run.sh — satu pintu untuk Silkroute (CAD PCB auto-router).
#
# Clone lalu jalankan:
#   ./run.sh
# Perintah pertama akan mengonfigurasi + build GUI, lalu membuka aplikasi.
#
# Prasyarat: CMake >= 3.16, compiler C++17, dan OpenGL. Dependensi GUI
# (ImGui, GLFW, glad, Catch2) diunduh otomatis oleh CMake saat build pertama.
#==============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

BUILD_DIR="build"
GUI_BUILD_DIR="build_gui"

usage() {
  cat <<EOF
Penggunaan: $0 [perintah]

Tanpa argumen : build GUI (bila perlu) lalu jalankan aplikasi
  run           Build GUI bila belum ada, lalu buka aplikasi
  demo          Build GUI bila perlu, lalu buka template "Sensor Node"
  build         Build headless (tanpa GUI) ke ./build
  build-gui     Build GUI ke ./build_gui
  run-cli ...   Jalankan silkroute_cli (argumen diteruskan)
  run-json ...  Jalankan CLI dengan output JSON (argumen diteruskan)
  run-gui       Jalankan silkroute_gui (tanpa build)
  test          Jalankan unit test (Catch2 + ctest)
  bench         Jalankan 5 benchmark baku (K6) dan tulis CSV
  clean         Hapus folder build dan build_gui
  help          Tampilkan bantuan ini

Contoh:
  ./run.sh
  ./run.sh run-gui --template "Sensor Node"
  ./run.sh run-cli 60 40 40 1 /tmp/a.svg
EOF
}

need() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "ERROR: '$1' tidak ditemukan. Pasang dulu, lalu jalankan ulang." >&2
    exit 1
  }
}

cmd_build() {
  need cmake
  echo ">>> Build headless (GUI OFF) ..."
  cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DSILKROUTE_BUILD_GUI=OFF
  cmake --build "$BUILD_DIR" --parallel
}

cmd_build_gui() {
  need cmake
  echo ">>> Build GUI (ImGui + GLFW + OpenGL) ..."
  cmake -S . -B "$GUI_BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DSILKROUTE_BUILD_GUI=ON
  cmake --build "$GUI_BUILD_DIR" --parallel
}

cmd_run_gui() {
  if [ ! -x "$GUI_BUILD_DIR/silkroute_gui" ]; then
    cmd_build_gui
  fi
  "$GUI_BUILD_DIR/silkroute_gui" "$@"
}

cmd_demo() {
  if [ ! -x "$GUI_BUILD_DIR/silkroute_gui" ]; then
    cmd_build_gui
  fi
  "$GUI_BUILD_DIR/silkroute_gui" --template "Sensor Node" "$@"
}

cmd_run_cli() {
  if [ ! -x "$BUILD_DIR/silkroute_cli" ]; then
    cmd_build
  fi
  "$BUILD_DIR/silkroute_cli" "$@"
}

cmd_test() {
  if [ ! -x "$BUILD_DIR/silkroute_tests" ]; then
    cmd_build
  fi
  ctest --test-dir "$BUILD_DIR" --output-on-failure
}

cmd_bench() {
  if [ ! -x "$BUILD_DIR/silkroute_cli" ]; then
    cmd_build
  fi
  bash tools/benchmark.sh "$BUILD_DIR/silkroute_cli"
}

cmd_clean() {
  echo ">>> Membersihkan build ..."
  rm -rf "$BUILD_DIR" "$GUI_BUILD_DIR"
}

case "${1:-run}" in
  run)        shift || true; cmd_run_gui "$@" ;;
  demo)       shift || true; cmd_demo "$@" ;;
  build)      cmd_build ;;
  build-gui)  cmd_build_gui ;;
  run-gui)    shift || true; cmd_run_gui "$@" ;;
  run-cli)    shift || true; cmd_run_cli "$@" ;;
  run-json)   shift || true; cmd_run_cli --json "$@" ;;
  test)       cmd_test ;;
  bench)      cmd_bench ;;
  clean)      cmd_clean ;;
  help|--help|-h) usage ;;
  *)          usage ;;
esac
