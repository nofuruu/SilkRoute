# STATE (penunjuk posisi, diperbarui oleh agent dan user)

CURRENT: tahap2/task5
TAHAP_AKTIF: tahap2
KNOWLEDGE_DIMUAT: K4
KNOWLEDGE_DIBUANG: K1, K2, K3, K6
SELESAI: tahap1/task1, tahap1/task2, tahap1/task3, tahap1/task4, tahap1/task5, tahap1/task6, tahap2/task1, tahap2/task2, tahap2/task3, tahap2/task4
BLOCKED: (tidak ada)
CATATAN_TERAKHIR: Task2/task4 selesai: Mode {Cepat=10, Seimbang=40, Optimal=100} via `presetFor(Mode)` + flag `--mode` di CLI; dropdown mode + waktu routing (ms) di panel. ctest lulus (test preset: maxIter terurut).
mid-b: Cepat 110.0 ms overuse 13 GAGAL; Seimbang 238.3 ms overuse 0 LULUS; Optimal 244.6 ms overuse 0 LULUS → Cepat lebih cepat dari Optimal (angka tercatat).

## Ringkasan tahap yang sudah selesai

Tahap 1 selesai (6 task). Router headless A* + PathFinder dengan negotiated congestion bekerja. Baseline 5 benchmark terukur. verify() dipindah ke src/core/, dipakai CLI + test (Catch2+ctest, 10 case). CLI support flag + --json. tools/benchmark.sh CSV 5 baris. bendCost=1.0 default (turns 380→111 small). NetOrder strategi bergantian. Task6: prioritas net bentrok membuat mid-b konvergen (overuse 1→0, LULUS), large overuse 480→414. Build + ctest lulus tanpa warning.

## Catatan Perubahan (Changelog)

> Aturan: setiap lanjut task/fase wajib mencatat 3 item di baris changelog: (1) status posisi (`CURRENT`/`SELESAI`), (2) ringkasan perubahan, (3) angka baseline/metrik bila berubah; perbarui juga tabel **Baseline terkini**.

| Tanggal | Perubahan (status + ringkasan + metrik) | File |
|---|---|---|
| — | (backfill) Tahap 1 (task1–6) SELESAI: router A*+PathFinder, verify() ke core, Catch2+ctest, CLI flag+JSON, benchmark.sh, bendCost, ordering, prioritas net bentrok. Baseline akhir: small/mid-a/mid-b/mid-c LULUS, large GAGAL (overuse 414) | `src/router/`, `src/core/`, `src/app/cli_main.cpp`, `tools/benchmark.sh`, `tests/` |
| — | (backfill) `tahap2/task1` SELESAI: GUI skeleton ImGui+GLFW+OpenGL 3.3 via FetchContent, opsi SILKROUTE_BUILD_GUI, panel versi+FPS. Build ON/OFF OK, ctest lulus | `src/app/gui_main.cpp`, `src/ui/panel.{hpp,cpp}`, `src/render/renderer.{hpp,cpp}`, `CMakeLists.txt` |
| 2026-11-27 | CURRENT tetap `tahap2/task2`: tambah skrip pemintas `run.sh` (build, build-gui, run-cli, run-json, run-gui, test, bench, clean, help) untuk Linux/macOS/Windows (Git Bash/MSYS2/WSL) | `run.sh` |
| 2026-11-27 | `tahap2/task2` SELESAI, CURRENT→`tahap2/task3`: renderer board ter-batch (VBO per layer/jenis, shader SDF lingkaran), kamera pan/zoom berpusat kursor, toggle layer di panel, rebuild hanya saat dirty. Tambah glad2 loader, `--frames N` + `--shot`. Frame time pan/zoom: avgWallMs 16.55, avgRenderMs 0.046, rebuild=1 | `src/render/board_renderer.{hpp,cpp}`, `src/render/camera.hpp`, `src/render/renderer.cpp`, `src/ui/panel.{hpp,cpp}`, `src/app/gui_main.cpp`, `CMakeLists.txt` |
| 2026-11-27 | `tahap2/task3` SELESAI, CURRENT→`tahap2/task4`: router `RouteProgress` + `setProgressCallback` (batal bila return false, tanpa GUI); GUI routing di `std::thread` pada salinan board, snapshot per iterasi via mutex, tombol Route/Batal, panel status/iterasi/overuse/verify. UI responsif saat routing large (avgRunningWallMs 16.83, maxWallMs 50.5), batal berhenti iter 6 | `src/router/router.{hpp,cpp}`, `src/ui/panel.{hpp,cpp}`, `src/app/gui_main.cpp`, `tests/test_verify.cpp` |
| 2026-11-27 | CURRENT tetap `tahap2/task4`: sisipkan aturan wajib 3-item changelog, backfill entri Tahap 1 + `tahap2/task1`, dan tambah tabel Baseline terkini (small 66.5, mid-a 115.3, mid-b 320.2, mid-c 89.6, large 5820.7 ms / overuse 414 GAGAL) | `AGENTS.md`, `docs/STATE.md` |
| 2026-11-27 | `tahap2/task4` SELESAI, CURRENT→`tahap2/task5`: `presetFor(Mode)` (Cepat=10/Seimbang=40/Optimal=100) + `--mode` di CLI, dropdown mode + waktu routing di panel. mid-b: Cepat 110.0 ms overuse 13 GAGAL, Seimbang 238.3 ms LULUS, Optimal 244.6 ms LULUS (Cepat < Optimal) | `src/router/router.{hpp,cpp}`, `src/app/cli_main.cpp`, `src/app/gui_main.cpp`, `src/ui/panel.{hpp,cpp}`, `tests/test_verify.cpp` |

