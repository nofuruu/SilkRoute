# SISIPAN-1: UI Polish besar (di luar roadmap)

STATUS: DONE
JENIS: SISIPAN (lihat `prompts/PROMPTS.md` §8) — `CURRENT` TIDAK diubah.
CURRENT saat ini: `tahap3/task2` (ditunda sampai SISIPAN ini selesai).
Ditempel ke: `tahap3/task1` (task terakhir yang selesai).
Keputusan user: dialog file = modal ImGui; ikon = bundle icon font; pencatatan = SISIPAN.

## Tujuan
Mengubah GUI dari "tool internal" menjadi aplikasi yang terasa lengkap: sidebar/dock,
menu bar, tema + font + ikon, kanvas ber-grid + highlight, progress animasi, dan file I/O.
Alasan: GUI saat ini plain (satu window ImGui, telemetri teks) — sesuai spec tahap2,
tetapi belum terasa seperti produk.

## Batasan keras
- Router (`src/router/`) dan `verify()` TIDAK diubah.
- `silkroute_core` tetap bebas GUI (ImGui/GLFW/OpenGL).
- Build GUI ON/OFF tetap jalan; `ctest` lulus.
- Satu fase = build + smoke sebelum lanjut (jangan menumpuk).

## Checklist update (semua item)

### Fase 1 — App shell (docking + panel + kanvas)
- [x] Menu bar + `DockSpace` full-viewport.
- [x] Layout default via `DockBuilder` + menu "Reset layout".
- [x] Pecah UI: `app_ui`, `routing_panel`, `board_panel` (info/layer/net list), `canvas_panel`, `status_bar`.
- [x] Kanvas `NoBackground` di node tengah; rect konten → `glViewport`+`glScissor`.
- [x] Kamera & mouse relatif kanvas (pakai skala HiDPI yang sudah ada).
- [x] Build + smoke.

### Fase 2 — Tema, font, ikon, UX dasar
- [x] Style kustom (warna, rounding, padding, border) + toggle dark/light.
- [x] Bundle icon font di `assets/fonts/` (Font Awesome Free Solid, lisensi OFL) + file lisensi.
- [x] Merge glyph ikon ke font teks via `ImFontConfig` (range private-use `0xF000–0xF8FF`); fallback font default.
- [x] Status bar: koordinat sel, zoom, net terpilih, status routing, FPS.
- [x] Tooltip tombol; shortcut: `R` route, `Esc` batal, `Ctrl+Z/Y`, `F` fit, `+/-` zoom, `1/2` layer, `Ctrl+S/O`.
- [x] Tombol "Zoom to fit".
- [x] Build + smoke.

### Fase 3 — Polish kanvas
- [x] Grid (dot/line) dengan LOD (memudar saat zoom-out).
- [x] Outline board + origin.
- [x] Hover-highlight net + highlight net terpilih dari daftar net.
- [x] Layer opacity slider.
- [x] MSAA 4x.
- [x] Opsional: spatial index grid untuk hit-test (menggantikan loop linear di `gui_main.cpp`).
- [x] Build + smoke.

### Fase 4 — Feedback routing animasi
- [x] `ImGui::ProgressBar` (iterasi/maxIter).
- [x] Spinner overlay "Routing..." di kanvas + timer elapsed.
- [x] Interpolasi halus antar-iterasi.
- [x] Toast notifikasi (selesai/gagal/dibatalkan).
- [x] Worker thread + snapshot tetap.
- [x] Build + smoke.

### Fase 5 — File I/O (modal ImGui)
- [x] `src/core/io/board_io.{hpp,cpp}`: format `.srboard` (teks) simpan/muat board.
- [x] Unit test round-trip simpan/muat.
- [x] Pindahkan `writeSvg` dari `cli_main.cpp` ke `src/core/io/svg.hpp` (perilaku CLI tetap).
- [x] Menu File: New board (modal w/h/nets/seed), Open, Save, Save As, Export SVG (modal path).
- [x] Title window: nama file + `*` jika dirty.
- [x] Build + test + smoke.

### Fase 6 — Verifikasi & tutup SISIPAN
- [x] `./run.sh build && ./run.sh test`; `./run.sh build-gui`.
- [x] Smoke `--frames 60 --shot` dan `--frames 400 --autoroute`.
- [x] Opsional `--selftest-ui` (dock/kanvas rect valid + save/load round-trip).
- [x] Update `STATE.md`: baris `[SISIPAN]` di `CATATAN_TERAKHIR` + entri Changelog.
- [x] Set STATUS dokumen ini ke DONE.

## File yang akan disentuh
- `CMakeLists.txt` (sumber core/io + UI baru)
- `src/core/io/*` (baru), `src/core/spatial_index.hpp` (opsional)
- `src/render/board_renderer.*`, `src/render/camera.hpp`
- `src/ui/*` (baru/refactor)
- `src/app/gui_main.cpp`, `src/app/cli_main.cpp` (SVG)
- `assets/fonts/*` (baru) + lisensi
- `tests/*`
- `docs/*`
- `prompts/PROMPTS.md` (tidak diubah; hanya rujukan)

## Verifikasi
```
./run.sh build && ./run.sh test
./run.sh build-gui
./build_gui/silkroute_gui --frames 60 --shot /tmp/polish.ppm
./build_gui/silkroute_gui --frames 400 --autoroute
```

## Catatan
- Pekerjaan ini menunda `tahap3/task2` (Optuna). Setelah SISIPAN selesai, lanjutkan
  `tahap3/task2` seperti biasa.
- Jangan mengklaim tampilan "sudah bagus" tanpa screenshot/verifikasi; laporkan jujur.
