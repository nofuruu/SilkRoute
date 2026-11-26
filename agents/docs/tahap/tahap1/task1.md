# Tahap1 · Task1: Verifikasi shell dan reproduksi baseline

STATUS: TODO

## Tujuan
Memastikan repo yang ada bisa dibangun dan perilaku router sesuai baseline. Tidak ada fitur baru di task ini.

## Baca
- K1, K2, K6 (hanya ini)

## Boleh ubah
- `docs/STATE.md` (tabel baseline)
- Perbaikan bug yang JELAS salah di `src/router/router.cpp` atau `src/app/cli_main.cpp` (laporkan dulu sebelum mengubah)

## Jangan ubah
- Algoritma router, checker `verify()`, struktur folder.

## Langkah
1. Baca `CMakeLists.txt`, `src/core/board.hpp`, `src/router/router.hpp`, `src/router/router.cpp`, `src/app/cli_main.cpp`.
2. Build bersih: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`.
3. Jalankan lima benchmark baku (lihat K6) dengan `./build/silkroute_cli W H NETS SEED out.svg`:
   - `60 40 40 1`, `60 40 60 2`, `60 40 60 3`, `60 40 60 4`, `100 70 150 7`
4. Review kode: cari bug (indeks di luar batas, entri A* usang, net 1 pin, pad bertumpuk, perhitungan via). Laporkan temuan.
5. Isi tabel "Baseline router" di `docs/STATE.md` dengan hasil aktual.

## Kriteria selesai
- Build tanpa error dan tanpa warning.
- Hasil lulus/gagal sama dengan baseline K6 (small, mid-a, mid-c lulus; mid-b dan large gagal). Waktu boleh berbeda.
- Tabel baseline di STATE.md terisi.
- Daftar temuan review ditulis di laporan (boleh kosong, tulis "tidak ada temuan").

## Verifikasi
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
./build/silkroute_cli 60 40 40 1 /tmp/a.svg
./build/silkroute_cli 60 40 60 3 /tmp/b.svg
```

## Setelah selesai
Ikuti "Menyelesaikan task" di AGENTS.md. CURRENT berikutnya: `tahap1/task2`.
