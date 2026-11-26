# K5: Machine Learning

## Prinsip
ML BUKAN router. Router klasik menjamin validitas. ML membimbing: menyetel parameter, menentukan urutan, memprediksi kemacetan.

## Metode per tugas
| Tugas | Metode | Catatan |
|---|---|---|
| Tuning bobot cost (via, bend, pres, hist) | Bayesian Optimization (Optuna) atau CMA-ES | tanpa dataset besar, paling cocok untuk MVP |
| Prediksi kemacetan | CNN/GNN kecil pada heatmap kepadatan | hasilnya jadi bias cost map |
| Urutan net | imitation learning atau RL (PPO) | eksperimental, di luar scope MVP |
| Heuristik A* | model kecil memprediksi cost-to-go | tidak mengorbankan validitas bila hanya sebagai bias |
| Placement | simulated annealing dulu | di luar scope MVP |

## Urutan implementasi
1. Router klasik jalan dan terverifikasi (tahap 1).
2. Optuna mencari `RouterParams` terbaik di benchmark (tahap 3, task2).
3. Preset hasil tuning dimuat C++ dari JSON (tahap 3, task3).
4. (Opsional) prediktor kemacetan -> ONNX -> bias cost (tahap 3, task4).

## Antarmuka Python <-> C++
- Cara paling sederhana: Python memanggil `silkroute_cli` dengan flag parameter, CLI mencetak metrik dalam JSON ke stdout. Optuna memakai metrik itu sebagai objective.
- Inference di C++: ekspor model PyTorch ke ONNX, jalankan dengan ONNX Runtime di `src/ml/inference/`.

## Objective Optuna (contoh)
Minimalkan: `penalty_gagal * (net_gagal + overuse) + panjang_total + w_via * via + w_waktu * ms`.
Net gagal/overuse harus mendominasi agar hasil valid selalu dikalahkan oleh hasil tidak valid.

## Aturan
Jika ML tidak mengalahkan baseline, laporkan sebagai temuan. Jangan mengubah baseline agar ML tampak menang.
