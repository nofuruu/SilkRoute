# Laporan prediktor kemacetan (tahap3/task4)

- Sampel: 160 (train 128 / val 32)
- Grid: 32x32, label dari routing 1 iterasi
- Val MSE: 0.010232 (varians target 0.005991)
- Val MAE: 0.075446
- Korelasi Pearson (val): 0.3377
- ONNX Runtime MSE: 0.010231786407530308
- Model: `ml_training/model/congestion.onnx`

Bias ini hanya membimbing cost awal router; `verify()` tetap wajib lulus.
