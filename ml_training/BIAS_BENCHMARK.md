# Benchmark bias kemacetan vs tanpa bias (tahap3/task4)

Model: `ml_training/model/congestion.onnx` (CNN 2->16->16->1, input 32x32).
Bias diberikan sebagai `RouterParams::initialHist` (skala 1.0), router default
(maxIter 40, urutan HPWL). Diukur di mesin yang sama, satu proses per tabel.

| Benchmark | Varian | Completion | Overuse | Iter | Vias | Length | ms | verify |
|---|---|---|---|---|---|---|---|---|
| small | tanpa | 100% | 0 | 9 | 16 | 1668 | 80.2 | LULUS |
| small | bias  | 100% | 0 | 9 | 19 | 1725 | 79.6 | LULUS |
| mid-a | tanpa | 100% | 0 | 11 | 35 | 2330 | 76.1 | LULUS |
| mid-a | bias  | 100% | 0 | 9 | 35 | 2315 | 74.6 | LULUS |
| mid-b | tanpa | 100% | 0 | 33 | 96 | 3092 | 327.3 | LULUS |
| mid-b | bias  | 100% | **3** | 40 | 104 | 3182 | 491.9 | **GAGAL** |
| mid-c | tanpa | 100% | 0 | 10 | 50 | 2540 | 108.4 | LULUS |
| mid-c | bias  | 100% | 0 | 13 | 47 | 2601 | 154.2 | LULUS |
| large | tanpa | 100% | 414 | 40 | 629 | 12694 | 6476.1 | GAGAL |
| large | bias  | 100% | 427 | 40 | 589 | 12777 | 6349.9 | GAGAL |

## Kesimpulan (jujur)

Bias **tidak membantu** dan **tidak diadopsi** (default `initialHist` kosong).
Pada `mid-b` bias membuat hasil valid (overuse 0) menjadi GAGAL (overuse 3) —
regresi paling serius. `large` sudah GAGAL di kedua varian (known, overuse 414→427).

Uji skala bias lain juga gagal memperbaiki `mid-b`:

| Skala | mid-b overuse | verify |
|---|---|---|
| 0.1 | 5 | GAGAL |
| 0.25 | 4 | GAGAL |
| 0.5 | 3 | GAGAL |
| 1.0 | 3 | GAGAL |

Model sendiri hanya berkorelasi sedang dengan label (Pearson val 0.34) dan MSE
val (0.0102) lebih buruk dari prediktor konstan (varians target 0.0060). Ini
konsisten dengan sifat kemacetan yang bergantung pada keputusan routing global,
bukan hanya fitur statis board.

Angka mentah: `ml_training/bias_benchmark.csv`, metrik latih:
`ml_training/congestion_report.json`.
