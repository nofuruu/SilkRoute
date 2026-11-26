# Tahap1 · Task4: Interface strategi urutan net

STATUS: TODO

## Tujuan
Membuat urutan net bisa diganti (nanti ML bisa memilih/menyetel strategi) tanpa mengubah inti router.

## Baca
- K2 (hanya ini)

## Boleh ubah
- `src/router/` (file baru `ordering.hpp/.cpp`), `CMakeLists.txt`, `tests/`

## Jangan ubah
- `verify()`, cost function, `Board`.

## Langkah
1. Buat `ordering.hpp` dengan `enum class NetOrder { HpwlDesc, HpwlAsc, WeightedRandom }` dan fungsi `std::vector<int> makeOrder(const Board&, NetOrder, unsigned seed)`.
2. Tambah `NetOrder order = NetOrder::HpwlDesc;` dan `unsigned orderSeed = 1;` ke `RouterParams`.
3. Ganti blok pengurutan di `router.cpp` agar memanggil `makeOrder`.
4. Opsional: pada iterasi ke-k (k > 1) boleh memajukan net yang gagal/bentrok di iterasi sebelumnya (laporkan jika dilakukan).
5. Test: `makeOrder` menghasilkan permutasi valid (semua indeks tepat sekali) untuk tiap strategi; `HpwlDesc` berurutan menurun.

## Kriteria selesai
- Build bersih, `ctest` lulus.
- Perilaku default (HpwlDesc) identik dengan sebelumnya: hasil `small` sama persis (panjang dan via sama).
- Tiga strategi bisa dipilih lewat `RouterParams`.

## Verifikasi
```
cmake --build build && ctest --test-dir build --output-on-failure
./build/silkroute_cli 60 40 40 1 /tmp/a.svg
```

## Setelah selesai
CURRENT berikutnya: `tahap1/task5`.
