# Tahap1 · Task6: Konvergensi board padat

STATUS: TODO

## Tujuan
Membuat board `mid-b` (60x40, 60 net, seed 3) konvergen dan menurunkan overuse pada `large`, dengan cara yang sah.

## Baca
- K2, K6 (hanya ini)

## Boleh ubah
- `src/router/` (parameter default, jadwal `pres`/`hist`, urutan net, prioritas net bentrok), `tests/`

## Jangan ubah
- `verify()`, generator, seed benchmark, definisi "lulus". Dilarang menurunkan kepadatan benchmark.

## Langkah
1. Jalankan `tools/benchmark.sh` dan catat baseline (sebelum).
2. Coba satu per satu (ukur tiap perubahan dengan benchmark yang sama, jangan campur):
   a. Jadwal `presMult` dan `histInc` yang lebih agresif atau adaptif.
   b. Memajukan net yang bentrok di iterasi berikutnya.
   c. Menaikkan `maxIter` atau menambah mode "Optimal".
   d. Strategi urutan lain dari task4.
3. Simpan hanya perubahan yang memperbaiki metrik tanpa memburuk di benchmark lain. Perubahan yang tidak membantu dibuang.
4. Catat tabel sebelum vs sesudah di STATE.md.

## Kriteria selesai
- `mid-b` lulus (overuse 0, verify LULUS).
- `small`, `mid-a`, `mid-c` tetap lulus.
- `large`: overuse turun dibanding baseline (catat angkanya; tidak wajib lulus).
- Waktu `small` tidak lebih dari 2x baseline.
- `ctest` lulus, build tanpa warning.
- Laporan menyebut perubahan mana yang membantu dan mana yang tidak.

## Verifikasi
```
bash tools/benchmark.sh
ctest --test-dir build --output-on-failure
```

## Setelah selesai (task terakhir tahap 1)
Ikuti aturan task terakhir di AGENTS.md: tulis ringkasan tahap di STATE, set `CURRENT: tahap2/task1`, sarankan `handoff` + sesi baru.
