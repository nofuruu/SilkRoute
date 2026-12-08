# TUNING_REPORT — Tahap3 Task2 (ulang, 2026-12-01)

Hasil ulang tuning `RouterParams` dengan Optuna. **Kesimpulan: tuning TIDAK
diadopsi.** Parameter default dipertahankan karena tuned kalah pada validasi
(4/5 → 3/5; `mid-b` regresi).

## Metodologi (v2, lebih ketat dari v1)

- 100 trial Optuna TPE, seed 12345 (sama seperti v1 agar dapat dibandingkan).
- 5 board tuning seed 110-an (bukan benchmark baku), termasuk board yang sudah
  sulit di default: `75x50 n90 s116` (overuse 3) dan `80x60 n100 s112`
  (overuse 8).
- `maxIter` 10–60 (step 5); denda waktu dinaikkan `W_MS` 0.25 → 1.0 agar
  `maxIter` tinggi tidak "gratis".
- Order `random` dievaluasi pada `orderSeed` 1, 2, 3 agar tidak overfit satu
  seed.
- Invalid (net gagal / overuse > 0 / verify gagal) dihukum jauh lebih berat
  daripada length/via/ms.
- Adopsi hanya jika `tuned_valid >= default_valid`, skor rata-rata membaik,
  dan **tidak ada benchmark valid yang jadi gagal**. Hasil:
  `tuned_helps=false`, regresi `mid-b`.

## Parameter terbaik (menurut objective tuning, TIDAK dipakai)

```
maxIter=60  viaCost=3.7921  bendCost=1.6642  histInc=1.3391
presInit=1.7284  presMult=1.2161  order=random  orderSeed=1
objective=46144.61 (trial #98)
```

## Validasi 5 benchmark baku: default vs tuned

| Benchmark | Config  | Completion | Overuse | Via | Length | Iter | ms    | Verify |
|-----------|---------|-----------:|--------:|----:|-------:|-----:|------:|--------|
| small     | default | 100.0%     | 0       | 16  | 1668   | 9    | 43.4  | LULUS  |
| mid-a     | default | 100.0%     | 0       | 35  | 2330   | 11   | 79.4  | LULUS  |
| mid-b     | default | 100.0%     | 0       | 96  | 3092   | 33   | 307.1 | LULUS  |
| mid-c     | default | 100.0%     | 0       | 50  | 2540   | 10   | 95.2  | LULUS  |
| large     | default | 100.0%     | 414     | 629 | 12694  | 40   | 6032.9| GAGAL  |
| small     | tuned   | 100.0%     | 0       | 24  | 1645   | 5    | 25.3  | LULUS  |
| mid-a     | tuned   | 100.0%     | 0       | 53  | 2336   | 14   | 97.4  | LULUS  |
| mid-b     | tuned   | 100.0%     | **2**   | 131 | 3096   | 60   | 550.7 | **GAGAL** |
| mid-c     | tuned   | 100.0%     | 0       | 55  | 2509   | 11   | 94.6  | LULUS  |
| large     | tuned   | 100.0%     | 434     | 621 | 12691  | 60   | 9872.9| GAGAL  |

Ringkasan: valid 4/5 (default) vs 3/5 (tuned). Skor rata-rata 4.187.098 vs
4.447.998 (kecil lebih baik). `mid-b` yang valid di default menjadi gagal.

## Uji kandidat "lebih murah" (maxIter <= 40, order deterministik)

Untuk memastikan kegagalan bukan semata karena `maxIter` 60, kandidat terbaik
dengan `maxIter <= 40` dan order non-random diuji manual pada 5 benchmark:

```
maxIter=35  viaCost=4.5349  bendCost=2.8834  histInc=0.7349
presInit=0.9973  presMult=1.4532  order=hpwl_asc
```

| Benchmark | Overuse | Iter | ms    | Verify |
|-----------|--------:|-----:|------:|--------|
| small     | 0       | 6    | 88.5  | LULUS  |
| mid-a     | 0       | 10   | 162.9 | LULUS  |
| mid-b     | 3       | 35   | 409.7 | GAGAL  |
| mid-c     | 0       | 11   | 130.5 | LULUS  |
| large     | 443     | 35   | 5401.4| GAGAL  |

Kandidat ini juga meregresi `mid-b`, jadi tidak diadopsi.

## Catatan jujur

- Tuning tidak menemukan konfigurasi yang mengalahkan default pada validasi.
  Default (`maxIter=40, viaCost=6, bendCost=1, histInc=0.6, presInit=0.5,
  presMult=1.5, hpwl_desc`) tetap dipakai.
- Board tuning lebih sulit dari v1, tetapi tetap tidak menjamin transfer ke
  `mid-b`; sensitivitas `histInc`/`presInit` terhadap seed tampak tinggi.
- `best_params.json` menyimpan hasil terbaik tuning beserta `adopted=false` dan
  `recommended_params` = default. Router/`verify()` tidak diubah.
- Angka `ms` bervariasi antar-run mesin; perbandingan utama memakai validity,
  overuse, via, dan length.
