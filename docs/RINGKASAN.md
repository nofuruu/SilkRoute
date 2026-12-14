# Ringkasan Silkroute

Silkroute adalah aplikasi desktop **CAD PCB + auto-router** sederhana.
Inti teknologinya: router jalur tembaga di grid berbasis **A\* + PathFinder**
(negosiasi kongesti). ML (Python/Optuna/ONNX) hanya **membimbing** router
(tuning parameter atau bias biaya); setiap hasil tetap diverifikasi oleh
`verify()` di `src/core/`. Narasi lengkap: `docs/ML.md`.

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

Untuk Windows tanpa build: `dist/Silkroute-Setup-0.5.0-win64.exe`
(lihat README bagian installer).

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

### Tahap 3 — ML ringan — SELESAI
| Task | Hasil |
|---|---|
| task1 | Ekspor fitur board → dataset (300 baris) |
| task2 | Tuning Optuna 100 trial (v1 & v2) — tidak diadopsi |
| task3 | Muat preset tuning di C++ (`--params`); mekanisme dipakai, hasil tuning tidak |
| task4 | Prediktor kemacetan CNN → ONNX; hasil negatif, tidak diadopsi |
| task5 | Laporan perbandingan baseline vs tuning (`docs/REPORT.md`) |

Lihat `docs/ML.md` untuk narasi ML lengkap (apa yang dicoba dan kenapa gagal).

### SISIPAN (di luar roadmap)
- UI polish 1 & 2: docking, tema, font/ikon, overlay, toast, file I/O,
  palette komponen, inspector pin, manual routing.
- SISIPAN-3 (2026-12-09): start page dengan splash loading nyata (menunggu
  font + buffer GPU + frame awal), daftar proyek terbaru, template PCB
  (Sensor Node, Kosong), insert teks & geometri, `./run.sh` satu perintah,
  pembersihan repo. Klik di luar kartu tidak menembus ke workspace.
- SISIPAN-4 (2026-12-10): tambal MVP — verify net <2 pin, net locked, laporan
  per-net, cegah komponen tumpuk, peringatan kapasitas, selftest integrasi,
  demo (`docs/DEMO.md`), dan narasi ML (`docs/ML.md`).
- SISIPAN-5 (2026-12-11): dukungan jumlah layer (`makeRandomBoard` + `--layers`)
  dan benchmark `large` memakai 4 layer sehingga LULUS (overuse 0). 2 layer
  dicatat sebagai batas historis (overuse 414).
- SISIPAN-6 (2026-12-12): tampilan board profesional — mode **Protoboard**
  (ikut tema) dan **PCB hijau** (solder mask + silkscreen + mounting hole),
  body/detail komponen, label ref lebih terbaca, toggle grid, lebar jalur.
  Installer Windows `0.5.0` (MinGW-w64 statis + NSIS) tersedia di `dist/` dan
  diuji via Wine: install, autoroute `verify=OK`, uninstall bersih.
- SISIPAN-9 (2026-12-13): DRC clearance/copper width + Run DRC, GUI 2–4 layer,
  bahasa EN/ID, file terbaru, kontrol delete jelas, clipping overlay,
  Space+scroll pan, warna jalur per-net & override warna per-layer. Installer Windows diperbarui ke `0.5.2` di `dist/`
  (diuji via Wine: install, autoroute 4-layer `verify=OK`, uninstall bersih).

## Baseline router terakhir

| Benchmark | Grid | Layer | Net | overuse | verify |
|---|---|---|---|---|---|
| small | 60x40 | 2 | 40 | 0 | LULUS |
| mid-a | 60x40 | 2 | 60 | 0 | LULUS |
| mid-b | 60x40 | 2 | 60 | 0 | LULUS |
| mid-c | 60x40 | 2 | 60 | 0 | LULUS |
| large | 100x70 | 4 | 150 | 0 | LULUS |

`large` pada 2 layer tetap GAGAL (overuse 414) — board itu over-capacity;
pada 4 layer LULUS. Tuning Optuna **tidak** mengalahkan default pada validasi
benchmark, sehingga default dipertahankan (lihat `ml_training/TUNING_REPORT.md`).

Ambang peringatan kapasitas (`capacityWarning`) memakai >80 net multi-pin atau
`w*h*nets` > 500.000. Dasar: mid-b (60×40, 60 net ≈ 144.000) masih LULUS,
sedangkan large (100×70, 150 net ≈ 1.050.000) butuh 4 layer dan tetap diberi
peringatan. Ambang dipilih agar board berisiko diberi peringatan lebih awal
tanpa mengganggu template kecil.

## Struktur folder

```
src/core/     data board, verify, DRC, IO, komponen, template (tanpa GUI)
src/router/   grid, A*, PathFinder, ordering (tanpa GUI)
src/ml/       inference ONNX + bias kemacetan (opsional)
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
