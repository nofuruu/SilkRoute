---
description: Kerjakan task CURRENT (naik level otomatis sesuai STATE.md)
---

Status proyek saat ini:

@docs/STATE.md

Serah-terima sesi sebelumnya (abaikan bila isinya hanya "KOSONG"):

@docs/HANDOFF.md

Ikuti protokol di AGENTS.md:
1. Tentukan task dari baris `CURRENT` di STATE. Baca HANYA file task itu (`docs/tahap/<tahap>/<task>.md`).
2. Baca HANYA knowledge yang tercantum di bagian "Baca" task itu. Bandingkan dengan `KNOWLEDGE_DIMUAT`: muat yang baru, buang yang tidak lagi diperlukan, lalu perbarui STATE.
3. Jika HANDOFF.md berisi serah-terima, pakai sebagai konteks lalu ubah isinya menjadi `KOSONG`.
4. Kerjakan langkah-langkah task. Build dan test setelah tiap perubahan kecil.
5. Jalankan perintah di bagian "Verifikasi". Task SELESAI hanya jika SEMUA "Kriteria selesai" terpenuhi.
6. Jika selesai: ubah `STATUS:` di file task menjadi `DONE`, perbarui STATE (SELESAI, CATATAN_TERAKHIR, CURRENT ke task berikutnya). Jika itu task terakhir tahap, ikuti aturan pergantian tahap di AGENTS.md.
7. Jika buntu atau tidak yakin: berhenti, tulis di BLOCKED, jelaskan. Jangan menebak.
8. Akhiri dengan format laporan di AGENTS.md. Jangan mengerjakan task berikutnya dalam sesi yang sama kecuali user meminta.

Catatan tambahan dari user (boleh kosong): $ARGUMENTS
