# SISIPAN-2: Nav panel + komponen + manual routing + polish

STATUS: DONE
JENIS: SISIPAN (lihat `prompts/PROMPTS.md` §8) — `CURRENT` TIDAK diubah.
CURRENT saat ini: `tahap3/task3` (tidak berubah selama SISIPAN).
Ditempel ke: `tahap3/task2`.
Keputusan user:
- Nav panel = pusat kontrol utama.
- Manual routing: pin → waypoint → pin.
- Komponen awal: Resistor, Kapasitor, LED, LCD (4 pin), Header, TestPoint.
- Net pin komponen: otomatis (`REF.pinN`) dan bisa diedit/digabung.
- Setelah SISIPAN selesai: buka ulang `tahap3/task2`.

## Tujuan
Memperbaiki UI yang masih terasa "tool internal" dan menambah alur kerja nyata:
nav panel sebagai pusat kontrol, penempatan komponen sederhana, dan manual routing.

## Batasan keras
- `src/router/` dan `verify()` TIDAK diubah.
- `silkroute_core` tetap bebas GUI (ImGui/GLFW/OpenGL).
- Build GUI ON/OFF tetap jalan; `ctest` lulus.
- Satu fase = build + smoke sebelum lanjut.

## Checklist update

### Fase 0 — Preflight
- [x] Hapus `;Ci` nyasar di `src/app/gui_main.cpp`.
- [x] Pulihkan `run.sh` (`git checkout -- run.sh`).
- [x] `./run.sh build && ./run.sh test` lulus.
- [x] `./run.sh build-gui` lulus.
- [x] Baseline screenshot `/tmp/ui-before.ppm`.

### Fase 1 — Nav shell + layout/menu
- [x] Dokumen ini.
- [x] `src/ui/nav_panel.{hpp,cpp}`: Tools, Komponen, Routing, Layer, ringkasan board.
- [x] Dock default: Nav kiri, Board/Inspector kanan, Status bawah, Canvas tengah.
- [x] Routing panel tidak didock default (kontrol pindah ke Nav).
- [x] Perbaiki menu: pakai return value `MenuItem`, tambah Edit (Undo/Redo).
- [x] Build + smoke screenshot.

### Fase 2 — Model komponen di core
- [x] `src/core/components/component.hpp`: kind, spec pin, `Component`.
- [x] `Board.components`.
- [x] Add/Delete/Move/Rotate command + ManualRoute command.
- [x] Serialisasi `.srboard` (opsional, backward-compatible).
- [x] Test Catch2.
- [x] Build + ctest.

### Fase 3 — Palette, placement, inspector, render
- [x] Palette komponen di Nav + ghost placement.
- [x] Select/move/rotate/delete komponen.
- [x] Inspector: ref, posisi, rotasi, pin + net editable.
- [x] Render body komponen + highlight.
- [x] `--selftest-nav`.
- [x] Build + smoke.

### Fase 4 — Manual routing
- [x] Pin → waypoint → pin, `Esc` batal, `V` ganti layer + via.
- [x] Cek tabrakan, preview, toast.
- [x] `ManualRouteCommand` + undo.
- [x] Test headless.
- [x] Build + smoke.

### Fase 5 — Polish menyeluruh
- [x] Tema/warna/font.
- [x] Kanvas: crosshair, snap, selection, ghost.
- [x] Panel: empty-state, tooltip, ukuran minimum.
- [x] Menu/dialog/shortcut konsisten.
- [x] Animasi/feedback (toast aksi).
- [x] Screenshot before/after.

### Fase 6 — Verifikasi & tutup
- [x] `./run.sh build && ./run.sh test`.
- [x] `./run.sh build-gui`.
- [x] `--selftest-ui`, `--selftest-nav`, `--frames 400 --autoroute`.
- [x] Update `STATE.md` + STATUS `DONE`.
- [x] Ingatkan `handoff`.

## File yang akan disentuh
- `src/core/components/*`, `src/core/board.hpp`, `src/core/io/board_io.*`, `src/core/commands/*`
- `src/ui/nav_panel.*`, `src/ui/inspector_panel.*`, `src/ui/*`, `src/ui/ui_state.hpp`
- `src/render/*` (render komponen via overlay)
- `src/app/gui_main.cpp`, `CMakeLists.txt`, `tests/test_verify.cpp`
- `docs/*`

## Verifikasi
```
./run.sh build && ./run.sh test
./run.sh build-gui
./build_gui/silkroute_gui --frames 60 --shot /tmp/ui-after.ppm
./build_gui/silkroute_gui --selftest-ui
./build_gui/silkroute_gui --selftest-nav
./build_gui/silkroute_gui --frames 400 --autoroute
```

## Hasil verifikasi (2026-12-01)
- `./run.sh build` + `./run.sh test`: **26 test case, 3338 assertion, lulus**.
- `./run.sh build-gui`: lulus tanpa warning.
- `--selftest-ui --frames 5`: canvas 651x660, save/load/svg OK.
- `--selftest-nav --frames 60`: 5 komponen, 14 net; save/load/add/undo/redo/
  mroute/mapply/mundo semuanya 1.
- `--frames 800 --autoroute`: iter 40, overuse 414, verify GAGAL
  (baseline `large` tidak berubah; `--frames 400` bisa berhenti di iter 37).
- Screenshot: `/tmp/ui-before.ppm` (sebelum) vs `/tmp/ui-after.ppm` (sesudah).
- Catatan jujur: interaksi mouse (place/move/manual route) belum diuji otomatis;
  yang diuji adalah command, helper jalur, IO, dan render lewat screenshot.
  Manual route parsial tetap bisa GAGAL `verify()`.

## Catatan
- Setelah SISIPAN: `tahap3/task2` dibuka ulang (STATUS `TODO`), arsipkan hasil lama.
- Jangan mengklaim tampilan "sudah bagus" tanpa screenshot/verifikasi; laporkan jujur.