## Baseline router (isi setelah tahap1/task1)

| Benchmark | Grid | Net | Seed | routed | overuse | verify | ms |
|---|---|---|---|---|---|---|---|
| small | 60x40 | 40 | 1 | 40/40 | 0 | LULUS | 58.1 |
| mid-a | 60x40 | 60 | 2 | 60/60 | 0 | LULUS | 79.8 |
| mid-b | 60x40 | 60 | 3 | 60/60 | 3 | GAGAL | 229.7 |
| mid-c | 60x40 | 60 | 4 | 60/60 | 0 | LULUS | 96.6 |
| large | 100x70 | 150 | 7 | 150/150 | 479 | GAGAL | 2136.6 |

## Baseline terkini (terukur setelah tahap2/task3)

| Benchmark | Grid | Net | Seed | routed | overuse | iter | via | length | ms | verify |
|---|---|---|---|---|---|---|---|---|---|---|
| small | 60x40 | 40 | 1 | 40/40 | 0 | 9 | 16 | 1668 | 66.5 | LULUS |
| mid-a | 60x40 | 60 | 2 | 60/60 | 0 | 11 | 35 | 2330 | 115.3 | LULUS |
| mid-b | 60x40 | 60 | 3 | 60/60 | 0 | 33 | 96 | 3092 | 320.2 | LULUS |
| mid-c | 60x40 | 60 | 4 | 60/60 | 0 | 10 | 50 | 2540 | 89.6 | LULUS |
| large | 100x70 | 150 | 7 | 150/150 | 414 | 40 | 629 | 12694 | 5820.7 | GAGAL |

## Mode kecepatan (tahap2/task4)

| Benchmark | Mode | maxIter | iter | overuse | ms | verify |
|---|---|---|---|---|---|---|
| small | Cepat | 10 | 9 | 0 | 40.6 | LULUS |
| small | Seimbang | 40 | 9 | 0 | 34.5 | LULUS |
| small | Optimal | 100 | 9 | 0 | 35.3 | LULUS |
| mid-b | Cepat | 10 | 10 | 13 | 110.0 | GAGAL |
| mid-b | Seimbang | 40 | 33 | 0 | 238.3 | LULUS |
| mid-b | Optimal | 100 | 33 | 0 | 244.6 | LULUS |

Catatan: `small` semua mode konvergen di iterasi 9 (ms bervariasi karena noise). Pada `mid-b`, Cepat lebih cepat (110 vs 245 ms) tetapi menyisakan overuse — sesuai K4 (berhenti dini, sisa overuse dilaporkan).
