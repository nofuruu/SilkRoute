---
description: Buang knowledge yang tidak dibutuhkan. Contoh /buang K3 atau /buang semua
---

@docs/STATE.md

Buang knowledge berikut dari kerja: $ARGUMENTS (`semua` berarti seluruh isi `KNOWLEDGE_DIMUAT`).

Langkah:
1. Pindahkan ID itu dari `KNOWLEDGE_DIMUAT` ke `KNOWLEDGE_DIBUANG` di `docs/STATE.md`.
2. Mulai sekarang JANGAN mengandalkan isi knowledge yang dibuang. Jika suatu saat butuh, minta user menjalankan /muat.
3. Jelaskan jujur dalam satu kalimat: teks yang sudah ada di jendela konteks tidak benar-benar hilang sampai sesi baru dimulai. Bila konteks terasa penuh atau lambat, sarankan user menjalankan /handoff lalu membuka sesi baru dan menjalankan /lanjut.
4. JANGAN mengerjakan task dan JANGAN mengubah kode.
