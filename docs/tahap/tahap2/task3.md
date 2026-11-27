# Tahap2 · Task3: Routing di worker thread + progres live + batal

STATUS: DONE

## Tujuan
Menekan tombol Route tidak membekukan UI; hasil parsial terlihat; bisa dibatalkan.

## Baca
- K1, K3, K4 (hanya ini)

## Boleh ubah
- `src/router/router.hpp/.cpp` (tambah callback progres + batal, tanpa dependensi GUI), `src/app/`, `src/ui/`, `tests/`

## Jangan ubah
- Logika cost/PathFinder, `verify()`.

## Langkah
1. Di router, tambah `struct RouteProgress { int iteration; int overused; int routedNets; }` dan opsi callback `std::function<bool(const RouteProgress&)>` pada `Router` (mengembalikan `false` berarti batalkan). Dipanggil sekali per iterasi.
2. Tambah test (tanpa GUI): callback dipanggil sebanyak iterasi; mengembalikan `false` menghentikan routing dan hasilnya tetap valid dibaca (tidak crash).
3. Di GUI: tombol Route menjalankan `std::jthread` atau `std::thread` yang memanggil router pada SALINAN board. Hasil parsial dikirim ke thread UI secara aman-thread (mutex atau antrean), lalu renderer rebuild.
4. Tombol Batal memanggil flag atomic yang dibaca callback.
5. Tampilkan iterasi, overuse, dan status (berjalan / selesai / dibatalkan / gagal verify) di panel.

## Kriteria selesai
- `ctest` lulus termasuk test callback dan batal.
- Tidak ada data race yang jelas (UI hanya membaca snapshot, bukan board yang sedang diubah worker). Jelaskan mekanismenya di laporan.
- Bila ada layar: UI tetap responsif (pan/zoom jalan) selama routing `large`. Bila tidak ada layar: laporkan belum diuji.

## Verifikasi
```
cmake --build build && ctest --test-dir build --output-on-failure
cmake --build build_gui
```

## Setelah selesai
CURRENT berikutnya: `tahap2/task4`.
