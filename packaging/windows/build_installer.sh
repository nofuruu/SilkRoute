#!/usr/bin/env bash
# Build installer Windows (x86_64) dari Linux memakai MinGW-w64 + NSIS.
# Pemakaian:
#   MINGW_BIN=/path/mingw64/bin MAKENSIS=/path/makensis.exe \
#     ./packaging/windows/build_installer.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
VERSION="${VERSION:-0.5.0}"
BUILD_DIR="${BUILD_DIR:-$ROOT/build_win64}"
DIST_DIR="$ROOT/dist"
STAGE_DIR="$DIST_DIR/win64"
SETUP_EXE="$DIST_DIR/Silkroute-Setup-${VERSION}-win64.exe"
ZIP_NAME="Silkroute-${VERSION}-win64-setup.zip"

toolchain="$ROOT/packaging/windows/toolchain-mingw64.cmake"
nsi="$ROOT/packaging/windows/silkroute.nsi"
icon="$ROOT/assets/icon.ico"

if [[ -z "${MINGW_BIN:-}" ]]; then
  if [[ -x /tmp/opencode/silkroute-toolchain/mingw64/bin/x86_64-w64-mingw32-g++.exe ]]; then
    MINGW_BIN=/tmp/opencode/silkroute-toolchain/mingw64/bin
  elif command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
    MINGW_BIN="$(dirname "$(command -v x86_64-w64-mingw32-g++)")"
  else
    echo "ERROR: MinGW-w64 tidak ditemukan. Set MINGW_BIN ke folder bin-nya." >&2
    exit 1
  fi
fi
export MINGW_BIN

if [[ -z "${MAKENSIS:-}" ]]; then
  if command -v makensis >/dev/null 2>&1; then
    MAKENSIS="$(command -v makensis)"
  elif [[ -x /tmp/opencode/silkroute-toolchain/nsis-3.13/makensis.exe ]]; then
    MAKENSIS=/tmp/opencode/silkroute-toolchain/nsis-3.13/makensis.exe
  else
    echo "ERROR: makensis tidak ditemukan. Set MAKENSIS ke executable NSIS." >&2
    exit 1
  fi
fi

for f in "$toolchain" "$nsi" "$icon"; do
  [[ -f "$f" ]] || { echo "ERROR: file tidak ada: $f" >&2; exit 1; }
done
[[ -x "$MINGW_BIN/x86_64-w64-mingw32-g++.exe" || -x "$MINGW_BIN/x86_64-w64-mingw32-g++" ]] \
  || { echo "ERROR: compiler MinGW tidak ada di $MINGW_BIN" >&2; exit 1; }

echo "== Konfigurasi cross-build =="
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
  -DCMAKE_BUILD_TYPE=Release \
  -DSILKROUTE_BUILD_GUI=ON \
  -DSILKROUTE_BUILD_TESTS=OFF

echo "== Build silkroute_gui =="
cmake --build "$BUILD_DIR" --target silkroute_gui --parallel

echo "== Install ke staging =="
rm -rf "$STAGE_DIR"
cmake --install "$BUILD_DIR" --prefix "$STAGE_DIR"

# Jangan bawa artefak development (mis. install rule dari subproyek) ke installer.
rm -rf "$STAGE_DIR/lib" "$STAGE_DIR/include"
[[ -f "$STAGE_DIR/silkroute_gui.exe" ]] || { echo "ERROR: exe tidak ditemukan di staging" >&2; exit 1; }
[[ -f "$STAGE_DIR/assets/fonts/DejaVuSans.ttf" ]] || { echo "ERROR: font tidak ditemukan" >&2; exit 1; }

mkdir -p "$DIST_DIR"
rm -f "$SETUP_EXE" "$DIST_DIR/$ZIP_NAME"

echo "== Buat installer NSIS =="
case "$MAKENSIS" in
  *.exe)
    WINEDEBUG=-all winepath -w "$STAGE_DIR" >/tmp/silkroute-stage-win.txt
    WINEDEBUG=-all winepath -w "$SETUP_EXE" >/tmp/silkroute-out-win.txt
    WINEDEBUG=-all winepath -w "$icon" >/tmp/silkroute-icon-win.txt
    WINEDEBUG=-all winepath -w "$nsi" >/tmp/silkroute-nsi-win.txt
    STAGE_WIN="$(tail -n1 /tmp/silkroute-stage-win.txt)"
    OUT_WIN="$(tail -n1 /tmp/silkroute-out-win.txt)"
    ICON_WIN="$(tail -n1 /tmp/silkroute-icon-win.txt)"
    NSI_WIN="$(tail -n1 /tmp/silkroute-nsi-win.txt)"
    WINEDEBUG=-all "$MAKENSIS" -V2 \
      -DSTAGE="$STAGE_WIN" -DOUTFILE="$OUT_WIN" \
      -DAPPVERSION="$VERSION" -DICON="$ICON_WIN" "$NSI_WIN"
    ;;
  *)
    "$MAKENSIS" -V2 \
      -DSTAGE="$STAGE_DIR" -DOUTFILE="$SETUP_EXE" \
      -DAPPVERSION="$VERSION" -DICON="$icon" "$nsi"
    ;;
esac

[[ -f "$SETUP_EXE" ]] || { echo "ERROR: installer tidak dihasilkan" >&2; exit 1; }

echo "== Bungkus ZIP =="
(
  cd "$DIST_DIR"
  sha256sum "$(basename "$SETUP_EXE")" > SHA256SUMS.txt
  zip -9 -q "$ZIP_NAME" "$(basename "$SETUP_EXE")" SHA256SUMS.txt
)

echo
echo "Selesai:"
ls -lh "$SETUP_EXE" "$DIST_DIR/$ZIP_NAME" "$DIST_DIR/SHA256SUMS.txt"
