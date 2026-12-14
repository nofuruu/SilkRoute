# EDA: Machine Learning di Silkroute

Analisis data eksploratif sederhana untuk sisi ML proyek ini. Fokus pada
`ml_training/data/dataset.csv` (dataset fitur board + parameter router + hasil
routing). Analisis memakai statistik dasar dan empat grafik sederhana; tidak
melatih model baru dan tidak mengubah kode router.

Reproduksi:

```sh
python3 ml_training/eda.py
# grafik -> ml_training/eda_plots/
```

## 1. Apa ML yang dipakai proyek ini?

| Bagian | Peran | Data | Status |
|---|---|---|---|
| Dataset fitur board (`generate_dataset.py`) | Menyapu ukuran board, jumlah net, seed, dan 9 set `RouterParams` lalu mencatat hasil | `data/dataset.csv` (300 baris, 33 kolom) | Diadopsi sebagai data eksperimen |
| Tuning parameter (`tune.py`) | Optuna mencari `maxIter`, `viaCost`, `bendCost`, `histInc`, `presInit`, `presMult`, order | Dataset/CLI | Tidak diadopsi: 3/5 valid vs default 4/5 |
| Prediktor kemacetan CNN (`train_congestion.py`) | CNN kecil 2→16→16→1 memprediksi heatmap kemacetan 32x32 sebagai `initialHist` | Sampel heatmap dari `silkroute_export_heatmap` (160 sampel) | Tidak diadopsi: Pearson 0.3377, `mid-b` regresi |

Catatan penting: ML **bukan** router. Router A\* + PathFinder tetap merutekan,
dan setiap hasil wajib lolos `verify()`.

## 2. Gambaran dataset

- 300 baris, 33 kolom.
- Board: `w`, `h`, `layers`, `nets`, `seed`.
- Parameter: `maxIter`, `viaCost`, `bendCost`, `histInc`, `presInit`,
  `presMult`, `order`, `orderSeed`.
- Fitur: `feat_netCount`, `feat_pinCount`, `feat_avgPinsPerNet`,
  `feat_avgHpwl`, `feat_maxHpwl`, `feat_pinDensity`, `feat_longNetRatio`.
- Hasil: `ok`, `verify`, `completion`, `routed`, `total`, `overused`, `vias`,
  `length`, `iterations`, `ms`.

Temuan struktur:

- Hanya ada **34 konfigurasi board unik**, masing-masing diulang untuk 9 set
  parameter (satu konfigurasi hanya 3 baris).
- **266 dari 300 baris** memiliki fitur board yang identik dengan baris lain.
  Artinya fitur board berulang antar set parameter, bukan 300 board berbeda.
- Kolom konstan: `layers=2`, `presInit=0.5`, `order=0`, `orderSeed=1`,
  `feat_layers=2`, `completion=100.0`.
- `ok` selalu sama dengan `verify` (300/300), dan `routed == total` di semua
  baris. Jadi `verify` dan `completion` praktis duplikat/tidak informatif.
- Semua data hanya 2 layer, ukuran maksimum 80x50, jumlah net maksimum 60.

## 3. Hasil routing

- Berhasil (`ok=1`): **243/300 (81.0%)**.
- Overuse: 243 baris bernilai 0; 22 baris 1–5; 12 baris 6–50; 23 baris >50.
- Kegagalan sangat terkonsentrasi, bukan tersebar merata.

| Jumlah net | Baris | Berhasil | Overuse rata-rata |
|---|---|---|---|
| 20 | 108 | 100.0% | 0.00 |
| 40 | 108 | 87.0% | 0.35 |
| 60 | 84 | 48.8% | 33.96 |

Board yang **selalu gagal** di semua parameter:

| Board (w x h, net, seed) | Baris | Overuse rata-rata | Overuse maks |
|---|---|---|---|
| 40x30, 60 net, seed 1 | 9 | 141.3 | 158 |
| 40x30, 60 net, seed 2 | 9 | 111.8 | 126 |
| 40x30, 60 net, seed 3 | 9 | 51.6 | 60 |

