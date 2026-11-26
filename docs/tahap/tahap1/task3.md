# Tahap1 · Task3: Bend penalty pada A*

STATUS: TODO

## Tujuan
Mengurangi jalur zig-zag dengan menghukum tikungan, tanpa merusak konvergensi.

## Baca
- K2, K4 (hanya ini)

## Boleh ubah
- `src/router/router.hpp`, `src/router/router.cpp`, `tests/`

## Jangan ubah
- `verify()`, struktur `Board`/`Net`, CLI selain yang dibutuhkan untuk tes.

## Langkah
1. Tambah `float bendCost = 1.0f;` pada `RouterParams` (default boleh 0 untuk mempertahankan perilaku lama; pilih nilai default setelah diukur).
2. Perluas state A* menjadi `(x, y, l, dir)` dengan `dir` in {sumbu-X, sumbu-Y, via/awal}, atau gunakan pendekatan lain yang setara, dengan jelaskan pilihanmu di laporan.
3. Tambahkan `bendCost` saat arah berubah di layer yang sama.
4. Pastikan tidak ada alokasi di loop utama (K4) dan heuristik tetap admissible.
5. Tambah test: pada board kosong dengan dua pin diagonal, jumlah tikungan jalur dengan `bendCost > 0` <= jumlah tikungan dengan `bendCost = 0`.

## Kriteria selesai
- Build bersih, `ctest` lulus.
- Lima benchmark baku (K6): status lulus/gagal TIDAK memburuk dibanding baseline.
- Jalan pada `small` memiliki total tikungan lebih sedikit dengan `bendCost` default (laporkan angka sebelum vs sesudah; tambahkan penghitung tikungan di `RouteStats` jika belum ada).
- Waktu routing `small` tidak lebih dari 2x baseline.

## Verifikasi
```
cmake --build build && ctest --test-dir build --output-on-failure
./build/silkroute_cli 60 40 40 1 /tmp/a.svg
```

## Setelah selesai
CURRENT berikutnya: `tahap1/task4`.
