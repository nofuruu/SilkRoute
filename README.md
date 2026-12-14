# Silkroute

CAD PCB + auto-router desktop yang ringan. Jalur tembaga dirutekan di grid
dengan **A\* + PathFinder** (negosiasi kongesti), lalu selalu diverifikasi
ulang. ML (Python/Optuna/ONNX) hanya membimbing router — tuning parameter atau
bias biaya — dan tidak pernah menggantikan `verify()`. Narasi lengkap:
`docs/ML.md`.

C++17 + CMake. GUI memakai Dear ImGui, GLFW, dan OpenGL 3.3.

## Clone & jalankan

```sh
git clone <repo-url> silkroute
cd silkroute
./run.sh
```

Perintah pertama mengonfigurasi + build GUI (ImGui, GLFW, glad, Catch2
diunduh otomatis oleh CMake) lalu membuka aplikasi. Prasyarat: CMake >= 3.16,
compiler C++17, dan driver OpenGL.

### Prasyarat per OS

- **Linux**: compiler C++17, CMake >= 3.16, git, header OpenGL/X11 untuk GLFW.
  Debian/Ubuntu: `sudo apt install build-essential cmake git libgl1-mesa-dev xorg-dev`.
- **macOS**: Xcode Command Line Tools (`xcode-select --install`) dan CMake
  (`brew install cmake`). OpenGL 3.3 tersedia dari sistem.
- **Windows**: gunakan **Git Bash** atau **MSYS2**; butuh CMake, compiler
  MinGW-w64, dan driver OpenGL 3.3. Alternatif **WSL** untuk build/test
  headless; GUI di WSL memerlukan WSLg atau X server.

Build pertama memerlukan internet untuk mengunduh dependensi CMake. Setelah
itu build bisa offline.

### Installer Windows (tanpa build sendiri)

Unduh `Silkroute-0.5.2-win64-setup.zip`, ekstrak, lalu jalankan
`Silkroute-Setup-0.5.2-win64.exe`. Installer membutuhkan Windows 10/11 64-bit
dan tidak memerlukan MinGW, CMake, atau runtime tambahan.

Installer belum ditandatangani secara digital, jadi Windows SmartScreen bisa
menampilkan peringatan; pilih "More info" lalu "Run anyway" bila kamu
mempercayai sumber ZIP-nya.

Untuk membangun installer dari Linux (cross-compile MinGW-w64 + NSIS):

```sh
MINGW_BIN=/path/mingw64/bin MAKENSIS=/path/makensis.exe \
  ./packaging/windows/build_installer.sh
```

Hasilnya ada di `dist/Silkroute-Setup-0.5.2-win64.exe` dan
`dist/Silkroute-0.5.2-win64-setup.zip`. ZIP juga memuat `SHA256SUMS.txt` untuk
memeriksa integritas installer.

Tidak butuh GUI? Build headless:

```sh
./run.sh build
./run.sh run-cli 60 40 40 1 /tmp/small.svg
```

## Yang bisa dilakukan

- Halaman awal: splash loading nyata (menunggu renderer siap) lalu daftar
  proyek terbaru, pilihan template PCB (Sensor Node) atau board kosong.
  Klik di luar kartu tidak bisa menembus ke workspace.
- Tambah 13 jenis komponen (pasif/aktif: resistor, kapasitor, induktor,
  kristal, saklar, LED, LCD, dioda, transistor, DIP-8, regulator, header,
  test point), geser/putar, atur net per pin.
- Insert **teks** dan **geometri** (kotak, lingkaran, garis) sebagai label
  silkscreen / penanda posisi komponen.
- Route otomatis (Cepat/Seimbang/Optimal), manual routing, undo/redo.
- DRC: atur **clearance** dan **copper width** lalu **Run DRC**; pelanggaran
  dilaporkan jujur. `verify()` tetap memeriksa tabrakan dan konektivitas.
- Board 2–4 layer di GUI (New board), warna dan toggle per layer. CLI tetap
  mendukung layer lebih banyak lewat `--layers`.
- Menu **Settings > Language** (English/Bahasa Indonesia), tema, grid; menu
  **File > Recent** untuk file terakhir. Space+scroll = pan saat menempatkan.
- Tampilan PCB nyata: jalur tipis (slider lebar), pad/via annular ring, label
  net + pin, ratline koneksi belum dirutekan.
