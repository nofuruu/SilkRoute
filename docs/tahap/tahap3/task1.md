# Tahap3 · Task1: Dataset fitur + hasil

STATUS: DONE

## Tujuan
Menghasilkan dataset (CSV) dari board sintetis: fitur board, parameter router, dan metrik hasil.

## Baca
- K5, K6 (hanya ini)

## Boleh ubah
- `ml_training/` (baru), `tools/`, `src/core/` (fungsi fitur, tanpa GUI), `src/app/cli_main.cpp` (flag), `tests/`

## Jangan ubah
- Router dan `verify()`.

## Langkah
1. Tambah fungsi `BoardFeatures extractFeatures(const Board&)` di `core/`: ukuran, jumlah net, rata-rata pin per net, rata-rata/maks HPWL, kepadatan pin (pin / luas), rasio net panjang.
2. Tambah flag CLI `--features` agar keluaran `--json` menyertakan fitur board.
3. Buat `ml_training/generate_dataset.py` (hanya library standar atau numpy): sapu ukuran board, jumlah net, seed, dan beberapa kombinasi `RouterParams`; panggil `silkroute_cli --json`; tulis `ml_training/data/dataset.csv`.
4. Dataset minimal 300 baris. Sertakan kolom `ok`, `overused`, `vias`, `length`, `ms`.
5. Test: `extractFeatures` deterministik untuk board yang sama.

## Kriteria selesai
- `ctest` lulus.
- `dataset.csv` ada, >= 300 baris, tanpa nilai kosong, dengan kolom fitur + parameter + metrik.
- Jangan commit dataset besar (> 5 MB). Tambahkan ke `.gitignore` bila perlu.

## Verifikasi
```
python3 ml_training/generate_dataset.py --rows 300
python3 -c "import csv;r=list(csv.DictReader(open('ml_training/data/dataset.csv')));print(len(r), list(r[0].keys()))"
```

## Setelah selesai
CURRENT berikutnya: `tahap3/task2`.

## SISIPAN
- `[SISIPAN-1]` UI Polish besar → lihat `docs/sisipan-ui-polish.md`.
  Dikerjakan di luar roadmap; `CURRENT` tetap `tahap3/task2` sampai SISIPAN selesai.
