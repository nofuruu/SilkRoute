# Tahap 3: ML ringan

Waktu: ~minggu 3. Prasyarat: tahap 1 `DONE` (CLI berflag + JSON + benchmark). Tahap 2 tidak wajib untuk task1-3.

## Tujuan
Memakai ML untuk memperbaiki router secara TERUKUR, dengan jalur paling murah dulu (tuning parameter), dan membandingkannya jujur dengan baseline.

## Urutan task
1. task1: ekspor fitur board + hasil routing (dataset)
2. task2: Optuna mencari `RouterParams` terbaik
3. task3: preset hasil tuning dimuat di C++ (JSON)
4. task4: (OPSIONAL) prediktor kemacetan -> ONNX -> bias cost
5. task5: laporan perbandingan sebelum vs sesudah

## Selesai tahap jika
- task1, task2, task3, task5 `DONE` (task4 boleh dilewati dan ditandai `SKIPPED` jika waktu tidak cukup).
- Ada tabel perbandingan: baseline vs hasil tuning pada benchmark yang sama.
- Kesimpulan jujur, termasuk bila tuning tidak membantu.

## Knowledge yang dipakai
K5, K6 (dimuat per task sesuai daftar "Baca").