Dengan kata lain, kegagalan pada dataset ini lebih ditentukan oleh **board yang
terlalu padat** daripada oleh kombinasi parameter router.

## 4. Pengaruh parameter

| maxIter | Baris | Berhasil | Overuse rata-rata |
|---|---|---|---|
| 8 | 34 | 38.2% | 12.94 |
| 15 | 34 | 82.4% | 9.44 |
| 25 | 199 | 86.4% | 9.28 |
| 40 | 33 | 90.9% | 8.58 |

`maxIter=8` jelas terlalu dini. Di atas 15, tambahan iterasi memberi manfaat
kecil. Parameter lain (`viaCost`, `bendCost`, `histInc`, `presMult`) tidak
menunjukkan pola kuat pada data ini; variasi board mendominasi.

Korelasi Pearson sederhana:

| Fitur | r terhadap `ok` | r terhadap `overused` |
|---|---|---|
| `feat_pinDensity` | **-0.657** | **+0.736** |
| `feat_pinCount` | -0.524 | +0.424 |
| `nets` | -0.508 | +0.413 |
| `maxIter` | +0.303 | — |
| `w` / `h` | +0.348 / +0.355 | -0.427 / -0.420 |

Sinyal terkuat adalah kepadatan pin (`feat_pinDensity`), bukan parameter ML.

## 5. Grafik sederhana

![Berhasil per jumlah net](eda_plots/success_by_nets.png)

![Berhasil per maxIter](eda_plots/success_by_maxiter.png)

![Sebaran overuse](eda_plots/overuse_hist.png)

![Kepadatan pin vs overuse](eda_plots/density_vs_overuse.png)

## 6. Implikasi untuk ML

1. **Risiko kebocoran data.** Karena 300 baris hanya berasal dari 34 board,
   pembagian train/validasi acak per baris akan menaruh board yang sama di
   train dan validasi. Model bisa terlihat bagus hanya karena menghafal board.
   Jika dataset ini dipakai untuk ML, gunakan pembagian **per konfigurasi
   board** (GroupKFold).
2. **Cakupan data tidak mewakili benchmark sulit.** Dataset maksimal 80x50,
   2 layer, 60 net. Benchmark `large` (100x70, 4 layer, 150 net) dan `mid-b`
   yang bermasalah tidak ada di distribusi latih. Ini menjelaskan kenapa
   tuning dan bias CNN tidak membantu pada validasi.
3. **Banyak kolom tidak informatif.** `layers`, `order`, `orderSeed`,
   `presInit`, `completion`, dan duplikasi `ok`/`verify` tidak menambah sinyal.
4. **Baseline sederhana sudah kuat.** `feat_pinDensity` dan `nets` menjelaskan
   sebagian besar kegagalan. Sebelum CNN, heuristik sederhana seperti
   "tolak/peringatkan bila kepadatan pin tinggi" lebih murah dan mudah diuji.
5. **Keputusan tidak mengadopsi CNN masuk akal.** Dengan Pearson 0.3377, MSE
   lebih buruk dari prediktor konstan (varians target), dan bias awal membuat
   `mid-b` gagal, tidak ada alasan memakai model itu di router.

## 7. Rekomendasi data berikutnya

- Tambah board besar (100x70) dan 4 layer, termasuk 150 net, agar mendekati
  benchmark sulit.
- Tambah variasi topologi/seed dan jumlah sampel per board, bukan hanya
  mengulang board yang sama dengan parameter berbeda.
- Simpan penanda `board_id` eksplisit untuk split grup.
- Buang kolom konstan/duplikat sebelum pelatihan.
- Laporkan metrik per board (bukan hanya agregat baris) agar kegagalan
  terkonsentrasi tidak tertutup rata-rata 81%.

## 8. Batasan analisis

- Hanya memakai `dataset.csv`; sampel heatmap CNN tidak dianalisis ulang di
  sini (metriknya diambil dari `CONGESTION_REPORT.md`).
- Korelasi bukan sebab-akibat; dataset berasal dari 9 set parameter, bukan
  pencarian acak yang luas.
- Grafik memakai `matplotlib` bila tersedia; analisis teks tetap berjalan
  tanpa `matplotlib`.
