#pragma once
// Gambar badan komponen + detail silkscreen di atas board.
// Memakai OverlayRenderer (dunia grid), tanpa dependensi ImGui.
#include "render/board_style.hpp"

namespace sr {

class OverlayRenderer;
struct Board;

struct ComponentRenderStyle {
    BoardSkin skin = BoardSkin::Protoboard;
    bool darkTheme = true;
    int selected = -1;
    int hovered = -1;
    float zoom = 8.0f;
};

void renderComponentBodies(OverlayRenderer& overlay, const Board& board,
                           const ComponentRenderStyle& style);

} // namespace sr
