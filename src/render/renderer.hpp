#pragma once
// Renderer OpenGL minimal (skeleton tahap 2). Saat ini hanya membersihkan layar.
#include <cstddef>

namespace sr {

class Renderer {
public:
    Renderer();
    ~Renderer();
    void clear(float r, float g, float b, float a);
    void present();
};

} // namespace sr
