# Tahap 1: Router kuat (headless)

Waktu: ~minggu 1. Tidak ada GUI dan tidak ada ML di tahap ini.

## Tujuan
Router A* + PathFinder yang terverifikasi, teruji, bisa dikonfigurasi lewat CLI, dan mampu merutekan lebih banyak board padat daripada baseline.

## Urutan task
1. task1: verifikasi shell dan reproduksi baseline
2. task2: unit test + pindahkan `verify()` ke `core/`
3. task3: bend penalty pada A*
4. task4: interface strategi urutan net
5. task5: generator board + benchmark runner + CLI berflag (JSON)
6. task6: konvergensi board padat (target: mid-b lulus)

## Selesai tahap jika
- Semua task `DONE`.
- Build bersih tanpa warning, `ctest` lulus.
- Benchmark runner menghasilkan tabel metrik untuk 5 benchmark baku (K6).
- `mid-b` lulus (overuse 0, verify LULUS). `large` boleh belum lulus, tetapi overuse harus turun dibanding baseline, dan angkanya dicatat.

## Knowledge yang dipakai di tahap ini
K1, K2, K4, K6 (dimuat per task sesuai daftar "Baca").
