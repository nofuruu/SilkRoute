# AGENTS.md: Silkroute

Silkroute adalah aplikasi desktop CAD PCB (C++17, CMake). Fitur intinya adalah auto-router jalur tembaga di grid (A* + PathFinder) yang dibimbing ML.
Kamu bekerja BERTAHAP, satu task pada satu waktu. Jangan melompat dan jangan membaca file yang tidak diperlukan.

## Aturan keras

1. `src/core/` dan `src/router/` TIDAK BOLEH meng-include GUI/render (ImGui, GLFW, OpenGL).
2. ML hanya MEMBIMBING router klasik. Setiap hasil routing wajib lolos `verify()`.
3. Training ML di Python (`ml_training/`). Di C++ hanya inference lewat ONNX Runtime.
4. Lapor JUJUR. Jangan melonggarkan checker, mengganti seed, atau menyembunyikan kegagalan agar angka terlihat bagus.
5. Kerjakan HANYA task di `CURRENT` (lihat `docs/STATE.md`). Jangan membuka file task lain.
6. Jalankan build dan test setelah tiap perubahan kecil. Jangan menumpuk perubahan besar.
7. Hanya ubah file yang diizinkan di bagian "Boleh ubah" pada task. Di luar itu, tanya user dulu.
8. Jika tidak yakin atau buntu, BERHENTI dan tulis di `STATE.md` bagian BLOCKED. Jangan menebak.

## Peta folder

```
silkroute/
├── AGENTS.md                    # file ini (otomatis dimuat, jaga tetap pendek)
├── CMakeLists.txt
├── src/
│   ├── core/                    # data board, verify, DRC, io (tanpa GUI)
│   ├── router/                  # grid, A*, PathFinder, ordering, cost (tanpa GUI)
│   ├── ml/                      # fitur + inference ONNX (tahap 3)
│   ├── render/  ui/             # GUI (tahap 2)
│   └── app/                     # cli_main.cpp (headless), gui_main.cpp (tahap 2)
├── tests/                       # unit test
├── tools/                       # benchmark, skrip bantu
├── ml_training/                 # Python: dataset, Optuna, PyTorch (tahap 3)
├── docs/
│   ├── STATE.md                 # PENUNJUK posisi: tahap/task aktif, status, knowledge yang dimuat
│   ├── HANDOFF.md               # ringkasan serah-terima antar sesi (diisi oleh /handoff)
│   ├── knowledge/               # referensi, dimuat HANYA bila diminta task atau user
│   │   ├── K1-arsitektur.md
│   │   ├── K2-router.md
│   │   ├── K3-gui-render.md
│   │   ├── K4-performa.md
│   │   ├── K5-ml.md
│   │   └── K6-dataset-metrik.md
│   └── tahap/
│       ├── tahap1/              # Router kuat (headless)  TAHAP.md, task1.md ... task6.md
│       ├── tahap2/              # GUI                     TAHAP.md, task1.md ... task5.md
│       └── tahap3/              # ML ringan               TAHAP.md, task1.md ... task5.md
├── prompts/PROMPTS.md           # prompt siap tempel untuk user
└── .opencode/commands/          # slash command: lanjut, status, ke, muat, buang, handoff, buntu
```

## Protokol kerja (urutan baca WAJIB)

1. `AGENTS.md` (sudah otomatis ada di konteks).
2. `docs/STATE.md` untuk mengetahui `CURRENT` (contoh: `tahap1/task3`).
3. `docs/tahap/<tahap>/<task>.md` untuk task itu. Boleh membaca `TAHAP.md` dari tahap aktif jika perlu tujuan tahap.
4. Knowledge yang tercantum di bagian "Baca" pada task itu, dan HANYA itu.
5. Kode sumber: baca hanya file yang disebut task atau yang langsung diperlukan.

## Aturan knowledge (level)

- Knowledge ada di `docs/knowledge/K1..K6`. Jangan membacanya kecuali task mencantumkannya atau user menyuruh (`muat`).
- Daftar knowledge yang sedang dipakai dicatat di `STATE.md` bagian `KNOWLEDGE_DIMUAT`.
- Saat pindah task, bandingkan daftar "Baca" task baru dengan `KNOWLEDGE_DIMUAT`: muat yang baru, buang yang tidak lagi diperlukan (catat di STATE).
- "Buang" artinya berhenti memakai isi knowledge itu dan mencabutnya dari `KNOWLEDGE_DIMUAT`. Pembuangan sungguhan dari konteks hanya terjadi di sesi baru, jadi bila konteks terasa penuh, sarankan user menjalankan `handoff` lalu membuka sesi baru.

## Perintah dari user

| Perintah | Arti |
|---|---|
| `lanjut` | Kerjakan task `CURRENT` sesuai protokol, sampai selesai atau BLOCKED |
| `status` | Tampilkan ringkasan `STATE.md` tanpa mengubah apa pun |
| `ke <tahapN> <taskM>` | Pindahkan `CURRENT` ke sana (tidak mengerjakan apa pun) |
| `muat <K..>` | Muat knowledge tertentu dan catat di STATE |
| `buang <K..\|semua>` | Buang knowledge dari kerja dan catat di STATE |
| `handoff` | Tulis `docs/HANDOFF.md` agar sesi baru bisa lanjut |
| `buntu` | Berhenti, tulis BLOCKED, jelaskan masalah |

Teks lengkap prompt ada di `prompts/PROMPTS.md` dan `.opencode/commands/`.

## Menyelesaikan task

Sebuah task SELESAI hanya jika SEMUA "Kriteria selesai" terpenuhi dan perintah di bagian "Verifikasi" sudah dijalankan dengan hasil yang cocok. Lalu:

1. Ubah baris `STATUS:` di file task menjadi `DONE`.
2. Di `docs/STATE.md`: tambahkan task ke `SELESAI`, isi `CATATAN_TERAKHIR` (maks. 3 baris), pindahkan `CURRENT` ke task berikutnya.
3. Sisipkan satu baris di tabel **Changelog** yang memuat 3 item: (a) status posisi (`CURRENT`/`SELESAI`), (b) ringkasan perubahan, (c) angka baseline/metrik bila berubah. Perbarui juga tabel **Baseline terkini** bila angka berubah.
4. Jika itu task terakhir sebuah tahap: tulis ringkasan tahap (5 baris) di STATE, set `CURRENT` ke `tahap berikutnya/task1`, lalu ingatkan user untuk menjalankan `handoff` dan membuka sesi baru agar konteks bersih.

## Format laporan (akhir setiap pekerjaan)

1. Apa yang diubah (file + alasan singkat).
2. Hasil build dan test (output ringkas).
3. Hasil verifikasi vs yang diharapkan (tabel bila ada angka).
4. Yang belum beres / tidak yakin.
5. Langkah berikutnya (maks. 2).

## Tips kerja

- Langkah kecil, satu file pada satu waktu, lalu build.
- Jangan refactor spekulatif. Jangan menambah dependensi di luar yang disebut task.
- Jika perintah gagal, baca error-nya dan perbaiki penyebabnya. Jangan mengulang perintah yang sama berkali-kali.
- Jangan membuat folder atau file kosong "untuk nanti".
