# K2: Router (A* + PathFinder)

## Cara kerja (src/router/router.cpp)
- Grid 3D `W x H x L`. Indeks sel: `l*W*H + y*W + x`.
- Tiap iterasi, SEMUA net di-rip-up lalu di-route ulang. Net multi-pin: pin disambung satu per satu ke pohon yang sudah ada (A* multi-sumber, target = pin terdekat berikutnya).
- Biaya masuk sel `c` untuk net `n`:
  `(1 + hist[c]) * (1 + pres * usage[c]) + viaCost` (viaCost hanya saat pindah layer)
- Pad milik net lain = terblokir (hard).
- Akhir iterasi: sel dengan `usage > 1` ditambah `hist += histInc`, lalu `pres *= presMult`. Berhenti jika `overused == 0` dan semua net ter-route, atau `maxIter` tercapai.
- Urutan net saat ini: bounding box (HPWL) terbesar dulu.
- Heuristik A*: jarak Manhattan (admissible karena biaya per langkah >= 1).

## Parameter (RouterParams)
| Param | Default | Arti |
|---|---|---|
| maxIter | 40 | batas iterasi negotiated congestion |
| viaCost | 6.0 | biaya pindah layer |
| histInc | 0.6 | kenaikan biaya historis pada sel bentrok |
| presInit | 0.5 | faktor penalti kemacetan awal |
| presMult | 1.5 | pengali penalti per iterasi |

## Batasan yang diketahui
- Belum ada bend penalty (jalur zig-zag tidak dihukum).
- Urutan net statis; belum bisa diganti strategi lain.
- Pada board padat belum konvergen (lihat baseline di K6).
- Clearance/track width belum dimodelkan terpisah dari grid pitch.

## Ide perbaikan (urut dari paling murah)
1. Bend penalty: state A* ditambah arah `(x, y, l, dir)`, atau penalti pasca-proses.
2. Strategi urutan net yang bisa diganti (HPWL naik/turun, acak berbobot).
3. Penjadwalan `pres`/`hist` yang lebih agresif atau adaptif.
4. Global routing kasar (coarse-to-fine) sebelum detailed routing.
5. Tuning parameter otomatis (tahap 3).

## Verifikasi (wajib)
`verify()` harus independen dari router: tidak ada sel dipakai >1 net, tiap net terhubung, semua pin terjangkau.
