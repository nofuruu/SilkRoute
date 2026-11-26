
# Tahap 2: GUI interaktif

Waktu: ~minggu 2. Prasyarat: tahap 1 `DONE` (router terverifikasi, CLI berflag, `verify()` di core).

## Tujuan
Aplikasi desktop ringan yang menampilkan board, bisa pan/zoom, menjalankan router di thread worker dengan hasil live, dan punya mode kecepatan.

## Urutan task
1. task1: skeleton GUI (ImGui + GLFW + OpenGL), render on demand
2. task2: renderer batched (pad, track, via), pan/zoom, toggle layer
3. task3: routing di worker thread + progres live + batal
4. task4: mode kecepatan Cepat/Seimbang/Optimal + panel statistik
5. task5: placement manual sederhana + undo/redo

## Selesai tahap jika
- Semua task `DONE`.
- `silkroute_gui` berjalan, `silkroute_core` tetap bebas dependensi GUI (target core bisa dibangun tanpa ImGui/GLFW).
- UI tidak membeku saat routing berjalan.
- Angka frame time dan waktu routing tercatat di STATE.

## Knowledge yang dipakai
K1, K3, K4 (dimuat per task sesuai daftar "Baca").

## Catatan
Mesin tempat agent bekerja mungkin tidak punya layar/GPU. Jika tidak bisa menjalankan GUI, pastikan target GUI berhasil DIBANGUN, jalankan test non-GUI, dan minta user menguji tampilan secara manual lalu laporkan hasilnya. Jangan mengklaim tampilan sudah benar tanpa melihatnya.
