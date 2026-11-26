# K4: Performa

## Anggaran (ACUAN, ukur lalu sesuaikan)
- Pan/zoom: < 16 ms/frame untuk board ~1000 komponen.
- Edit interaktif (geser komponen + DRC lokal): < 50 ms.
- Routing board kecil (< 100 net): hitungan detik. Board besar: di worker dengan progres.
- Memori: < ~500 MB untuk board menengah.

## Router
- Struktur data contiguous (struct-of-arrays), tanpa alokasi di dalam loop A*.
- Stamp (`seen`) agar tidak `memset` array besar tiap pencarian.
- Priority queue berbasis array/bucket bila `std::priority_queue` menjadi bottleneck.
- Coarse-to-fine: global routing di grid kasar, lalu detailed routing per region.
- Paralel: route net yang tidak overlap secara spasial secara bersamaan (partisi region).
- DRC inkremental: cek hanya area yang berubah.

## Mode kualitas
| Mode | maxIter | Catatan |
|---|---|---|
| Cepat | kecil (mis. 10) | berhenti dini, boleh sisa overuse dan dilaporkan |
| Seimbang | menengah (mis. 40) | default |
| Optimal | besar (mis. 100+) | boleh pakai parameter hasil tuning |

## Pengukuran
- Ukur dulu, optimasi kemudian. Pakai Tracy/Perfetto atau pencatatan waktu manual.
- Catat frame time dan waktu routing per board benchmark.
- Build: `-O2`/`-O3`, LTO. `-march=native` hanya untuk build internal.
