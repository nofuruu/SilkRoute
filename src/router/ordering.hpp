#pragma once
// Strategi urutan net sebelum routing (dapat diganti oleh ML di tahap berikutnya).
#include "core/board.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sr {

enum class NetOrder {
    HpwlDesc,        // bounding box terbesar dulu (default, perilaku lama)
    HpwlAsc,         // bounding box terkecil dulu
    WeightedRandom   // acak dengan bobot HPWL (lebih besar = lebih sering dipilih awal)
};

// Hasilkan urutan indeks net (permutasi 0..n-1, masing-masing tepat sekali).
std::vector<int> makeOrder(const Board& b, NetOrder order, unsigned seed);

} // namespace sr
