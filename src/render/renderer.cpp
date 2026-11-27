#include "render/renderer.hpp"

#include <glad/gl.h>

namespace sr {

Renderer::Renderer() {}

Renderer::~Renderer() {}

void Renderer::clear(float r, float g, float b, float a) {
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::present() {
    // Tidak ada apa-apa di sini untuk skeleton; swap buffer di gui_main.cpp.
}

} // namespace sr
