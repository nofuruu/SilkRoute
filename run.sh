#!/usr/bin/env bash
#==============================================================================
# run.sh — Skrip pemintasan untuk Silkroute (CAD PCB auto-router)
# Digunakan untuk build, test, dan jalankan GUI/CLI tanpa mengetik command panjang.
# Cocok untuk Linux, macOS, dan Windows (Git Bash / MSYS2 / WSL).
#==============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

BUILD_DIR="build"
GUI_BUILD_DIR="build_gui"

usage() {
  cat <<EOF
Penggunaan: $0 <perintah> [opsi]

Perintah yang tersedia:
  build         Build versi headless (tanpa GUI) ke ./build
  build-gui     Build versi GUI (ImGui + GLFW + OpenGL) ke ./build_gui
  run-cli       Jalankan silkroute_cli (argumen dilewatkan ke CLI)
                Contoh: $0 run-cli 60 40 40 1 /tmp/a.svg
  run-json      Jalankan CLI dengan output JSON (argumen dilewatkan)
                Contoh: $0 run-json --w 60 --h 40 --nets 40 --seed 1 --json
  run-gui       Jalankan silkroute_gui (jendela ImGui)
  test          Jalankan unit test (Catch2 + ctest)
  bench         Jalankan 5 benchmark baku (K6) dan tulis CSV
  clean         Hapus folder build dan build_gui
  help          Tampilkan bantuan ini

Contoh cepat:
  $0 build
  $0 test
  $0 run-cli 60 40 40 1 /tmp/a.svg
  $0 run-gui
EOF
}

cmd_build() {
  echo ">>> Build headless (GUI OFF) ..."
  cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DSILKROUTE_BUILD_GUI=OFF
  cmake --build "$BUILD_DIR"
}

cmd_build_gui() {
  echo ">>> Build GUI (ImGui + GLFW + OpenGL) ..."
  cmake -S . -B "$GUI_BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DSILKROUTE_BUILD_GUI=ON
  cmake --build "$GUI_BUILD_DIR"
}

cmd_run_cli() {
  if [ ! -x "$BUILD_DIR/silkroute_cli" ]; then
    echo "CLI belum dibangun. Jalankan: $0 build" >&2
    exit 1
  fi
  "$BUILD_DIR/silkroute_cli" "$@"
}

cmd_run_json() {
  if [ ! -x "$BUILD_DIR/silkroute_cli" ]; then
    echo "CLI belum dibangun. Jalankan: $0 build" >&2
    exit 1
  fi
  "$BUILD_DIR/silkroute_cli" --json "$@"
}

cmd_run_gui() {
  if [ ! -x "$GUI_BUILD_DIR/silkroute_gui" ]; then
    echo "GUI belum dibangun. Jalankan: $0 build-gui" >&2
    exit 1
  fi
  "$GUI_BUILD_DIR/silkroute_gui"
}

cmd_test() {
  if [ ! -x "$BUILD_DIR/silkroute_tests" ]; then
    echo "Test belum dibangun. Jalankan: $0 build" >&2
    exit 1
  fi
  ctest --test-dir "$BUILD_DIR" --output-on-failure
}

cmd_bench() {
  if [ ! -x "$BUILD_DIR/silkroute_cli" ]; then
    echo "CLI belum dibangun. Jalankan: $0 build" >&2
    exit 1
  fi
  bash tools/benchmark.sh "$BUILD_DIR/silkroute_cli"
}

cmd_clean() {
  echo ">>> Membersihkan build ..."
  rm -rf "$BUILD_DIR" "$GUI_BUILD_DIR"
}

case "${1:-help}" in
  build)      cmd_build ;;
  build-gui)  cmd_build_gui ;;
  run-cli)    shift; cmd_run_cli "$@" ;;
  run-json)   shift; cmd_run_json "$@" ;;
  run-gui)    cmd_run_gui ;;
  test)       cmd_test ;;
  bench)      cmd_bench ;;
  clean)      cmd_clean ;;
  help|--help|-h|*) usage ;;
esac
