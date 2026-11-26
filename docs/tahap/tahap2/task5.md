# Tahap2 · Task5: Placement manual sederhana + undo/redo

STATUS: TODO

## Tujuan
Pengguna bisa memindahkan pin/komponen sederhana di canvas, lalu routing ulang, dengan undo/redo.

## Baca
- K1, K3 (hanya ini)

## Boleh ubah
- `src/core/commands/` (baru), `src/ui/`, `src/render/`, `src/app/`, `tests/`

## Jangan ubah
- Router dan `verify()`.

## Langkah
1. Tambah `Command` (interface `do()`/`undo()`) dan `CommandStack` di `core/commands/` (tanpa GUI).
2. Implementasi `MovePinCommand` (memindahkan satu pin ke sel baru, menolak sel yang sudah dipakai pin lain atau di luar board). Pindah pin membatalkan route net terkait (`route.clear()`, `routed = false`).
3. Hit-test: pilih pin dengan klik (grid sederhana atau pencarian linear cukup untuk MVP; catat batasannya).
4. Drag pin di canvas, tombol Undo/Redo (Ctrl+Z / Ctrl+Y), tombol Route ulang.
5. Test (tanpa GUI): do/undo/redo mengembalikan board persis seperti semula; perpindahan ilegal ditolak.

## Kriteria selesai
- `ctest` lulus (termasuk test undo/redo), build bersih (GUI ON/OFF).
- Bila ada layar: drag pin, undo, redo bekerja. Bila tidak ada layar: laporkan belum diuji visual.

## Verifikasi
```
cmake --build build && ctest --test-dir build --output-on-failure
```

## Setelah selesai (task terakhir tahap 2)
Ikuti aturan task terakhir di AGENTS.md: ringkasan tahap di STATE, `CURRENT: tahap3/task1`, sarankan `handoff` + sesi baru.
