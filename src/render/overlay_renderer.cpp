#include "render/overlay_renderer.hpp"

#include <glad/gl.h>

#include <cmath>
#include <cstdio>

namespace sr {
namespace {

constexpr int kStride = 6; // pos(2) + color(4)
constexpr int kStrideBytes = kStride * (int)sizeof(float);

unsigned compileShader(unsigned type, const char* src) {
    unsigned s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    int ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Overlay shader error: %s\n", log);
    }
    return s;
}

unsigned linkProgram() {
    static const char* vs = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec4 aColor;
uniform mat4 uViewProj;
out vec4 vColor;
void main() {
    gl_Position = uViewProj * vec4(aPos, 0.0, 1.0);
    vColor = aColor;
}
)";
    static const char* fs = R"(#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() { FragColor = vColor; }
)";
    unsigned v = compileShader(GL_VERTEX_SHADER, vs);
    unsigned f = compileShader(GL_FRAGMENT_SHADER, fs);
    unsigned p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    int ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Overlay program error: %s\n", log);
    }
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

} // namespace

OverlayRenderer::OverlayRenderer() {
    program_ = linkProgram();
    uViewProj_ = glGetUniformLocation(program_, "uViewProj");
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, kStrideBytes, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, kStrideBytes,
                          (void*)(2 * sizeof(float)));
    glBindVertexArray(0);
}

OverlayRenderer::~OverlayRenderer() {
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (program_) glDeleteProgram(program_);
}

void OverlayRenderer::begin(const float* viewProj) {
    for (int i = 0; i < 16; ++i) viewProj_[i] = viewProj[i];
    verts_.clear();
    count_ = 0;
}

void OverlayRenderer::push(float x, float y, float r, float g, float b, float a) {
    verts_.push_back(x);
    verts_.push_back(y);
    verts_.push_back(r);
    verts_.push_back(g);
    verts_.push_back(b);
    verts_.push_back(a);
}

void OverlayRenderer::addLine(float x0, float y0, float x1, float y1, float width,
                              float r, float g, float b, float a) {
    const float dx = x1 - x0, dy = y1 - y0;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-9f) return;
    const float hw = width * 0.5f;
    const float nx = -dy / len * hw, ny = dx / len * hw;
    const float px[4] = {x0 + nx, x1 + nx, x1 - nx, x0 - nx};
    const float py[4] = {y0 + ny, y1 + ny, y1 - ny, y0 - ny};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; ++i) {
        const int k = idx[i];
        push(px[k], py[k], r, g, b, a);
    }
}

void OverlayRenderer::addRect(float x0, float y0, float x1, float y1, float width,
                              float r, float g, float b, float a) {
    addLine(x0, y0, x1, y0, width, r, g, b, a);
    addLine(x1, y0, x1, y1, width, r, g, b, a);
    addLine(x1, y1, x0, y1, width, r, g, b, a);
    addLine(x0, y1, x0, y0, width, r, g, b, a);
}

void OverlayRenderer::addRectFilled(float x0, float y0, float x1, float y1,
                                    float r, float g, float b, float a) {
    const float px[4] = {x0, x1, x1, x0};
    const float py[4] = {y0, y0, y1, y1};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; ++i) {
        const int k = idx[i];
        push(px[k], py[k], r, g, b, a);
    }
}

void OverlayRenderer::addCircleFilled(float cx, float cy, float radius,
                                      float r, float g, float b, float a,
                                      int segments) {
    if (segments < 3) segments = 3;
    for (int i = 0; i < segments; ++i) {
        const float a0 = 6.2831853f * (float)i / (float)segments;
        const float a1 = 6.2831853f * (float)(i + 1) / (float)segments;
        push(cx, cy, r, g, b, a);
        push(cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, r, g, b, a);
        push(cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, r, g, b, a);
    }
}

void OverlayRenderer::addCircle(float cx, float cy, float radius, float width,
                                float r, float g, float b, float a, int segments) {
    if (segments < 3) segments = 3;
    const float hw = width * 0.5f;
    const float ro = radius + hw;
    const float ri = radius - hw;
    for (int i = 0; i < segments; ++i) {
        const float a0 = 6.2831853f * (float)i / (float)segments;
        const float a1 = 6.2831853f * (float)(i + 1) / (float)segments;
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);
        const float x0 = cx + c0 * ro, y0 = cy + s0 * ro;
        const float x1 = cx + c1 * ro, y1 = cy + s1 * ro;
        const float x2 = cx + c1 * ri, y2 = cy + s1 * ri;
        const float x3 = cx + c0 * ri, y3 = cy + s0 * ri;
        push(x0, y0, r, g, b, a);
        push(x1, y1, r, g, b, a);
        push(x2, y2, r, g, b, a);
        push(x0, y0, r, g, b, a);
        push(x2, y2, r, g, b, a);
        push(x3, y3, r, g, b, a);
    }
}

void OverlayRenderer::flush() {
    count_ = (int)(verts_.size() / kStride);
    if (count_ == 0) return;
    glUseProgram(program_);
    glUniformMatrix4fv(uViewProj_, 1, GL_FALSE, viewProj_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, (long)verts_.size() * (long)sizeof(float),
                 verts_.data(), GL_DYNAMIC_DRAW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLES, 0, count_);
    glBindVertexArray(0);
}

} // namespace sr
