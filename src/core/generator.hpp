#pragma once
// Generator board acak (digunakan oleh CLI dan nanti oleh Python/Optuna).
// Hasil identik untuk seed yang sama.
#include "core/board.hpp"
#include <cstdint>

namespace sr {

Board makeRandomBoard(int w, int h, int nNets, unsigned seed);

} // namespace sr
