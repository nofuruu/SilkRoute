#pragma once
// Panel kiri: aksi routing, mode kecepatan, status/progres, undo/redo.
#include <string>

#include "ui/ui_state.hpp"

namespace sr {

void drawRoutingPanel(UiState& st, const std::string& version);

} // namespace sr
