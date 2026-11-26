# Tahap1 · Task2: Unit test + `verify()` di core

STATUS: TODO

## Tujuan
Memindahkan checker ke `src/core/` agar dipakai bersama oleh CLI, test, dan nanti GUI, serta menambah unit test.

## Baca
- K1 (hanya ini)

## Boleh ubah
- `CMakeLists.txt`, `src/core/` (file baru `verify.hpp/.cpp`), `src/app/cli_main.cpp`, `tests/` (baru), `.gitignore`, `README.md` (baru)

## Jangan ubah
- Logika router di `src/router/`.

## Langkah
1. Buat `src/core/verify.hpp/.cpp` dengan `struct VerifyResult { bool ok; std::string message; }` dan `VerifyResult verify(const Board&)`. Pindahkan logika dari `cli_main.cpp` (tidak ada sel dipakai >1 net, tiap net terhubung, semua pin terjangkau). Tambahkan `verify.cpp` ke `silkroute_core`.
2. Ubah `cli_main.cpp` agar memakai `verify()` dari core.
3. Tambah framework test (Catch2 atau GoogleTest via FetchContent) + target `silkroute_tests`, daftarkan ke `ctest`.
4. Tulis test minimal:
   - Dua net sederhana yang tidak bertemu: routed, verify OK.
   - Dua net yang harus saling menyilang: harus memakai via, verify OK.
   - Board yang mustahil (mis. pin terkurung pad net lain): `ok == false`, TIDAK crash.
   - `verify()` menolak board dengan dua net memakai sel yang sama (buat manual).
5. Tambah `.gitignore` (build/, *.svg) dan `README.md` singkat (cara build dan run).

## Kriteria selesai
- Build bersih tanpa warning.
- `ctest` lulus semua test.
- `cli_main.cpp` tidak lagi punya implementasi `verify` sendiri.
- `src/core/` dan `src/router/` tidak meng-include header GUI.
- Baseline K6 tetap sama (jalankan ulang `60 40 40 1` dan `60 40 60 3`).

## Verifikasi
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build --output-on-failure
```

## Setelah selesai
CURRENT berikutnya: `tahap1/task3`.
