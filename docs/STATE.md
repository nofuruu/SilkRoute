# STATE (penunjuk posisi, diperbarui oleh agent dan user)

CURRENT: (selesai — MVP 3 tahap + SISIPAN-1..6 rampung)
TAHAP_AKTIF: (tidak ada)
KNOWLEDGE_DIMUAT: K2, K4
KNOWLEDGE_DIBUANG: K1, K3, K5, K6
SELESAI: [SISIPAN-6], tahap1/task1, tahap1/task2, tahap1/task3, tahap1/task4, tahap1/task5, tahap1/task6, tahap2/task1, tahap2/task2, tahap2/task3, tahap2/task4, tahap2/task5, tahap3/task1, tahap3/task2, tahap3/task3, tahap3/task4, tahap3/task5, [SISIPAN-1], [SISIPAN-2], [SISIPAN-3], [SISIPAN-4], [SISIPAN-5]
BLOCKED: (tidak ada)
CATATAN_TERAKHIR: `[SISIPAN-6]` SELESAI: mode tampilan Protoboard/PCB hijau, body komponen + silkscreen, grid/tema, dan installer Windows 0.5.0.
CATATAN_TERAKHIR: Installer cross-build (MinGW-w64 + NSIS) diuji via Wine: install, autoroute verify=OK, uninstall bersih; layout ImGui disimpan di `%APPDATA%`.
CATATAN_TERAKHIR: Baseline router tidak berubah (5/5 LULUS; large 4L overuse 0); ctest lulus.

## Ringkasan tahap yang sudah selesai

Tahap 1 selesai (6 task). Router headless A* + PathFinder dengan negotiated congestion bekerja. Baseline 5 benchmark terukur. verify() dipindah ke src/core/, dipakai CLI + test (Catch2+ctest, 10 case). CLI support flag + --json. tools/benchmark.sh CSV 5 baris. bendCost=1.0 default (turns 380→111 small). NetOrder strategi bergantian. Task6: prioritas net bentrok membuat mid-b konvergen (overuse 1→0, LULUS), large overuse 480→414. Build + ctest lulus tanpa warning.

Tahap 2 selesai (5 task). GUI ImGui + GLFW + OpenGL 3.3 via FetchContent (glad2 loader). Renderer batched per layer/jenis (track/pad/via, SDF lingkaran), pan/zoom, toggle layer, rebuild hanya saat dirty. Routing di worker thread + progres live + batal (UI tetap ~60fps saat large). Mode Cepat/Seimbang/Optimal + panel statistik. Placement manual (drag pin) + undo/redo (Command pattern, header-only). Build GUI ON/OFF bersih; ctest lulus; large tetap GAGAL (known).

