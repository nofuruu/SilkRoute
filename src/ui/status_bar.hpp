#pragma once
// Status bar bawah: koordinat sel, zoom, net terpilih, status routing, FPS.
#include "ui/ui_state.hpp"

namespace sr {

void drawStatusBar(UiState& st, const char* selectedNetName);

} // namespace sr
