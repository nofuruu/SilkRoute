# Laporan Tuning `RouterParams` (tahap3/task2)

Perintah:

```
python3 ml_training/tune.py --trials 100
```

- Metode: Optuna TPE 5.1.0 (`direction=minimize`), 100 trial, seed Optuna **12345**.
- Set TUNING (tidak dipakai validasi), seed 100-an:
  `40x30/n30/s100`, `50x35/n40/s101`, `60x40/n50/s102`, `60x40/n60/s103`, `70x45/n70/s104`.
- Validasi: 5 benchmark baku K6 (`small`, `mid-a`, `mid-b`, `mid-c`, `large`).
- Objective per board (rata-rata 5 board tuning):

```
200000*failedNets + 50000*overuse + 200000*(verify?0:1) + length + 8*vias + 0.25*ms
```

Hasil invalid (net gagal / overuse / verify gagal) dihukum jauh lebih berat daripada
panjang, via, dan waktu.

## Parameter terbaik

| Parameter | Nilai |
|---|---|
| maxIter | 85 |
| viaCost | 11.1786 |
| bendCost | 1.7648 |
| histInc | 0.3015 |
| presInit | 1.9705 |
| presMult | 1.0745 |
| order | random |
| orderSeed | 1 |

Objective terbaik (set tuning): **2521.19** (trial #63).
Untuk pembanding, objective parameter default pada set tuning yang sama: **2747.50**.
Jadi pada data tuning, hasil tuning ~8.2% lebih baik.

## Validasi pada 5 benchmark baku (default vs tuned)

| Benchmark | Config | Completion | Overuse | Via | Length | Iter | ms | Verify |
|---|---|---|---:|---:|---:|---:|---:|---|
| small | default | 100.0% | 0 | 16 | 1668 | 9 | 52.8 | LULUS |
| small | tuned | 100.0% | 0 | 12 | 1692 | 27 | 117.9 | LULUS |
| mid-a | default | 100.0% | 0 | 35 | 2330 | 11 | 70.7 | LULUS |
| mid-a | tuned | 100.0% | 0 | 26 | 2315 | 31 | 173.1 | LULUS |
| mid-b | default | 100.0% | 0 | 96 | 3092 | 33 | 264.8 | LULUS |
| mid-b | tuned | 100.0% | **3** | 80 | 3060 | 85 | 611.4 | **GAGAL** |
| mid-c | default | 100.0% | 0 | 50 | 2540 | 10 | 83.1 | LULUS |
| mid-c | tuned | 100.0% | 0 | 37 | 2528 | 43 | 228.4 | LULUS |
| large | default | 100.0% | 414 | 629 | 12694 | 40 | 5802.1 | GAGAL |
| large | tuned | 100.0% | **381** | 465 | 12301 | 85 | 10027.7 | GAGAL |

Ringkasan: valid (verify LULUS & overuse 0) **default 4/5 vs tuned 3/5**.
Skor rata-rata validasi: default 4,186,100 vs tuned 3,925,929.

## Kesimpulan (jujur)

Tuning **TIDAK terbukti membantu** pada set validasi. Parameter hasil tuning
memang lebih baik pada data tuning dan menurunkan via/length saat tetap valid
(small 16→12, mid-a 35→26, mid-c 50→37), serta menurunkan overuse `large`
(414→381), tetapi membuat `mid-b` gagal (overuse 3) dan jauh lebih lambat
(iterasi 85, large ~1.7x ms). Karena `mid-b` adalah holdout yang sebelumnya
LULUS, hasil tuning tidak diadopsi sebagai default.

Catatan: angka `ms` bervariasi antar-run (noise mesin); completion/overuse/via/length
deterministik untuk seed dan parameter yang sama.
