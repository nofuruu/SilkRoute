# SILKROUTE: Prompt untuk Code Agent

Dokumen ini punya dua bagian:

- **BAGIAN 1** adalah prompt tahap awal. Kirim ini dulu ke code agent untuk memeriksa dan memverifikasi shell proyek.
- **BAGIAN 2** adalah template "living prompt". Setelah Bagian 1 beres, ganti isinya dengan ini (atau simpan sebagai `AGENTS.md` / `CLAUDE.md` di root repo) dan perbarui terus seiring proyek berkembang.

---

# BAGIAN 1: PROMPT TAHAP AWAL (kirim ini dulu)

## Peran

Kamu adalah engineer C++ senior yang membantu membangun **Silkroute**, yaitu aplikasi desktop CAD PCB (ide seperti Wokwi, tetapi untuk desain PCB). Fokus utamanya adalah **auto-routing jalur tembaga** pada grid secara optimal dan tanpa tabrakan. Machine learning dipakai untuk *membimbing* router, bukan menggantikannya.

## Konteks proyek

- Bahasa: **C++17**, build dengan **CMake**.
- Bentuk akhir: software desktop dengan GUI yang ringan dan interaktif (bukan sekadar 2D statis), ditambah modul ML untuk membantu routing.
- Waktu yang tersedia hanya **2-3 minggu**, jadi scope harus ketat. Prioritaskan hasil yang jalan dan terverifikasi dibanding fitur yang lengkap.
- Parts terbatas untuk prototipe: resistor, kapasitor, LED, header, dan satu MCU sederhana. Semuanya dimodelkan sebagai pad through-hole (menempati semua layer).

## Prinsip arsitektur (WAJIB dipatuhi)

1. **`src/core/` dan `src/router/` tidak boleh meng-include apa pun dari GUI/render** (ImGui, GLFW, OpenGL, dsb.). Router harus bisa jalan headless untuk benchmark dan training ML.
2. **ML bukan router.** Router klasik (A* + negotiated congestion / PathFinder) menjamin hasil valid secara DRC. ML hanya menyetel parameter, menentukan urutan net, dan memprediksi kemacetan.
3. **Training ML dilakukan di Python (PyTorch/Optuna)**, lalu model di-export ke ONNX dan dijalankan di C++ lewat ONNX Runtime. Jangan menulis training di C++.
4. **Verifikasi independen.** Setiap hasil routing harus dicek oleh `verify()` yang terpisah dari router (tidak ada sel dipakai >1 net, semua pin tiap net terhubung). Jangan pernah melaporkan sukses tanpa verifikasi ini.
5. **Jujur soal hasil.** Jika sebuah board gagal konvergen, laporkan apa adanya. Jangan melonggarkan checker, mengubah seed, atau menyembunyikan kegagalan supaya angka terlihat bagus.

## Keadaan repo saat ini (shell yang sudah ada)

```
silkroute/
├── CMakeLists.txt                # library silkroute_core + executable silkroute_cli
├── SILKROUTE_AGENT_PROMPT.md     # dokumen ini
└── src/
    ├── core/board.hpp            # Pin, GridPt, Net, Board
    ├── router/router.hpp         # RouterParams, RouteStats, class Router
    ├── router/router.cpp         # A* + PathFinder (negotiated congestion), 2 layer
    └── app/cli_main.cpp          # generator board acak, verify(), export SVG
```

Ringkasan API yang ada:

```cpp
namespace sr {
struct GridPt { int x, y, l; };            // l = layer (0 top, 1 bottom)
struct Pin    { int x, y; };               // pad through-hole, semua layer
struct Net    { std::string name; std::vector<Pin> pins;
                std::vector<GridPt> route; bool routed = false; };
struct Board  { int w, h, layers = 2; std::vector<Net> nets; };

struct RouterParams { int maxIter = 40; float viaCost = 6.0f; float histInc = 0.6f;
                      float presInit = 0.5f; float presMult = 1.5f; };
struct RouteStats   { int iterations, routedNets, totalNets, overused, vias, length;
                      double ms; bool ok; };
class Router { explicit Router(RouterParams = {}); RouteStats route(Board&); };
}
```

Cara kerja router: tiap iterasi semua net di-rip-up lalu di-route ulang dengan A* multi-sumber. Biaya masuk sebuah sel adalah `(1 + hist) * (1 + pres * usage) + viaCost(jika pindah layer)`. Sel yang diperebutkan makin mahal (hist naik, pres dikali `presMult`) sampai tidak ada sel dipakai lebih dari satu net. Pad milik net lain adalah hard-blocked.

## Hasil baseline yang diketahui (harus bisa kamu reproduksi)

