# Tahap2 · Task2: Renderer batched + pan/zoom + toggle layer

STATUS: TODO

## Tujuan
Menggambar board hasil routing (pad, track, via) dengan cepat, bisa digeser dan di-zoom.

## Baca
- K3, K4 (hanya ini)

## Boleh ubah
- `src/render/`, `src/ui/`, `src/app/gui_main.cpp`, `CMakeLists.txt`

## Jangan ubah
- `src/core/`, `src/router/`.

## Langkah
1. Buat `render/BoardRenderer`: terima `const Board&`, bangun vertex buffer per layer (track sebagai segmen/quad, pad dan via sebagai quad dengan lingkaran SDF di fragment shader). Satu draw call per layer per jenis objek.
2. Kamera 2D: pan (drag tombol tengah/kanan), zoom (scroll, berpusat di kursor). Matriks view dikirim sebagai uniform.
3. Toggle layer top/bottom di panel ImGui; warna top merah, bottom biru, via kuning, pad emas.
4. Hanya rebuild buffer saat board berubah (dirty flag). Tidak rebuild tiap frame.
5. Load board dari generator (`generator.hpp`) + hasil `Router::route` saat startup sebagai data uji.

## Kriteria selesai
- Build bersih (GUI ON dan OFF).
- Tidak ada rebuild buffer pada frame tanpa perubahan (buktikan dengan penghitung di panel debug).
- Bila ada layar: board 100x70 dengan 150 net tergambar dan pan/zoom mulus. Bila tidak ada layar: laporkan belum diuji visual dan minta user mengujinya.
- Catat frame time rata-rata untuk pan/zoom di STATE (dari user bila agent tidak bisa menjalankannya).

## Verifikasi
```
cmake --build build_gui
```

## Setelah selesai
CURRENT berikutnya: `tahap2/task3`.
