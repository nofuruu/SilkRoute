# K3: GUI dan Render

## Stack (MVP)
- Dear ImGui + GLFW + OpenGL 3.3, diambil lewat CMake FetchContent. Alternatif Qt6 ditolak untuk MVP karena lebih berat dan lebih lambat dikembangkan.
- Canvas PCB digambar sendiri dengan OpenGL, bukan widget toolkit.
- Target CMake terpisah: `silkroute_gui` (link ke `silkroute_core`). `silkroute_core` tidak boleh bergantung ke GUI.

## Teknik render ringan
- Batching: semua track/pad per layer dalam satu vertex buffer, bukan satu draw call per objek.
- Garis tebal dan lingkaran (pad/via) digambar sebagai quad + SDF di fragment shader.
- Spatial index (grid atau R-tree) untuk culling dan hit-test mouse.
- Dirty-region: rebuild buffer hanya untuk layer yang berubah.
- Level of detail: saat zoom-out, sembunyikan detail kecil.
- Render on demand: gambar ulang hanya saat ada input atau perubahan (`glfwWaitEvents`), bukan 60 FPS terus.

## Interaksi
- Pan: drag tombol tengah/kanan. Zoom: scroll, berpusat di kursor.
- Toggle layer (top/bottom), highlight net saat hover.
- Panel: daftar net, statistik routing (routed, via, panjang, overuse), mode kecepatan, tombol Route.

## Threading
- Routing berjalan di thread worker. UI menerima hasil parsial lewat antrean aman-thread atau snapshot.
- Router punya callback progres + flag batal (tanpa dependensi GUI).

## Undo/redo
Command pattern di `core/commands/`: tiap aksi (pindah komponen, tambah net) adalah objek dengan `do()` dan `undo()`.
