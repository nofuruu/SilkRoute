#include "render/board_renderer.hpp"

#include <glad/gl.h>

#include <cmath>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

namespace sr {
namespace {

// Layout vertex: pos(2), color(3), local(2), circle(1) = 8 float.
constexpr int kStride = 8;
constexpr int kStrideBytes = kStride * (int)sizeof(float);

void pushVertex(std::vector<float>& d, float x, float y, float r, float g, float b,
                float u, float v, float circle) {
    d.push_back(x); d.push_back(y);
    d.push_back(r); d.push_back(g); d.push_back(b);
    d.push_back(u); d.push_back(v);
    d.push_back(circle);
}

// Quad berpusat (cx,cy) dengan setengah-lebar hx/hy. circle>0 => SDF lingkaran.
void addQuad(std::vector<float>& d, float cx, float cy, float hx, float hy,
             float r, float g, float b, float circle) {
    const float lx[4] = {-1, 1, 1, -1};
    const float ly[4] = {-1, -1, 1, 1};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; ++i) {
        int k = idx[i];
        pushVertex(d, cx + lx[k] * hx, cy + ly[k] * hy, r, g, b, lx[k], ly[k], circle);
    }
}

// Segmen (x0,y0)-(x1,y1) dengan lebar width, sebagai quad.
void addSegment(std::vector<float>& d, float x0, float y0, float x1, float y1,
                float width, float r, float g, float b) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-6f) return;
    float hw = width * 0.5f;
    float nx = -dy / len * hw, ny = dx / len * hw;
    const float px[4] = {x0 + nx, x1 + nx, x1 - nx, x0 - nx};
    const float py[4] = {y0 + ny, y1 + ny, y1 - ny, y0 - ny};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; ++i) {
        int k = idx[i];
        pushVertex(d, px[k], py[k], r, g, b, 0, 0, 0);
    }
}

unsigned compileShader(unsigned type, const char* src) {
    unsigned s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    int ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compile error: %s\n", log);
    }
    return s;
}

unsigned linkProgram() {
    static const char* vs = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec3 aColor;
layout(location=2) in vec2 aLocal;
layout(location=3) in float aCircle;
uniform mat4 uViewProj;
out vec3 vColor;
out vec2 vLocal;
out float vCircle;
void main() {
    gl_Position = uViewProj * vec4(aPos, 0.0, 1.0);
    vColor = aColor;
    vLocal = aLocal;
    vCircle = aCircle;
}
)";
    static const char* fs = R"(#version 330 core
in vec3 vColor;
in vec2 vLocal;
in float vCircle;
uniform float uAlpha;
out vec4 FragColor;
void main() {
    if (vCircle > 0.5) {
        float d = dot(vLocal, vLocal);
        if (d > 1.0) discard;
        float edge = 1.0 - smoothstep(0.85, 1.0, d);
        FragColor = vec4(vColor, edge * uAlpha);
    } else {
        FragColor = vec4(vColor, uAlpha);
    }
}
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
        std::fprintf(stderr, "Program link error: %s\n", log);
    }
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

void setupVAO(unsigned& vao, unsigned& vbo) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, kStrideBytes, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, kStrideBytes, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, kStrideBytes, (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, kStrideBytes, (void*)(7 * sizeof(float)));
    glBindVertexArray(0);
}

void uploadVBO(unsigned vbo, const std::vector<float>& data, int& countOut) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (long)data.size() * (long)sizeof(float),
                 data.empty() ? nullptr : data.data(), GL_DYNAMIC_DRAW);
    countOut = (int)(data.size() / kStride);
}

} // namespace

BoardRenderer::BoardRenderer() {
    program_ = linkProgram();
    uViewProj_ = glGetUniformLocation(program_, "uViewProj");
    uAlpha_ = glGetUniformLocation(program_, "uAlpha");
    setupVAO(vaoTop_, vboTop_);
    setupVAO(vaoBot_, vboBot_);
    setupVAO(vaoPads_, vboPads_);
    setupVAO(vaoVias_, vboVias_);
}

BoardRenderer::~BoardRenderer() {
    destroyBuffers();
    if (program_) glDeleteProgram(program_);
}

