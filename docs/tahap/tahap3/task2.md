# Tahap3 · Task2: Tuning dengan Optuna

STATUS: DONE

> Catatan ulang (2026-12-01): hasil v1 tidak diadopsi karena validasi 4/5 → 3/5
> (mid-b gagal). Artefak v1 diarsipkan di `ml_training/archive/task2_v1/`.
>
> Hasil v2 (100 trial, seed Optuna 12345, board tuning lebih sulit + orderSeed
> 1-3 untuk order random): best objective 46144.61, tetapi validasi tetap
> **4/5 default vs 3/5 tuned** (mid-b regresi overuse 2). `best_params.json`
> ditandai `adopted=false`; default dipertahankan. Detail:
> `ml_training/TUNING_REPORT.md`.

## Tujuan
Mencari `RouterParams` (viaCost, bendCost, histInc, presInit, presMult, maxIter, order) yang meningkatkan hasil di benchmark.

## Baca
- K5, K6 (hanya ini)

## Boleh ubah
- `ml_training/` saja (kecuali bug di CLI yang menghalangi, laporkan dulu)

## Jangan ubah
- Router, `verify()`, definisi benchmark baku.

## Langkah
1. Pasang Optuna (`pip install optuna`). Jika tidak bisa dipasang, laporkan dan pakai random search sebagai pengganti.
2. `ml_training/tune.py`: objective memanggil `silkroute_cli --json` pada set board TUNING (seed berbeda dari 5 benchmark baku, mis. seed 100-119 pada ukuran bervariasi).
3. Objective (K5): hasil tidak valid (`verify` gagal / overuse > 0 / net gagal) dihukum jauh lebih berat daripada panjang, via, dan waktu.
4. Jalankan >= 100 trial. Simpan parameter terbaik ke `ml_training/best_params.json` beserta objective terbaik dan seed Optuna.
5. Validasi pada 5 benchmark BAKU (yang tidak dipakai saat tuning) dan bandingkan dengan parameter default.

## Kriteria selesai
- `best_params.json` ada dan berisi semua parameter + nilai objective.
- Tabel perbandingan (default vs tuned) pada 5 benchmark baku: completion, overuse, via, length, ms.
- Laporan menyatakan apakah tuning membantu. Jika tidak, katakan apa adanya.

## Verifikasi
```
python3 ml_training/tune.py --trials 100
cat ml_training/best_params.json
```

## Setelah selesai
CURRENT berikutnya: `tahap3/task3`.
