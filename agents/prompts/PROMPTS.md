# PROMPTS: prompt siap tempel

Ada dua cara memakai prompt ini:

1. **Slash command di opencode** (disarankan): file di `.opencode/commands/` sudah menjadi command `/lanjut`, `/status`, `/ke`, `/muat`, `/buang`, `/handoff`, `/buntu`. Teks lengkapnya ada di file masing-masing.
2. **Tempel manual**: jika command tidak terbaca di versi opencode Anda, tempel teks di bawah ini ke chat. Ganti bagian `<...>`.

Alur normal: `/status` -> `/lanjut` -> (ulangi `/lanjut` sampai task `DONE`) -> otomatis maju ke task berikutnya -> pada pergantian tahap jalankan `/handoff`, buka sesi baru, `/lanjut`.

---

## 1. LANJUT (naik level otomatis)

```
Baca docs/STATE.md dan docs/HANDOFF.md (abaikan HANDOFF jika isinya "KOSONG").
Ikuti protokol di AGENTS.md.
Kerjakan HANYA task di baris CURRENT: baca file task itu, lalu hanya knowledge yang tercantum di bagian "Baca".
Bandingkan dengan KNOWLEDGE_DIMUAT: muat yang baru, buang yang tidak diperlukan, perbarui STATE.
Build dan test tiap perubahan kecil. Jalankan bagian "Verifikasi".
Task SELESAI hanya jika SEMUA "Kriteria selesai" terpenuhi. Jika selesai: STATUS jadi DONE, perbarui STATE, pindahkan CURRENT ke task berikutnya.
Jika buntu: berhenti, tulis BLOCKED, jelaskan. Jangan menebak.
Akhiri dengan format laporan di AGENTS.md. Jangan lanjut ke task berikutnya di sesi ini.
```

## 2. STATUS

```
Baca docs/STATE.md. Ringkas maksimal 10 baris: CURRENT, tahap aktif, knowledge dimuat, task selesai, BLOCKED, saran berikutnya. Jangan ubah file apa pun.
```

## 3. KE (pindah level secara manual)

```
Pindahkan CURRENT di docs/STATE.md ke <tahapN>/<taskM> dan set TAHAP_AKTIF.
Pastikan file docs/tahap/<tahapN>/<taskM>.md ada. Baca hanya baris STATUS dan bagian "Baca" dari file itu.
Catat di STATE knowledge yang perlu dimuat dan yang bisa dibuang (jangan baca isi knowledge sekarang).
Jika ada task sebelumnya yang belum DONE, beri peringatan (jangan menolak).
Jangan mengerjakan task. Lapor lalu tunggu saya menjalankan "lanjut".
```

Contoh: `<tahapN>/<taskM>` = `tahap2/task3`. Mundur ke task yang sudah `DONE` juga boleh (mis. untuk memperbaiki sesuatu): ubah `STATUS:` task itu kembali ke `TODO` jika memang perlu dikerjakan ulang.

## 4. MUAT / KEMBALI KE KNOWLEDGE TERTENTU

```
Muat knowledge: <K2 K4>.
Untuk tiap ID, baca docs/knowledge/<ID>-*.md. Tambahkan ke KNOWLEDGE_DIMUAT di docs/STATE.md.
Balas dengan ringkasan maksimal 5 poin per knowledge, hanya yang relevan untuk task CURRENT.
Jangan mengerjakan task dan jangan mengubah kode.
```

Peta ID: K1 arsitektur, K2 router, K3 GUI/render, K4 performa, K5 ML, K6 dataset/metrik.

## 5. BUANG KNOWLEDGE YANG TIDAK DIBUTUHKAN

```
Buang knowledge: <K3> (atau "semua").
Pindahkan ID itu dari KNOWLEDGE_DIMUAT ke KNOWLEDGE_DIBUANG di docs/STATE.md.
Jangan mengandalkan isi knowledge itu lagi. Jika butuh, saya akan meminta "muat".
Jangan mengerjakan task dan jangan mengubah kode.
```

Catatan jujur: perintah ini mengatur apa yang agent BOLEH pakai, tetapi teks yang sudah masuk jendela konteks baru benar-benar hilang di sesi baru. Untuk pembuangan sungguhan, pakai prompt nomor 6 lalu buka sesi baru.

## 6. HANDOFF (reset konteks dengan aman)

```
Tulis docs/HANDOFF.md (timpa), maksimal 30 baris: CURRENT, SELESAI SESI INI, FILE DIUBAH, VERIFIKASI TERAKHIR (perintah + hasil), MASALAH TERBUKA, LANGKAH BERIKUTNYA (maks 3), KNOWLEDGE YANG PERLU DIMUAT ULANG (hanya ID).
Perbarui CATATAN_TERAKHIR di docs/STATE.md. Akhiri dengan: "Buka sesi baru, lalu jalankan lanjut."
```

Lalu: buka sesi baru -> kirim prompt nomor 1 (LANJUT). Agent akan membaca HANDOFF, memuat ulang hanya knowledge yang perlu, dan mengosongkan HANDOFF.

## 7. BUNTU

```
Hentikan pekerjaan. Tulis di docs/STATE.md bagian BLOCKED: task, apa yang dicoba, pesan error persis, dugaan penyebab (tandai fakta vs dugaan).
Balas: ringkasan masalah, maksimal 3 opsi jalan keluar + konsekuensi, dan satu pertanyaan konkret untuk saya.
Jangan ubah kode lagi dan jangan mengerjakan task lain.
```

## 8. TUGAS DI LUAR RENCANA (sisipan)

```
TUGAS: <satu kalimat>
KONTEKS: <file/modul terkait>
KRITERIA SELESAI: <metrik atau perilaku yang bisa diperiksa>
BATASAN: <apa yang tidak boleh diubah>
Kerjakan tanpa mengubah CURRENT di docs/STATE.md. Setelah selesai, catat satu baris di CATATAN_TERAKHIR dan kembali ke task CURRENT saat saya menjalankan "lanjut".
```

---

## Tips untuk model terbuka/ringan (mis. Nemotron di opencode)

Catatan: ini tips umum, belum diuji pada model tertentu.

- Kirim SATU prompt per giliran dan tunggu selesai. Jangan menumpuk perintah.
- Jika agent mulai melenceng (membuka banyak file, mengerjakan hal di luar task), kirim `status`, lalu `lanjut` lagi, atau pakai `handoff` + sesi baru.
- Jika hasil verifikasi diklaim lulus tanpa output nyata, minta: "Tempel output perintah Verifikasi apa adanya."
- Bila konteks terasa penuh atau jawaban melambat, jalankan `handoff` dan mulai sesi baru, itu lebih ampuh daripada `buang`.