Tahap 3 selesai (5 task). Dataset fitur 300 baris + tuning Optuna v1/v2 (100 trial) tidak diadopsi karena regresi mid-b. Preset tuning dimuat C++ via `--params`; mekanisme dipakai, nilai tidak. Prediktor kemacetan CNN→ONNX (Pearson val 0.3377) sebagai `initialHist` juga tidak diadopsi (mid-b GAGAL). `docs/REPORT.md` membandingkan baseline awal `0c425ab` (3/5 valid), default (4/5), dan tuned (3/5); default dipertahankan.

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
| 2026-11-27 | `tahap2/task5` SELESAI (tahap 2 SELESAI), CURRENT→`tahap3/task1`: Command/CommandStack + MovePinCommand (header-only) dengan validasi & undo route; GUI drag pin + Undo/Redo (tombol + Ctrl+Z/Y), sinkron board setelah route. ctest lulus (2 test command). Build GUI ON/OFF bersih | `src/core/commands/`, `src/ui/panel.{hpp,cpp}`, `src/app/gui_main.cpp`, `tests/test_verify.cpp` |
| 2026-11-27 | `tahap3/task1` SELESAI, CURRENT→`tahap3/task2`: `extractFeatures` (header-only) + flag `--features` pada JSON; `ml_training/generate_dataset.py` menghasilkan `dataset.csv` 300 baris (33 kolom, 0 kosong, 36.7 KB, ok 243/300). ctest lulus (3 test fitur). Router/verify tidak diubah | `src/core/features.hpp`, `src/app/cli_main.cpp`, `ml_training/generate_dataset.py`, `tests/test_verify.cpp`, `.gitignore` |
| 2026-11-27 | CURRENT tetap `tahap3/task2`: mulai `[SISIPAN-1]` UI Polish besar (di luar roadmap) — dokumen `docs/sisipan-ui-polish.md`, 6 fase (shell/dock, tema+font+ikon, kanvas, feedback animasi, file I/O, verifikasi). `tahap3/task2` ditunda sampai SISIPAN selesai | `docs/sisipan-ui-polish.md`, `docs/tahap/tahap3/task1.md`, `docs/STATE.md` |
| 2026-11-28 | `[SISIPAN-1]` Fase 1 SELESAI (CURRENT tetap `tahap3/task2`): app shell docking — menu bar, `DockBuilder` layout default + "Reset layout", panel Routing/Board/Status, Canvas `NoBackground` dengan `glViewport`+`glScissor`, kamera & mouse relatif kanvas (HiDPI). Smoke 1280x720: avgWallMs 16.6 (idle) / 16.8 (autoroute), rebuild=1 idle; large overuse 414 (known GAGAL) | `src/ui/*`, `src/app/gui_main.cpp`, `CMakeLists.txt`, `docs/sisipan-ui-polish.md` |
| 2026-11-28 | `[SISIPAN-1]` Fase 2 SELESAI: tema gelap/terang, font DejaVu + merge ikon Font Awesome (private-use, fallback default), tooltip, shortcut (R/Esc/F/+/-/1/2/Ctrl+Z/Y/S/O/N), tombol + menu Zoom to fit. Smoke avgWallMs 16.8, rebuild=1 | `src/ui/theme.*`, `src/ui/icons.hpp`, `src/ui/*_panel.cpp`, `assets/fonts/*`, `CMakeLists.txt` |
| 2026-11-28 | `[SISIPAN-1]` Fase 3 SELESAI: `OverlayRenderer` (grid LOD, outline board + origin), highlight net hover/terpilih, slider opasitas layer, MSAA 4x (GLFW sample 4), `BoardIndex` O(1) hit-test. Smoke idle avgWallMs 18.9; autoroute 600 frame overuse 414 (known), highlight N0 terverifikasi via `--select-net` | `src/render/overlay_renderer.*`, `src/render/board_renderer.*`, `src/app/gui_main.cpp`, `src/ui/board_panel.cpp` |
| 2026-11-28 | `[SISIPAN-1]` Fase 4 SELESAI: progress bar iterasi/maxIter (interpolasi halus), spinner "Routing..." + elapsed di kanvas, toast selesai/gagal/batal. Smoke: spinner di iter 9/40 (2.1 s), toast "Routing gagal (overuse 414)" muncul; avgWallMs ~17 | `src/ui/*`, `src/app/gui_main.cpp` |
| 2026-11-28 | `[SISIPAN-1]` Fase 5 SELESAI: `board_io` `.srboard` (simpan/muat + validasi), `writeSvg` dipindah ke `core/io/svg.hpp` (CLI tetap), modal File New/Open/Save As/Export, title file + `*` dirty, `--selftest-ui` (canvas 679x579, save/load same=1, svg=1). ctest lulus (2 test IO) | `src/core/io/*`, `src/ui/file_dialogs.*`, `src/app/*`, `tests/test_verify.cpp`, `CMakeLists.txt` |
| 2026-11-28 | `[SISIPAN-1]` SELESAI (STATUS DONE), CURRENT tetap `tahap3/task2`: Fase 6 verifikasi — `run.sh build/test/build-gui` lulus (20 test, 3261 assertion), smoke 60 frame avgWallMs 17.4, 400 frame autoroute overuse 414 (known, verify GAGAL), `--selftest-ui` canvas 679x579 save/load same=1 svg=1. Siap lanjut Optuna | `docs/sisipan-ui-polish.md`, `docs/STATE.md` |
| 2026-11-28 | `tahap3/task2` SELESAI, CURRENT→`tahap3/task3`: Optuna TPE 100 trial (seed 12345) pada 5 board tuning seed 100-104. Best: maxIter 85, viaCost 11.18, bendCost 1.76, histInc 0.30, presInit 1.97, presMult 1.07, order random (objective 2521.19). Validasi 5 benchmark: default valid 4/5 vs tuned 3/5 → **tuning tidak diadopsi**. Baseline default tidak berubah | `ml_training/tune.py`, `ml_training/best_params.json`, `ml_training/tuning_report.json`, `ml_training/TUNING_REPORT.md` |
| 2026-12-01 | `[SISIPAN-2]` SELESAI, CURRENT→`tahap3/task2` (ulang): Nav panel pusat kontrol, palette komponen (R/C/LED/LCD/Header/TestPoint), inspector net pin editable, manual routing pin→waypoint→pin + undo/redo, polish font/hint/toast. Metrik: 26 test/3338 assertion lulus (dari 20 test/3261), `build-gui` bersih, `large` tetap overuse 414 (verify GAGAL, known). Baseline tidak berubah; hasil tuning v1 diarsipkan | `docs/sisipan-ui-polish-2.md`, `src/core/{board.hpp,components/,commands/,io/board_io.cpp}`, `src/ui/{nav_panel.*,board_panel.*,app_ui.cpp,theme.cpp,ui_state.hpp}`, `src/app/gui_main.cpp`, `tests/test_verify.cpp`, `CMakeLists.txt`, `ml_training/archive/task2_v1/` |
| 2026-12-01 | `tahap3/task2` SELESAI (ulang), CURRENT→`tahap3/task3`: tuning v2 100 trial seed 12345 pada 5 board seed 110-an (2 board overuse>0), order random diuji orderSeed 1-3, `W_MS` 1.0, adopsi dijaga tanpa regresi. Best objective 46144.61 (maxIter 60/random) tetapi validasi **4/5 default vs 3/5 tuned** (mid-b overuse 2; kandidat maxIter<=40 juga gagal mid-b) → **tidak diadopsi**, default dipertahankan. Baseline tidak berubah | `ml_training/tune.py`, `ml_training/best_params.json` (`adopted=false`), `ml_training/tuning_report.json`, `ml_training/TUNING_REPORT.md`, `docs/tahap/tahap3/task2.md` |
| 2026-12-09 | `[SISIPAN-3]` SELESAI (CURRENT tetap `tahap3/task3`): start page full-screen + splash loading nyata (font, buffer GPU, frame awal) lalu launcher template fokus PCB — "Demo PCB" (catu daya 5V) menggantikan Arduino Shield/ESP32; klik di luar kartu tidak menembus workspace; garis animasi logo dihapus. Tool teks & geometri + simpan/muat `.srboard`, flag `--template/--welcome/--demo-annotations`, `./run.sh` default build+run. ctest lulus (29 test/3631 assertion, termasuk test semua template autoroute); 4 template verify OK (Kosong 1, Demo PCB 1, LED 1, Sensor 3 iter); `--selftest-ui` same=1 svg=1. Baseline router tidak berubah (large overuse 414 GAGAL). Repo dirapikan: untrack `build_gui/`, hapus artefak + docs lama, konsolidasi `docs/RINGKASAN.md` + README baru | `src/core/templates.hpp`, `src/core/board.hpp`, `src/core/io/board_io.cpp`, `src/ui/welcome.hpp`, `src/ui/{ui_state,nav_panel,status_bar,icons}.*`, `src/app/gui_main.cpp`, `tests/test_verify.cpp`, `run.sh`, `README.md`, `docs/RINGKASAN.md`, `.gitignore` |
| 2026-12-09 | `[SISIPAN-3]` revisi tampilan PCB (CURRENT tetap `tahap3/task3`): jalur tembaga tipis (slider 0.08–0.50 sel, default 0.20) + pad/via annular ring; label net + ratline MST + label pin komponen terpilih; klik jalur memilih net, status bar menampilkan net hover; tombol hapus jalur & rute manual dari tab Nets (append, tidak menimpa). ctest lulus (29 test/3631 assertion); 4 template verify OK; baseline router tidak berubah | `src/render/board_renderer.*`, `src/ui/{ui_state,nav_panel,board_panel}.hpp`, `src/ui/{nav_panel,board_panel}.cpp`, `src/app/gui_main.cpp` |
| 2026-12-10 | `[SISIPAN-3]` revisi manual routing (CURRENT tetap `tahap3/task3`): klik pin beda net saat manual route membuka konfirmasi sambung; pin tujuan dipindah ke net sumber, indeks net di-resolve ulang, merge + rute disimpan sebagai satu `ReplaceBoardCommand` (undo sekali). Tambah test merge+route+undo. ctest lulus (30 test/3651 assertion); baseline router tidak berubah | `src/app/gui_main.cpp`, `src/ui/ui_state.hpp`, `src/core/commands/component_commands.hpp`, `tests/test_verify.cpp`, `README.md` |
| 2026-12-10 | `tahap3/task3` SELESAI, CURRENT→`tahap3/task4`: `loadParams` (parser JSON minimal, dukung objek `params` bersarang atau datar, kunci hilang=default, file rusak→error jelas) + tambah `src/router/params.{hpp,cpp}`; CLI `--params <file.json>` (flag eksplisit menimpa file) dan perbaikan parsing posisional agar nilai flag tidak terbaca sebagai argumen; preset `data/presets/tuned.json` (salinan `best_params.json`). Bukti: `--params tuned.json` vs flag eksplisit identik (40/40 routed, overuse 0, via 21, length 1646, iter 5); ctest lulus (33 test/3673 assertion). Baseline router tidak berubah | `src/router/params.{hpp,cpp}`, `src/app/cli_main.cpp`, `data/presets/tuned.json`, `CMakeLists.txt`, `tests/test_verify.cpp` |
| 2026-12-10 | `tahap3/task4` SELESAI (hasil negatif), CURRENT→`tahap3/task5`: exporter heatmap 32x32 (`silkroute_export_heatmap`), CNN PyTorch→ONNX (val Pearson 0.3377, MSE 0.01023), inference C++ ONNX Runtime 1.20.1, `RouterParams::initialHist` opsional (default nol, router valid tanpa model). Benchmark bias skala 1.0: `mid-b` regresi LULUS→GAGAL (overuse 0→3), `mid-a` iter 11→9, `large` overuse 414→427; skala 0.1–0.5 juga `mid-b` GAGAL → **bias tidak diadopsi**. ctest lulus (35 test/3697 assertion). Baseline default tidak berubah | `src/ml/`, `src/router/{router.hpp,router.cpp}`, `ml_training/{train_congestion.py,install_onnxruntime.sh,BIAS_BENCHMARK.md,model/}`, `CMakeLists.txt`, `tests/test_verify.cpp` |
| 2026-12-10 | `[SISIPAN-4]` DIMULAI (CURRENT tetap `tahap3/task3`, pengecualian aturan CURRENT): tambal MVP T1–T8 (verify net <2 pin, net locked, laporan kegagalan per net, cegah komponen tumpuk, peringatan kapasitas, selftest integrasi, demo, narasi ML). Satu commit per item. | `src/core/`, `src/router/`, `src/ui/`, `src/app/`, `tests/`, `docs/`, `README.md` |
| 2026-12-10 | `[SISIPAN-4]` SELESAI (T8 narasi ML): `docs/ML.md` menjelaskan peran, hasil, dan alasan tuning + prediktor kemacetan tidak diadopsi; tautan disinkronkan di README/RINGKASAN. Metrik router tidak berubah | `docs/ML.md`, `README.md`, `docs/RINGKASAN.md`, `docs/STATE.md` |
| 2026-12-10 | `tahap3/task5` SELESAI, CURRENT→selesai: `docs/REPORT.md` membandingkan 3 konfigurasi. Baseline awal `0c425ab` valid 3/5 (mid-b overuse 3, large 479), default 4/5 (mid-b LULUS, large 414), tuned 3/5 (mid-b overuse 1, large 476) → default dipertahankan | `docs/REPORT.md`, `docs/tahap/tahap3/task5.md`, `docs/STATE.md` |
| 2026-12-11 | `[SISIPAN-5]` SELESAI, CURRENT→selesai: jumlah layer konfigurabel (`makeRandomBoard(...,layers)`, `--layers`, field JSON `layers`, kolom layer di benchmark), benchmark `large` pindah ke 4 layer. Diagnosis: large 2L over-capacity (~91%), plateau overuse ~414 s/d 200 iter. **Metrik: 5/5 LULUS**; large 4L overuse 0, via 126, length 11573, iter 11, ~1200 ms (2L tetap 414 GAGAL, historis). ctest lulus | `src/core/generator.{hpp,cpp}`, `src/app/cli_main.cpp`, `tools/benchmark.sh`, `tests/test_verify.cpp`, `docs/REPORT.md`, `docs/RINGKASAN.md`, `README.md`, `docs/STATE.md`, `docs/sisipan-5-kapasitas-large.md` |
| 2026-12-12 | `[SISIPAN-6]` SELESAI (CURRENT tetap selesai): tampilan Protoboard/PCB hijau dengan palet tema, body+detail silkscreen komponen, grid/tema/lebar jalur, label ref lebih terbaca; aset diruntime dicari relatif exe; installer Windows `0.5.0` (MinGW-w64 statis + NSIS) diuji via Wine (install, autoroute verify=OK, uninstall bersih). Ukuran: installer 2.0 MB, ZIP 1.7 MB (disertai SHA256SUMS.txt). Baseline router tidak berubah (5/5 LULUS, large 4L overuse 0); ctest lulus | `src/render/{board_style.hpp,component_renderer.*,board_renderer.*,overlay_renderer.*}`, `src/app/gui_main.cpp`, `src/ui/{theme.cpp,ui_state.hpp,board_panel.cpp,app_ui.cpp,status_bar.cpp}`, `assets/{icon.ico,icon.svg,win_resource.rc}`, `packaging/windows/*`, `CMakeLists.txt`, `README.md`, `.gitignore` |

