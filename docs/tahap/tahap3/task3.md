# Tahap3 · Task3: Preset hasil tuning di C++

STATUS: TODO

## Tujuan
C++ bisa memuat parameter router dari JSON, sehingga hasil tuning dipakai CLI dan GUI.

## Baca
- K5 (hanya ini)

## Boleh ubah
- `src/router/` (fungsi `loadParams`), `src/app/cli_main.cpp` (flag `--params <file>`), `data/presets/` (baru), `CMakeLists.txt`, `tests/`

## Jangan ubah
- Logika cost/PathFinder, `verify()`.

## Langkah
1. Tambah `RouterParams loadParams(const std::string& jsonPath)`. Gunakan parser JSON ringan (nlohmann_json via FetchContent, atau parser minimal sendiri). Kunci yang tidak ada memakai nilai default.
2. Flag CLI `--params file.json`; flag eksplisit lain menimpa nilai dari file.
3. Salin `ml_training/best_params.json` ke `data/presets/tuned.json` (format sama).
4. Test: file valid dimuat benar; kunci hilang memakai default; file rusak menghasilkan error yang jelas (bukan crash).
5. Jika GUI sudah ada: tambahkan mode "Tuned" yang memuat preset ini (jangan paksa bila GUI belum ada).

## Kriteria selesai
- `ctest` lulus.
- `silkroute_cli --params data/presets/tuned.json ... --json` memberi hasil sama dengan memberi parameter yang sama lewat flag (bukti: dua perintah, satu tabel).

## Verifikasi
```
cmake --build build && ctest --test-dir build --output-on-failure
```

## Setelah selesai
CURRENT berikutnya: `tahap3/task4` (opsional). Jika tidak cukup waktu, tandai `SKIPPED` dan lompat ke `tahap3/task5`.
