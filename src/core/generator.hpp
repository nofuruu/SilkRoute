#pragma once
// Generator board acak (digunakan oleh CLI dan nanti oleh Python/Optuna).
// Hasil identik untuk seed yang sama.
#include "core/board.hpp"
#include <cstdint>

namespace sr {

// `layers` default 2 agar pemanggil lama tidak berubah. Board besar yang padat
// butuh lebih banyak layer (mis. benchmark large memakai 4).
Board makeRandomBoard(int w, int h, int nNets, unsigned seed, int layers = 2);

} // namespace sr
