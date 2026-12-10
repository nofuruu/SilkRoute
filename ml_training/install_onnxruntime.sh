#!/usr/bin/env bash
# Unduh ONNX Runtime C++ (Linux x64) ke build/onnxruntime agar CMake menemukannya.
# Pemakaian: ml_training/install_onnxruntime.sh [versi]
set -euo pipefail

VER="${1:-1.20.1}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$ROOT/build/onnxruntime"
URL="https://github.com/microsoft/onnxruntime/releases/download/v${VER}/onnxruntime-linux-x64-${VER}.tgz"

mkdir -p "$DEST"
echo "mengunduh $URL"
curl -fsSL "$URL" | tar xz -C "$DEST" --strip-components=1
echo "ONNX Runtime $VER siap di $DEST"
echo "jalankan: cmake -S . -B build && cmake --build build"