- Dua mode tampilan: **Protoboard** (mengikuti tema terang/gelap) dan **PCB
  hijau** (solder mask hijau, silkscreen putih, mounting hole). Grid bisa
  dimatikan dari panel Tampilan atau menu View.
- Klik jalur untuk memilih net; hapus jalur salah atau rute manual ulang dari
  tab Nets.
- Manual route ke pin beda net menawarkan sambung net: pin tujuan dipindah ke
  net sumber lalu rute dibuat, dalam satu langkah undo.
- Simpan/muat `.srboard` (format v3 menyimpan aturan desain), ekspor SVG.
- CLI + JSON untuk benchmark dan dataset ML.

## Batasan yang diketahui

- DRC memakai clearance/lebar dalam satuan sel grid; router masih berupa
  centerline 1 sel (belum melebarkan geometri jalur).
- Pad model through-hole (menempati semua layer); belum ada pad SMD.
- GUI menampilkan maksimal 4 layer; CLI/generator bisa lebih lewat
  `--layers N` (benchmark `large` memakai 4 layer). Template GUI masih 2 layer.
- 13 jenis komponen; belum ada editor footprint khusus.
- Ekspor SVG saja, belum Gerber.
- Board `large` (100×70, 150 net) butuh 4 layer; pada 2 layer board ini
  over-capacity (lihat bagian hasil router).

## Perintah

```sh
./run.sh             # build GUI bila perlu, lalu jalankan
./run.sh demo        # buka template Sensor Node untuk presentasi
./run.sh build       # headless (tanpa GUI)
./run.sh build-gui   # build GUI saja
./run.sh run-gui     # jalankan GUI (tanpa build)
./run.sh run-cli ... # CLI router
./run.sh test        # unit test (ctest)
./run.sh bench       # benchmark 5 board baku
./run.sh clean       # hapus build/
```

Pilihan GUI: `--template "Sensor Node"`, `--welcome`, `--autoroute`,
`--frames N`, `--shot out.ppm`, `--layers N` (uji 1–4 layer),
`--selftest-ui`, `--selftest-nav`, `--skin protoboard|pcb`,
`--grid`/`--no-grid`, `--light`/`--dark`.

## Hasil router (default)

| Benchmark | Grid | Layer | Net | overuse | verify |
|---|---|---|---|---|---|
| small | 60x40 | 2 | 40 | 0 | LULUS |
| mid-a | 60x40 | 2 | 60 | 0 | LULUS |
| mid-b | 60x40 | 2 | 60 | 0 | LULUS |
| mid-c | 60x40 | 2 | 60 | 0 | LULUS |
| large | 100x70 | 4 | 150 | 0 | LULUS |

Board `large` pada 2 layer masih over-capacity (overuse 414, GAGAL) — itu
keterbatasan desain board, bukan bug yang disembunyikan. Benchmark baku memakai
4 layer agar layak (overuse 0, verify LULUS). Tuning Optuna dan prediktor
kemacetan ML tetap tidak diadopsi karena meregresi validasi `mid-b` — lihat
`docs/ML.md` dan `ml_training/TUNING_REPORT.md`.

### Batas kapasitas

Router belum dijamin untuk board sangat besar. Panel Routing menampilkan
peringatan kuning bila board memiliki lebih dari 80 net multi-pin atau
`lebar × tinggi × jumlah net` melebihi 500.000. Jika routing berjalan lebih dari
3 detik, panel menyarankan mode Cepat atau Batal. `large` (100×70, 150 net)
over-capacity pada 2 layer (overuse 414); pada 4 layer LULUS. Ini batas desain
yang diketahui, bukan bug yang disembunyikan.

## Struktur singkat

```
src/core/     data board + verify + IO + komponen + template (tanpa GUI)
src/router/   A* + PathFinder + ordering (tanpa GUI)
src/render/   renderer OpenGL
src/ui/       panel ImGui + layar awal
src/app/      gui_main.cpp / cli_main.cpp
tests/        unit test
ml_training/  dataset + Optuna
tools/        benchmark
docs/         RINGKASAN.md, STATE.md, knowledge, tahap
```

`src/core/` dan `src/router/` tidak meng-include GUI, sehingga bisa dipakai
headless untuk benchmark dan training.
