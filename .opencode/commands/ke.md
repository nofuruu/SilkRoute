---
description: Pindahkan CURRENT ke tahap/task lain. Contoh /ke tahap2 task3
---

@docs/STATE.md

Pindahkan penunjuk kerja ke `$1/$2`.

Langkah:
1. Pastikan file `docs/tahap/$1/$2.md` ada. Jika tidak, berhenti dan beri tahu user.
2. Baca HANYA baris `STATUS:` dan bagian "Baca" dari file task itu.
3. Ubah di `docs/STATE.md`: `CURRENT: $1/$2` dan `TAHAP_AKTIF: $1`.
4. Bandingkan bagian "Baca" task itu dengan `KNOWLEDGE_DIMUAT`. Catat knowledge yang perlu dimuat dan yang bisa dibuang di STATE (jangan membaca isi knowledge sekarang).
5. Jika ada task sebelum `$2` pada tahap yang sama atau tahap sebelumnya yang belum `DONE`, sebutkan sebagai PERINGATAN (jangan menolak).
6. JANGAN mengerjakan task. Laporkan: posisi baru, knowledge yang perlu dimuat/dibuang, peringatan. Beri tahu user untuk menjalankan /lanjut.