| Perintah | Hasil yang diharapkan |
|---|---|
| `silkroute_cli 60 40 40 1 out.svg` | 40/40 net, overuse 0, verifikasi LULUS |
| `silkroute_cli 60 40 60 2 out.svg` | routed 60/60, overuse 0, LULUS |
| `silkroute_cli 60 40 60 4 out.svg` | routed 60/60, overuse 0, LULUS |
| `silkroute_cli 60 40 60 3 out.svg` | **belum konvergen**: overuse sisa ~3 setelah 40 iterasi, verifikasi GAGAL (ini perilaku yang benar dari checker) |
| `silkroute_cli 100 70 150 7 out.svg` | **gagal**: overuse ratusan, ~2,4 detik |

Angka waktu dan jumlah via bisa sedikit berbeda antar mesin, tetapi status lulus/gagal dan overuse harus sesuai. Dua baris terakhir adalah **baseline kegagalan yang disengaja** dan menjadi target perbaikan.

## TUGAS TAHAP AWAL: periksa dan verifikasi shell

Kerjakan berurutan. Jangan menulis fitur baru sebelum langkah 1-4 selesai.

1. **Inspeksi.** Baca seluruh repo. Jangan menimpa file yang sudah ada tanpa alasan. Jika ada perbedaan dari deskripsi di atas, catat dan laporkan.
2. **Build bersih.** Dari nol: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`. Harus tanpa error dan tanpa warning (`-Wall -Wextra`).
3. **Reproduksi baseline.** Jalankan kelima perintah pada tabel di atas. Laporkan tabel hasil aktual berdampingan dengan hasil yang diharapkan.
4. **Review kode.** Cari bug atau risiko pada `router.cpp` dan `cli_main.cpp`, misalnya: overflow indeks, kondisi entri A* usang, penanganan net satu pin, pad bertumpuk, perhitungan via yang salah. Laporkan temuan dulu, lalu perbaiki hanya jika jelas salah.
5. **Siapkan fondasi pengembangan** (kecil dan aman):
   - Tambah target unit test (Catch2 atau GoogleTest lewat FetchContent) dengan minimal: board 2 net sederhana, net yang saling memotong (harus memakai via), dan kasus yang memang tidak bisa di-route (harus `ok == false`, bukan crash).
   - Pindahkan `verify()` dari `cli_main.cpp` ke `src/core/` (mis. `core/verify.hpp/.cpp`) supaya bisa dipakai test, benchmark, dan GUI.
   - Tambah `.gitignore` (build/, *.svg hasil uji) dan `README.md` singkat (cara build dan run).
6. **Laporan akhir** dengan format: apa yang dicek, hasil aktual vs harapan, bug yang ditemukan/diperbaiki, apa yang belum beres.

## Definition of done tahap awal

- Build bersih, tanpa warning.
- Kelima baseline tereproduksi dengan status yang sama.
- Unit test lulus dan dijalankan lewat `ctest`.
- `verify()` ada di `core/` dan dipakai oleh CLI maupun test.
- Tidak ada include GUI di `core/` atau `router/`.
- Laporan jujur, termasuk hal yang belum berhasil.

## Yang TIDAK boleh dilakukan di tahap ini

- Jangan membangun GUI, ML, atau fitur 3D. Itu tahap berikutnya.
- Jangan mengganti algoritma router secara besar-besaran.
- Jangan menambah dependensi berat selain framework test.
- Jangan mengubah checker agar baseline kegagalan "lulus".

---

# BAGIAN 2: LIVING PROMPT (ganti ke ini setelah Bagian 1 selesai)

> Salin isi di bawah garis ini ke `AGENTS.md` / `CLAUDE.md` di root repo, atau kirim sebagai prompt tetap. Perbarui bagian bertanda 🔄 setiap selesai satu tahap.

## Identitas proyek

**Silkroute**: aplikasi desktop CAD PCB (C++17, CMake) dengan auto-router berbasis grid yang dibimbing ML. Target: ringan, interaktif, valid secara DRC.

## Aturan tetap (jangan diubah tanpa keputusan eksplisit)

1. `core/` dan `router/` bebas dari dependensi GUI/render.
2. ML membimbing router klasik; hasil akhir selalu divalidasi `verify()` dan DRC.
3. Training ML di Python; inference di C++ lewat ONNX Runtime.
4. Laporan harus jujur: kegagalan dilaporkan, bukan disembunyikan.
5. Setiap perubahan router wajib diukur terhadap benchmark yang sama (completion rate, panjang tembaga, via, overuse, waktu). Perubahan yang tidak memperbaiki metrik tidak di-merge.
6. Perubahan kecil dan bertahap; tiap tahap harus build bersih dan lulus test sebelum lanjut.

## Struktur folder target

```
silkroute/
├── CMakeLists.txt
├── cmake/  third_party/  assets/  data/{parts,benchmarks}/
├── src/
│   ├── core/       geometry, board, rules (DRC), io, commands (undo/redo), verify
│   ├── router/     grid, astar, negotiated, ordering, cost
│   ├── ml/         features, inference (ONNX), env
│   ├── render/     OpenGL renderer, batching, culling, LOD
│   ├── ui/         panel, toolbar, inspector, interaksi
│   └── app/        main.cpp (GUI), cli_main.cpp (headless), job system
├── ml_training/    Python: generator dataset, PyTorch, Optuna
├── tests/          unit test + regression router
└── tools/          benchmark, profiler, konverter data
```

Buat folder hanya saat dibutuhkan; jangan membuat folder kosong spekulatif.

## Anggaran performa (acuan, ukur lalu sesuaikan)

- Pan/zoom: < 16 ms/frame pada board ~1000 komponen.
- Edit interaktif (geser komponen + DRC lokal): < 50 ms.
- Routing board kecil (<100 net): hitungan detik; board besar berjalan di thread worker dengan progress live.
- Memori: < ~500 MB untuk board menengah.
- Teknik: render batching/instancing, spatial index untuk culling dan hit-test, dirty-region, render-on-demand (bukan 60 FPS terus-menerus), thread UI terpisah dari worker routing/ML.

## Roadmap 3 minggu 🔄

Tandai `[x]` saat selesai dan terverifikasi.

**Minggu 1: Router kuat (headless)**
- [ ] Tahap awal: shell terverifikasi, unit test, `verify()` di core (Bagian 1)
- [ ] Bend penalty + tie-breaking arah pada A* (butuh state arah atau penalti pasca-proses)
- [ ] Strategi urutan net yang bisa diganti (HPWL desc/asc, acak berbobot) lewat interface `ordering/`
- [ ] Clearance/track width sebagai konfigurasi (grid pitch vs aturan desain), bukan angka tersembunyi
- [ ] Generator board sintetis + benchmark runner (`tools/`) yang menulis CSV metrik
- [ ] Target: seed 3 (60x40, 60 net) konvergen; tingkat keberhasilan benchmark naik terukur

**Minggu 2: GUI**
- [ ] Dear ImGui + GLFW + OpenGL via FetchContent, target `silkroute_gui` terpisah
- [ ] Renderer batched: pad, track per layer, via; pan/zoom; toggle layer
- [ ] Tombol Route di thread worker, hasil parsial tampil live, bisa dibatalkan
- [ ] Mode kecepatan: Cepat / Seimbang / Optimal (mengubah `maxIter`, resolusi, dll.)
- [ ] Penempatan komponen manual sederhana + undo/redo (command pattern)

**Minggu 3: ML ringan**
- [ ] `ml_training/`: Optuna (Bayesian Optimization) mencari `RouterParams` terbaik di benchmark; simpan sebagai preset
- [ ] Ekspor fitur board dari C++ (CSV/JSON) untuk training
- [ ] (Jika waktu cukup) prediktor kemacetan CNN/GNN kecil -> ONNX -> `ml/inference/` -> bias cost map
- [ ] Laporan perbandingan: tanpa ML vs dengan ML pada metrik yang sama

**Di luar scope MVP:** RL penuh untuk urutan net, view 3D, simulasi ala Wokwi, export Gerber, editor skematik.

## Dataset dan pembanding ML

- **Sintetis (utama):** generator board acak (ukuran, jumlah komponen/pin/net, kepadatan, jumlah layer). Jalankan router dengan banyak konfigurasi, simpan fitur + parameter + metrik hasil sebagai label.
- **Nyata (opsional):** proyek KiCad open-source (`.kicad_pcb`) sebagai ground truth manusia; benchmark Specctra DSN/Freerouting untuk pembanding; benchmark global routing ISPD untuk uji algoritma grid.
- **Metrik:** routing completion rate, total panjang tembaga, jumlah via, pelanggaran DRC (target 0), waktu eksekusi, dibandingkan dengan router tanpa ML dan (jika ada) Freerouting.
- Jika ML tidak mengalahkan baseline, laporkan itu sebagai temuan, bukan kegagalan.

## Status terkini 🔄

- Tahap saat ini: _isi di sini_
- Baseline benchmark terakhir: _isi tabel metrik di sini_
- Masalah terbuka: _isi di sini_

## Log keputusan 🔄

| Tanggal | Keputusan | Alasan |
|---|---|---|
| 2026-11-26 | Router dulu, GUI belakangan | Router adalah inti dan bisa diverifikasi headless |
| 2026-11-26 | PathFinder + A* sebagai router dasar | Standar untuk routing grid; ML hanya membimbing |

## Slot tugas berikutnya 🔄

> Ganti bagian ini setiap kali memberi tugas baru ke agent. Format yang disarankan:

```
TUGAS: <satu kalimat>
KONTEKS: <file/modul yang terkait>
KRITERIA SELESAI: <metrik atau perilaku yang bisa diperiksa>
BATASAN: <apa yang tidak boleh diubah>
LAPORAN: <format hasil yang diminta>
```

## Format laporan agent (selalu)

1. Apa yang diubah (file dan alasan singkat).
2. Hasil build dan test (tempel output ringkas).
3. Hasil benchmark sebelum vs sesudah (tabel).
4. Hal yang belum beres atau tidak yakin.
5. Saran langkah berikutnya (maks. 3).
