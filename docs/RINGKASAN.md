# Ringkasan Silkroute

Silkroute adalah aplikasi desktop **CAD PCB + auto-router** sederhana.
Inti teknologinya: router jalur tembaga di grid berbasis **A\* + PathFinder**
(negosiasi kongesti). ML (Python/Optuna) hanya dipakai untuk **tuning parameter**
router; setiap hasil tetap diverifikasi oleh `verify()` di `src/core/`.

## Cara jalan (singkat)

```sh
git clone <repo> && cd silkroute
./run.sh
```

Perintah di atas mengonfigurasi + build GUI (dependensi diunduh otomatis oleh
CMake), lalu membuka layar awal untuk memilih template PCB.

- `./run.sh test` — unit test.
- `./run.sh run-cli 60 40 60 3 /tmp/b.svg` — router headless.
- `./run.sh bench` — 5 benchmark baku.

## Tahapan & task

### Tahap 1 — Router kuat (headless) — SELESAI
| Task | Hasil |
|---|---|
| task1 | Reproduksi baseline + shell verifikasi |
| task2 | `verify()` pindah ke `src/core/`, Catch2 + ctest |
| task3 | Bend penalty pada A\* |
| task4 | Strategi urutan net (HPWL desc/asc/random) |
| task5 | Generator board + benchmark + CLI berflag/JSON |
| task6 | Prioritas net bentrok: mid-b konvergen (overuse 0) |

### Tahap 2 — GUI interaktif — SELESAI
| Task | Hasil |
|---|---|
| task1 | Skeleton ImGui + GLFW + OpenGL 3.3 |
| task2 | Renderer batched, pan/zoom, toggle layer |
| task3 | Routing di worker thread + progres live + batal |
| task4 | Mode Cepat/Seimbang/Optimal + panel statistik |
| task5 | Placement manual + undo/redo (Command pattern) |

### Tahap 3 — ML ringan — SELESAI (kecuali task3)
| Task | Hasil |
|---|---|
| task1 | Ekspor fitur board → dataset (300 baris) |
| task2 | Tuning Optuna 100 trial (v1 & v2) |
| task3 | *(belum)* Memuat preset tuning di C++ — tuning tidak diadopsi |
| task4 | *(opsional/dilewati)* ONNX predictor |
| task5 | Laporan perbandingan baseline vs tuning |

### SISIPAN (di luar roadmap)
- UI polish 1 & 2: docking, tema, font/ikon, overlay, toast, file I/O,
  palette komponen, inspector pin, manual routing.
- SISIPAN-3 (2026-12-09): start page dengan splash loading nyata (menunggu
  font + buffer GPU + frame awal), template berfokus PCB (Demo PCB, LED Matrix,
  Sensor Node, Kosong), insert teks & geometri, `./run.sh` satu perintah,
  pembersihan repo. Klik di luar kartu tidak menembus ke workspace.

## Baseline router terakhir

| Benchmark | Grid | Net | overuse | verify |
|---|---|---|---|---|
| small | 60x40 | 40 | 0 | LULUS |
| mid-a | 60x40 | 60 | 0 | LULUS |
| mid-b | 60x40 | 60 | 0 | LULUS |
| mid-c | 60x40 | 60 | 0 | LULUS |
| large | 100x70 | 150 | 414 | GAGAL (diketahui) |

Tuning Optuna **tidak** mengalahkan default pada validasi benchmark, sehingga
default dipertahankan (lihat `ml_training/TUNING_REPORT.md`).

Ambang peringatan kapasitas (`capacityWarning`) memakai >80 net multi-pin atau
`w*h*nets` > 500.000. Dasar: mid-b (60×40, 60 net ≈ 144.000) masih LULUS,
sedangkan large (100×70, 150 net ≈ 1.050.000) GAGAL dengan overuse 414. Ambang
dipilih di antara keduanya agar board berisiko diberi peringatan lebih awal
tanpa mengganggu template kecil.

## Struktur folder

```
src/core/     data board, verify, DRC, IO, komponen, template (tanpa GUI)
src/router/   grid, A*, PathFinder, ordering (tanpa GUI)
src/ml/       (rencana) inference ONNX
src/render/   renderer OpenGL board + overlay
src/ui/       panel ImGui + layar awal
src/app/      gui_main.cpp, cli_main.cpp
tests/        unit test Catch2
ml_training/  dataset + Optuna (Python)
tools/        benchmark
docs/         STATE.md, RINGKASAN.md, knowledge, riwayat tahap
```

## Kontrol penting

- `R` route, `Esc` batal/select, `F` zoom-to-fit, `+/-` zoom.
- `P` place komponen, `M` manual route, `T` teks, `G` shape.
- `Ctrl+Z/Y` undo/redo, `Ctrl+S/O/N` simpan/buka/baru.
- Drag kiri: geser komponen/pin; tombol tengah/kanan: pan; scroll: zoom.