## Baseline router (isi setelah tahap1/task1)

| Benchmark | Grid | Net | Seed | routed | overuse | verify | ms |
|---|---|---|---|---|---|---|---|
| small | 60x40 | 40 | 1 | 40/40 | 0 | LULUS | 58.1 |
| mid-a | 60x40 | 60 | 2 | 60/60 | 0 | LULUS | 79.8 |
| mid-b | 60x40 | 60 | 3 | 60/60 | 3 | GAGAL | 229.7 |
| mid-c | 60x40 | 60 | 4 | 60/60 | 0 | LULUS | 96.6 |
| large | 100x70 | 150 | 7 | 150/150 | 479 | GAGAL | 2136.6 |

> Tabel di atas adalah baseline historis tahap 1 (semua 2 layer). `large`
> 2-layer tetap GAGAL; sejak SISIPAN-5 benchmark baku `large` memakai 4 layer.

## Baseline terkini (terukur setelah SISIPAN-5)

| Benchmark | Grid | Layer | Net | Seed | routed | overuse | iter | via | length | ms | verify |
|---|---|---|---|---|---|---|---|---|---|---|---|
| small | 60x40 | 2 | 40 | 1 | 40/40 | 0 | 9 | 16 | 1668 | 41.6 | LULUS |
| mid-a | 60x40 | 2 | 60 | 2 | 60/60 | 0 | 11 | 35 | 2330 | 82.5 | LULUS |
| mid-b | 60x40 | 2 | 60 | 3 | 60/60 | 0 | 33 | 96 | 3092 | 238.6 | LULUS |
| mid-c | 60x40 | 2 | 60 | 4 | 60/60 | 0 | 10 | 50 | 2540 | 69.3 | LULUS |
| large | 100x70 | 4 | 150 | 7 | 150/150 | 0 | 11 | 126 | 11573 | 1200.1 | LULUS |

> SISIPAN-5: `large` memakai 4 layer (2 layer over-capacity, overuse 414 GAGAL
> secara historis). `small`/`mid-*` tetap 2 layer dan angkanya tidak berubah.
> SISIPAN-2 dan `tahap3/task2` v2 tidak menyentuh `src/router/` atau `verify()`.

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
