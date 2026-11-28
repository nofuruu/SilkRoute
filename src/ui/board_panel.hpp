#pragma once
// Panel kanan: info board, toggle layer, statistik, daftar net, debug.
#include "core/board.hpp"
#include "ui/ui_state.hpp"

namespace sr {

void drawBoardPanel(UiState& st, const Board& board);

} // namespace sr
