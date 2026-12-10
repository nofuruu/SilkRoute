#pragma once
// Pemeriksaan independen hasil routing: tidak ada sel dipakai >1 net,
// tiap net terhubung, semua pin terjangkau.
#include "core/board.hpp"
#include <string>

namespace sr {

struct VerifyResult {
    bool ok = false;
    std::string message;
    int netIndex = -1;   // net yang menyebabkan kegagalan, bila ada
};

VerifyResult verify(const Board& b);

} // namespace sr
