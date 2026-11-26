# Tahap2 · Task4: Mode kecepatan + panel statistik

STATUS: TODO

## Tujuan
Pengguna memilih Cepat / Seimbang / Optimal dan melihat metrik hasil routing.

## Baca
- K4 (hanya ini)

## Boleh ubah
- `src/router/` (preset parameter), `src/ui/`, `src/app/`, `tests/`

## Jangan ubah
- `verify()`, algoritma inti.

## Langkah
1. Tambah `RouterParams presetFor(Mode)` di `router/` dengan tiga mode (nilai awal dari K4, sesuaikan setelah mengukur di benchmark).
2. Dropdown mode di panel GUI.
3. Panel statistik: routed/total, overuse, via, panjang, iterasi, waktu (ms), hasil `verify()`.
4. Test: tiap preset menghasilkan parameter valid dan `Cepat` memakai `maxIter` lebih kecil daripada `Seimbang`, yang lebih kecil daripada `Optimal`.

## Kriteria selesai
- `ctest` lulus, build bersih (GUI ON/OFF).
- Tabel kecil di STATE: waktu dan hasil tiap mode pada `small` dan `mid-b` (dijalankan lewat CLI bila GUI tidak bisa).
- Mode Cepat lebih cepat dari Optimal pada `mid-b` (angka tercatat).

## Verifikasi
```
cmake --build build && ctest --test-dir build --output-on-failure
```

## Setelah selesai
CURRENT berikutnya: `tahap2/task5`.
