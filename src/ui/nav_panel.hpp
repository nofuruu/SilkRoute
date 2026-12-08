#pragma once
// Nav panel: pusat kontrol utama (tools, komponen, routing, layer).
#include <string>

#include "core/board.hpp"
#include "ui/ui_state.hpp"

namespace sr {

void drawNavPanel(UiState& st, const Board& board, const std::string& version);

} // namespace sr
