#pragma once
// Panel kanvas: window transparan di node tengah. Menyimpan rect layar
// (koordinat logis ImGui) agar gui_main bisa mengatur glViewport/glScissor.
#include "ui/ui_state.hpp"

namespace sr {

void drawCanvasPanel(UiState& st);

} // namespace sr
