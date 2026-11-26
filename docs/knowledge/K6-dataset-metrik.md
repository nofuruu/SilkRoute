# K6: Dataset, Metrik, Benchmark

## Dataset
- Sintetis (utama): generator board acak (ukuran, jumlah net, jumlah pin per net, kepadatan, layer). Jalankan router dengan banyak konfigurasi, simpan fitur + parameter + metrik hasil sebagai label. Data tak terbatas dan label otomatis.
- Nyata (opsional): proyek KiCad open-source (`.kicad_pcb`) sebagai ground truth manusia; benchmark Specctra DSN/Freerouting untuk pembanding; benchmark global routing ISPD untuk uji algoritma grid.

## Metrik (wajib dicatat tiap benchmark)
| Metrik | Arti | Target |
|---|---|---|
| completion | net ter-route / total | 100% |
| overuse | sel dipakai >1 net | 0 |
| verify | hasil `verify()` independen | LULUS |
| length | total sel tembaga | makin kecil makin baik |
| vias | jumlah via | makin kecil makin baik |
| ms | waktu routing | sesuai K4 |

## Benchmark baku (set tetap agar perbandingan adil)
| Nama | Grid | Net | Seed |
|---|---|---|---|
| small | 60x40 | 40 | 1 |
| mid-a | 60x40 | 60 | 2 |
| mid-b | 60x40 | 60 | 3 |
| mid-c | 60x40 | 60 | 4 |
| large | 100x70 | 150 | 7 |

## Baseline awal (sebelum perbaikan)
| Benchmark | Hasil |
|---|---|
| small | 40/40, overuse 0, 15 via, LULUS |
| mid-a | 60/60, overuse 0, LULUS |
| mid-b | belum konvergen, overuse ~3 setelah 40 iterasi, verify GAGAL |
| mid-c | 60/60, overuse 0, LULUS |
| large | gagal, overuse ratusan, ~2,4 detik |

Mid-b dan large adalah kegagalan yang DISENGAJA dicatat sebagai target perbaikan. Jangan diubah agar terlihat lulus.

## Pembanding
Router tanpa ML (baseline), Freerouting (bila tersedia), dan routing manusia dari repo open-source.
