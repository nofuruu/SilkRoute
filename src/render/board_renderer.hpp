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

    // Skin tampilan: protoboard (ikut tema) atau PCB .
    void setSkin(BoardSkin skin);
    BoardSkin skin() const { return skin_; }

    // Tema memengaruhi palet protoboard; PCB tetap hijau.
    void setDarkTheme(bool dark);

    // Lebar visual jalur sebagai fraksi satu sel grid (0.05 - 0.80).
    void setTrackWidth(float w);
    float trackWidth() const { return trackWidth_; }

    // Warna kustom per layer (sesi GUI). Net dengan warna sendiri
    // (Board Net.hasColor) selalu didahulukan atas override layer.
    void setLayerColorOverride(int layer, bool enabled, const float rgb[3]);

    // Gambar board. visible/alpha per layer (maks. 4 layer).
    // viewProj: matriks 4x4 column-major.
    static constexpr int kMaxLayers = 4;
    void render(const float* viewProj, const bool* visible, const float* alpha,
                int layers);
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
    bool layerColorOn_[kMaxLayers] = {};
    float layerColor_[kMaxLayers][3] = {};
    int  rebuildCount_ = 0;

    unsigned program_ = 0;
    unsigned vaoLayer_[kMaxLayers] = {};
    unsigned vboLayer_[kMaxLayers] = {};
    int countLayer_[kMaxLayers] = {};
    unsigned vaoPads_ = 0, vboPads_ = 0;
    unsigned vaoVias_ = 0, vboVias_ = 0;
    int countPads_ = 0, countVias_ = 0;
    int uViewProj_ = -1;
    int uAlpha_ = -1;
};

} // namespace sr
