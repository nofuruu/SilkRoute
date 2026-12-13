#pragma once
// App shell: menu bar, dock space full-viewport, dan layout default.
#include <string>

#include "ui/ui_state.hpp"

namespace sr {

// Menu bar utama (View / Help).
void drawMainMenuBar(UiState& st);

// Toolbar tetap di bawah menu bar: file, alat, routing.
void drawCommandBar(UiState& st);

// Ribbon komponen di bawah toolbar: ikon bentuk fisik + nama komponen.
void drawPaletteBar(UiState& st);

// Host dock full-viewport. Membangun layout default bila node belum ada
// atau saat "Reset layout" diminta.
void drawDockSpace(UiState& st);

} // namespace sr
