#pragma once
// Overlay vektor 2D (grid, outline, highlight) dalam satu draw call per flush.
// Koordinat dunia = satuan grid; viewProj sama dengan BoardRenderer.
#include <vector>

namespace sr {

class OverlayRenderer {
public:
    OverlayRenderer();
    ~OverlayRenderer();

    // Mulai batch baru dengan matriks view-proj (column-major 4x4).
    void begin(const float* viewProj);

    void addLine(float x0, float y0, float x1, float y1, float width,
                 float r, float g, float b, float a);
    void addRect(float x0, float y0, float x1, float y1, float width,
                 float r, float g, float b, float a);
    void addRectFilled(float x0, float y0, float x1, float y1,
                       float r, float g, float b, float a);
    void addCircleFilled(float cx, float cy, float radius,
                         float r, float g, float b, float a, int segments = 28);
    void addCircle(float cx, float cy, float radius, float width,
                   float r, float g, float b, float a, int segments = 28);

    // Kirim isi batch ke GPU lalu gambar.
    void flush();

private:
    void push(float x, float y, float r, float g, float b, float a);

    unsigned program_ = 0;
    unsigned vao_ = 0, vbo_ = 0;
    int uViewProj_ = -1;
    float viewProj_[16] = {};
    std::vector<float> verts_;
    int count_ = 0;
};

} // namespace sr
