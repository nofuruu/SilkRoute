# Tahap3 · Task4 (OPSIONAL): Prediktor kemacetan -> ONNX -> bias cost

STATUS: DONE (hasil negatif: bias tidak membantu, tidak diadopsi)

## Tujuan
Model kecil memprediksi area macet dari fitur board, lalu hasilnya dipakai sebagai bias awal pada cost map router. Kerjakan hanya jika task1-3 sudah `DONE` dan waktu masih ada.

## Baca
- K5, K6 (hanya ini)

## Boleh ubah
- `ml_training/`, `src/ml/` (baru), `src/router/` (titik masuk bias cost opsional), `CMakeLists.txt`, `tests/`

## Jangan ubah
- `verify()`. Router harus tetap valid dan bisa jalan TANPA model (bias = nol).

## Langkah
1. Dari router, ekspor heatmap `usage`/overuse akhir per board (grid yang diturunkan resolusinya) sebagai label. Fitur: heatmap kepadatan pin dan bounding box net (grid yang sama).
2. Latih CNN kecil (PyTorch) memetakan fitur -> heatmap kemacetan. Evaluasi dengan korelasi/MSE pada board yang tidak dipakai latihan.
3. Ekspor ke ONNX. Integrasikan ONNX Runtime hanya jika bisa dipasang di mesin ini; jika tidak, laporkan dan hentikan di sini.
4. `ml/inference/`: muat model, hasilkan heatmap, kirim ke router sebagai `std::vector<float>` bias awal `hist`.
5. Bandingkan dengan dan tanpa bias pada 5 benchmark baku.

## Kriteria selesai
- Model + skrip latih ada, metrik evaluasi tercatat.
- Tabel dengan vs tanpa bias (completion, overuse, iterasi, ms).
- Jika tidak membantu, tulis demikian dan tandai tetap `DONE` (hasil negatif yang jujur adalah hasil).

## Verifikasi
```
python3 ml_training/train_congestion.py
cmake --build build && ctest --test-dir build --output-on-failure
```

## Setelah selesai
CURRENT berikutnya: `tahap3/task5`.

## Hasil

- Dataset: 160 sampel heatmap 32x32 dari `silkroute_export_heatmap` (label = overuse
  routing 1 iterasi; fitur = kepadatan pin + bbox net).
- Model: CNN 2→16→16→1, val MSE 0.01023 (varians target 0.00599), Pearson 0.3377.
  ONNX diekspor ke `ml_training/model/congestion.onnx`; inference C++ via ONNX Runtime
  1.20.1 (`src/ml/inference/`), dicek cocok dengan PyTorch (MSE 0.01023).
- Integrasi: `RouterParams::initialHist` (bias awal hist). Default kosong = tanpa bias;
  router tetap valid tanpa model. `verify()` tidak diubah.
- Benchmark 5 board (skala 1.0): `mid-b` regresi LULUS→GAGAL (overuse 0→3);
  `mid-a` iter 11→9; lainnya tidak lebih baik. Skala 0.1/0.25/0.5 juga membuat
  `mid-b` GAGAL. **Bias tidak diadopsi.** Tabel lengkap: `ml_training/BIAS_BENCHMARK.md`.
