#pragma once
// Dialog file (modal ImGui): New board, Open, Save As, Export SVG.
// Tidak melakukan I/O sendiri; mengisi aksi yang dijalankan gui_main.
#include <string>

#include "ui/ui_state.hpp"

namespace sr {

struct FileDialogAction {
    bool doNew = false;
    int w = 100, h = 70, nets = 150, layers = 2;
    unsigned seed = 7;

    bool doOpen = false;
    std::string openPath;

    bool doSaveAs = false;
    std::string savePath;

    bool doExportSvg = false;
    std::string exportPath;
};

// Tangani request* -> buka modal, gambar modal, isi `act` bila user menekan aksi.
void drawFileDialogs(UiState& st, FileDialogAction& act);

} // namespace sr