void BoardRenderer::destroyBuffers() {
    unsigned vaos[4] = {vaoTop_, vaoBot_, vaoPads_, vaoVias_};
    unsigned vbos[4] = {vboTop_, vboBot_, vboPads_, vboVias_};
    for (int i = 0; i < 4; ++i) {
        if (vbos[i]) glDeleteBuffers(1, &vbos[i]);
        if (vaos[i]) glDeleteVertexArrays(1, &vaos[i]);
    }
    vaoTop_ = vboTop_ = vaoBot_ = vboBot_ = 0;
    vaoPads_ = vboPads_ = vaoVias_ = vboVias_ = 0;
}

void BoardRenderer::setBoard(const Board& b) {
    board_ = b;
    hasBoard_ = true;
    dirty_ = true;
}

void BoardRenderer::buildBuffers() {
    const int W = board_.w, H = board_.h, L = board_.layers;
    std::vector<float> vTop, vBot, vPads, vVias;

    if (W > 0 && H > 0 && L > 0) {
        auto id = [&](int x, int y, int l) { return l * W * H + y * W + x; };
        std::vector<int> occ((size_t)W * H * L, -1);
        for (int n = 0; n < (int)board_.nets.size(); ++n)
            for (const auto& c : board_.nets[n].route) occ[id(c.x, c.y, c.l)] = n;

        // Pad (through-hole, emas)
        std::set<std::pair<int,int>> padSet;
        for (const auto& net : board_.nets) {
            for (const auto& p : net.pins) {
                addQuad(vPads, p.x + 0.5f, p.y + 0.5f, 0.45f, 0.45f, 0.83f, 0.69f, 0.22f, 1.0f);
                padSet.insert({p.x, p.y});
            }
        }

        // Track per layer
        for (int n = 0; n < (int)board_.nets.size(); ++n) {
            for (const auto& c : board_.nets[n].route) {
                bool top = (c.l == 0);
                std::vector<float>& v = top ? vTop : vBot;
                float r = top ? 0.90f : 0.30f;
                float g = top ? 0.28f : 0.55f;
                float b = top ? 0.30f : 1.00f;
                float cx = c.x + 0.5f, cy = c.y + 0.5f;
                addQuad(v, cx, cy, 0.25f, 0.25f, r, g, b, 0.0f);
                if (c.x + 1 < W && occ[id(c.x + 1, c.y, c.l)] == n)
                    addSegment(v, cx, cy, c.x + 1.5f, cy, 0.5f, r, g, b);
                if (c.y + 1 < H && occ[id(c.x, c.y + 1, c.l)] == n)
                    addSegment(v, cx, cy, cx, c.y + 1.5f, 0.5f, r, g, b);
            }
        }

        // Via: sel yang dipakai net sama pada dua layer berturut, bukan pad (kuning)
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                if (padSet.count({x, y})) continue;
                for (int l = 0; l + 1 < L; ++l) {
                    int a = occ[id(x, y, l)], b2 = occ[id(x, y, l + 1)];
                    if (a >= 0 && a == b2) {
                        addQuad(vVias, x + 0.5f, y + 0.5f, 0.3f, 0.3f, 0.96f, 0.85f, 0.04f, 1.0f);
                        break;
                    }
                }
            }
        }
    }

    uploadVBO(vboTop_, vTop, countTop_);
    uploadVBO(vboBot_, vBot, countBot_);
    uploadVBO(vboPads_, vPads, countPads_);
    uploadVBO(vboVias_, vVias, countVias_);

    dirty_ = false;
    ++rebuildCount_;
}

void BoardRenderer::render(const float* viewProj, bool showTop, bool showBottom,
                           float topAlpha, float bottomAlpha) {
    if (!hasBoard_) return;
    if (dirty_) buildBuffers();

    glUseProgram(program_);
    glUniformMatrix4fv(uViewProj_, 1, GL_FALSE, viewProj);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (showBottom && countBot_ > 0) {
        glUniform1f(uAlpha_, bottomAlpha);
        glBindVertexArray(vaoBot_);
        glDrawArrays(GL_TRIANGLES, 0, countBot_);
    }
    if (showTop && countTop_ > 0) {
        glUniform1f(uAlpha_, topAlpha);
        glBindVertexArray(vaoTop_);
        glDrawArrays(GL_TRIANGLES, 0, countTop_);
    }
    glUniform1f(uAlpha_, 1.0f);
    if (countPads_ > 0) {
        glBindVertexArray(vaoPads_);
        glDrawArrays(GL_TRIANGLES, 0, countPads_);
    }
    if (countVias_ > 0) {
        glBindVertexArray(vaoVias_);
        glDrawArrays(GL_TRIANGLES, 0, countVias_);
    }
    glBindVertexArray(0);
}

} // namespace sr
