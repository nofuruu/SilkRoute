# Tahap2 · Task1: Skeleton GUI

STATUS: TODO

## Tujuan
Jendela kosong dengan Dear ImGui + GLFW + OpenGL 3.3 yang digambar hanya saat ada input.

## Baca
- K3, K4 (hanya ini)

## Boleh ubah
- `CMakeLists.txt` (target baru `silkroute_gui`), `src/app/gui_main.cpp` (baru), `src/ui/`, `src/render/`

## Jangan ubah
- `src/core/`, `src/router/` (tidak boleh ada dependensi GUI masuk ke sana).

## Langkah
1. Tambah ImGui, GLFW, dan loader OpenGL (glad atau sejenisnya) via CMake FetchContent. Semuanya hanya dilink ke `silkroute_gui`.
2. `gui_main.cpp`: buat jendela, inisialisasi ImGui, loop event memakai `glfwWaitEvents` (render on demand).
3. Tampilkan satu panel ImGui berisi teks versi dan FPS/frame time terakhir.
4. Pastikan `silkroute_core` dan `silkroute_cli` tetap bisa dibangun tanpa GUI (opsi CMake `SILKROUTE_BUILD_GUI`, default ON).

## Kriteria selesai
- Build bersih dengan `-DSILKROUTE_BUILD_GUI=ON` dan `OFF`.
- Dengan GUI OFF, tidak ada header ImGui/GLFW yang dibutuhkan.
- Bila ada layar: jendela terbuka, CPU idle mendekati 0% saat tidak ada input (bukti: render on demand). Bila tidak ada layar: laporkan bahwa pengujian visual belum dilakukan dan minta user mengujinya.

## Verifikasi
```
cmake -S . -B build -DSILKROUTE_BUILD_GUI=OFF && cmake --build build && ctest --test-dir build
cmake -S . -B build_gui -DSILKROUTE_BUILD_GUI=ON && cmake --build build_gui
```

## Setelah selesai
CURRENT berikutnya: `tahap2/task2`.
