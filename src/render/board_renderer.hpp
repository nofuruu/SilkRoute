#pragma once
// Renderer board PCB ter-batch: track, pad, via per layer dalam VBO terpisah.
// Buffer hanya dibangun ulang saat board berubah (dirty flag), bukan tiap frame.
#include "core/board.hpp"
#include "render/board_style.hpp"

namespace sr {

class BoardRenderer {
public:
    BoardRenderer();
    ~BoardRenderer();

    // Simpan salinan board dan tandai buffer perlu dibangun ulang.
    void setBoard(const Board& b);

    // Skin tampilan: protoboard (ikut tema) atau PCB hijau.
    void setSkin(BoardSkin skin);
    BoardSkin skin() const { return skin_; }

    // Tema memengaruhi palet protoboard; PCB tetap hijau.
    void setDarkTheme(bool dark);

    // Lebar visual jalur sebagai fraksi satu sel grid (0.05 - 0.80).
    void setTrackWidth(float w);
    float trackWidth() const { return trackWidth_; }

    // Gambar board. showTop/showBottom untuk toggle layer.
    // viewProj: matriks 4x4 column-major.
    void render(const float* viewProj, bool showTop, bool showBottom,
                float topAlpha = 1.0f, float bottomAlpha = 1.0f);

    int  rebuildCount() const { return rebuildCount_; }
    bool hasBoard() const { return hasBoard_; }

private:
    void buildBuffers();
    void destroyBuffers();

    Board board_;
    bool hasBoard_ = false;
    bool dirty_ = true;
    BoardSkin skin_ = BoardSkin::Protoboard;
    bool darkTheme_ = true;
    float trackWidth_ = 0.20f;
    int  rebuildCount_ = 0;

    unsigned program_ = 0;
    unsigned vaoTop_ = 0, vboTop_ = 0;
    unsigned vaoBot_ = 0, vboBot_ = 0;
    unsigned vaoPads_ = 0, vboPads_ = 0;
    unsigned vaoVias_ = 0, vboVias_ = 0;
    int countTop_ = 0, countBot_ = 0, countPads_ = 0, countVias_ = 0;
    int uViewProj_ = -1;
    int uAlpha_ = -1;
};

} // namespace sr
