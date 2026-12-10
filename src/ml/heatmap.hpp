#pragma once
// Heatmap turunan dari board untuk prediktor kemacetan (tahap3/task4).
// Fitur dan label memakai grid kasar yang sama (gw x gh) agar bisa dipakai CNN.
#include <vector>

#include "core/board.hpp"

namespace sr {

// Kepadatan pin per sel kasar (rata-rata pin per sel grid halus dalam bin).
std::vector<float> pinDensityHeatmap(const Board& b, int gw, int gh);

// Fraksi net yang bounding box-nya menutupi tiap bin (0..1).
std::vector<float> netBboxHeatmap(const Board& b, int gw, int gh);

// Label kemacetan: rata-rata max(0, usage-1) per sel halus per layer, di-clamp 1.
// `usage` berukuran W*H*L (hasil Router::lastUsage()).
std::vector<float> overuseHeatmap(const Board& b, const std::vector<int>& usage,
                                  int gw, int gh);

// Kembalikan bias hist per sel halus (W*H*L) dari heatmap kasar, dikali `scale`.
std::vector<float> expandBias(const Board& b, const std::vector<float>& coarse,
                              int gw, int gh, float scale);

} // namespace sr
