# Tahap3 · Task5: Laporan perbandingan

STATUS: DONE

## Tujuan
Satu laporan jujur yang membandingkan: baseline awal, setelah perbaikan tahap 1, dan setelah tuning/ML tahap 3.

## Baca
- K6 (hanya ini)

## Boleh ubah
- `docs/REPORT.md` (baru), `docs/STATE.md`

## Jangan ubah
- Kode, parameter, benchmark.

## Langkah
1. Jalankan `tools/benchmark.sh` dengan tiga konfigurasi: default awal, default setelah tahap 1, dan `--params data/presets/tuned.json`.
2. Susun tabel per benchmark: completion, overuse, verify, vias, length, ms.
3. Tulis kesimpulan: apa yang membantu, apa yang tidak, apa batasan (mis. benchmark sintetis, kecil, satu seed per ukuran).
4. Tulis 3 saran lanjutan yang realistis.

## Kriteria selesai
- `docs/REPORT.md` berisi tabel tiga konfigurasi untuk 5 benchmark baku dan kesimpulan.
- Semua angka di laporan berasal dari eksekusi nyata (sertakan perintah yang dipakai).

## Verifikasi
```
bash tools/benchmark.sh
```

## Setelah selesai (task terakhir tahap 3)
Ringkasan akhir di STATE. Proyek siap untuk demo atau tahap berikutnya (di luar scope MVP: RL urutan net, 3D, export Gerber).
