# Demo Silkroute (5 menit)

Panduan singkat untuk mempresentasikan Silkroute: alur kerja, checklist
pra-demo, dan rencana cadangan bila proyektor/mesin bermasalah.

## Checklist pra-demo (H-1)

- Build GUI **sehari sebelum** presentasi: `./run.sh build-gui`.
- Pastikan `./run.sh test` hijau dan `./run.sh bench` menghasilkan baseline
  yang diharapkan.
- Internet hanya dibutuhkan pada build pertama (unduh ImGui/GLFW/glad/Catch2).
  Setelah itu build bisa offline.
- Cek driver OpenGL 3.3: `glxinfo | grep "OpenGL version"` (Linux) atau
  `system_profiler SPDisplaysDataType` (macOS).
- Siapkan file cadangan `demo.srboard` dan screenshot di `docs/img/`.
- Tutup aplikasi berat, atur resolusi 1280x720 atau lebih, dan besarkan font
  terminal agar perintah terbaca.

## Skrip demo

| Waktu | Aksi | Poin yang disampaikan |
|---|---|---|
| 0:00 | `./run.sh demo` | Membuka template **Sensor Node** (header, LCD, RC, test point). |
| 0:20 | Di panel Routing pilih **Seimbang**, klik **Route** | A*+PathFinder merutekan di grid; progress iterasi/overuse terlihat. Tunggu sampai status selesai dan `verify(): OK`. |
| 0:35 | Klik **PCB hijau** di panel Tampilan, lalu **Protoboard** | Dua mode visual: solder mask + silkscreen vs papan tema terang/gelap. |
| 1:20 | Drag komponen (mis. R1) ke posisi baru | Layout berubah; jalur net terkait ikut dilepas. |
| 1:50 | Klik **Route** lagi | Router menyesuaikan diri dengan posisi baru. |
| 2:40 | Tab **Nets** → pilih satu net → **Hapus jalur** | Menunjukkan kontrol per-net. |
| 3:00 | Klik **Rute manual**, lalu klik pin tujuan | Jalur manual dibuat; net ditandai **ikon kunci**. |
| 3:30 | Klik **Route** sekali lagi | Auto-route **tidak menimpa** net terkunci; net lain tetap dirutekan. |
| 4:00 | `Ctrl+S`, simpan `demo.srboard`; lalu `Ctrl+O` dan buka lagi | Board dan status kunci bertahan setelah simpan/muat. |
| 4:30 | **File → Export SVG...** | Hasil akhir diekspor untuk dokumentasi/fabrikasi ringan (belum Gerber). |
| 4:50 | Tutup aplikasi | Ringkas batasan: tanpa DRC, through-hole, 2 layer, 6 komponen. |

## Fallback

Jika GUI gagal di mesin presentasi:

1. Tampilkan screenshot cadangan:
   - `docs/img/demo-welcome.png`
   - `docs/img/demo-board.png`
   - `docs/img/demo-routed.png`
2. Jalankan mode headless untuk menunjukkan router + verify:
   ```sh
   ./run.sh bench
   ./run.sh run-cli --w 60 --h 40 --nets 40 --seed 1 --svg /tmp/demo.svg
   ```
3. Bila OpenGL bermasalah, jelaskan bahwa build headless (`./run.sh build`,
   `./run.sh test`) tidak membutuhkan GPU, lalu tunjukkan output benchmark dan
   SVG hasil ekspor.

## Regenerasi screenshot

Dengan environment ber-GPU/display:

```sh
./build_gui/silkroute_gui --welcome --frames 6 --shot /tmp/welcome.ppm
./build_gui/silkroute_gui --template "Sensor Node" --frames 3 --shot /tmp/board.ppm
./build_gui/silkroute_gui --template "Sensor Node" --autoroute --frames 8 --shot /tmp/routed.ppm
# konversi PPM -> PNG (ImageMagick)
magick /tmp/welcome.ppm docs/img/demo-welcome.png
magick /tmp/board.ppm   docs/img/demo-board.png
magick /tmp/routed.ppm  docs/img/demo-routed.png
```

Tanpa display/GPU, langkah ini tidak bisa dijalankan; gunakan screenshot yang
sudah ada di `docs/img/` atau catat sebagai belum terverifikasi.
