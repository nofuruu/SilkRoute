#pragma once
// Format board teks `.srboard`: simpan/muat board (pin, route, status routed).
#include <string>

#include "core/board.hpp"

namespace sr {

// Simpan board ke path. Mengembalikan false + pesan bila gagal.
bool saveBoard(const Board& b, const std::string& path, std::string* err = nullptr);

// Muat board dari path ke `out`. Mengembalikan false + pesan bila gagal.
bool loadBoard(const std::string& path, Board& out, std::string* err = nullptr);

} // namespace sr
