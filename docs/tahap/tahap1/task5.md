# Tahap1 · Task5: Generator board, benchmark runner, CLI berflag (JSON)

STATUS: TODO

## Tujuan
Menyediakan cara terotomasi untuk mengukur router dan memanggilnya dari luar (Python/Optuna di tahap 3).

## Baca
- K4, K6 (hanya ini)

## Boleh ubah
- `src/core/` (file baru `generator.hpp/.cpp`), `src/app/cli_main.cpp`, `tools/` (baru), `CMakeLists.txt`, `tests/`

## Jangan ubah
- Logika router dan `verify()`.

## Langkah
1. Pindahkan `makeRandomBoard` dari `cli_main.cpp` ke `src/core/generator.hpp/.cpp` (parameter: w, h, jumlah net, seed). Hasil harus identik dengan sebelumnya untuk seed yang sama.
2. CLI menerima flag: `--w --h --nets --seed --maxIter --viaCost --bendCost --histInc --presInit --presMult --order <hpwl_desc|hpwl_asc|random> --svg <path> --json`.
   Argumen posisional lama (`W H NETS SEED out.svg`) tetap didukung.
3. Dengan `--json`, CLI mencetak SATU baris JSON ke stdout, berisi: `ok, verify, completion, routed, total, overused, vias, length, iterations, ms` dan parameter yang dipakai. Pesan lain ke stderr.
4. Buat `tools/benchmark.sh` (atau skrip Python tanpa dependensi) yang menjalankan lima benchmark baku (K6) dan menulis `benchmark_results.csv` + tabel ringkas ke stdout.
5. Test: keluaran `--json` valid dan berisi semua kunci; seed sama menghasilkan board dan hasil sama.

## Kriteria selesai
- Build bersih, `ctest` lulus.
- `tools/benchmark.sh` menghasilkan CSV 5 baris.
- Baseline K6 tetap tereproduksi (status lulus/gagal sama).
- Keluaran JSON bisa dibaca `python3 -c "import json,sys; json.loads(sys.stdin.read())"`.

## Verifikasi
```
./build/silkroute_cli --w 60 --h 40 --nets 40 --seed 1 --json | python3 -c "import json,sys; print(json.loads(sys.stdin.read()))"
bash tools/benchmark.sh
```

## Setelah selesai
CURRENT berikutnya: `tahap1/task6`.
