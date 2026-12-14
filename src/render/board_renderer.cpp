#include "render/board_renderer.hpp"

#include <glad/gl.h>

#include <algorithm>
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
    if (vCircle > 1.5) {
        float d = dot(vLocal, vLocal);
        if (d > 1.0 || d < 0.16) discard;
        FragColor = vec4(vColor, uAlpha);
    } else if (vCircle > 0.5) {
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
    for (int i = 0; i < kMaxLayers; ++i) setupVAO(vaoLayer_[i], vboLayer_[i]);
    setupVAO(vaoPads_, vboPads_);
    setupVAO(vaoVias_, vboVias_);
}

BoardRenderer::~BoardRenderer() {
    destroyBuffers();
    if (program_) glDeleteProgram(program_);
}

void BoardRenderer::destroyBuffers() {
    for (int i = 0; i < kMaxLayers; ++i) {
        if (vboLayer_[i]) glDeleteBuffers(1, &vboLayer_[i]);
        if (vaoLayer_[i]) glDeleteVertexArrays(1, &vaoLayer_[i]);
        vboLayer_[i] = vaoLayer_[i] = 0;
    }
    if (vboPads_) glDeleteBuffers(1, &vboPads_);
    if (vaoPads_) glDeleteVertexArrays(1, &vaoPads_);
    if (vboVias_) glDeleteBuffers(1, &vboVias_);
    if (vaoVias_) glDeleteVertexArrays(1, &vaoVias_);
    vaoPads_ = vboPads_ = vaoVias_ = vboVias_ = 0;
}

void BoardRenderer::setBoard(const Board& b) {
    board_ = b;
    hasBoard_ = true;
    dirty_ = true;
}

void BoardRenderer::setSkin(BoardSkin skin) {
    if (skin == skin_) return;
    skin_ = skin;
    dirty_ = true;
}

void BoardRenderer::setDarkTheme(bool dark) {
    if (dark == darkTheme_) return;
    darkTheme_ = dark;
    dirty_ = true;
}

void BoardRenderer::setLayerColorOverride(int layer, bool enabled,
                                          const float rgb[3]) {
    if (layer < 0 || layer >= kMaxLayers) return;
    bool changed = (layerColorOn_[layer] != enabled);
    if (enabled && rgb) {
        for (int i = 0; i < 3; ++i) {
            const float v = (rgb[i] < 0.0f) ? 0.0f : (rgb[i] > 1.0f ? 1.0f : rgb[i]);
            if (std::fabs(v - layerColor_[layer][i]) > 1e-4f) changed = true;
            layerColor_[layer][i] = v;
        }
    }
    layerColorOn_[layer] = enabled;
    if (changed) dirty_ = true;
}

void BoardRenderer::setTrackWidth(float w) {
    w = (w < 0.05f) ? 0.05f : (w > 0.80f ? 0.80f : w);
    if (std::fabs(w - trackWidth_) < 1e-4f) return;
    trackWidth_ = w;
    dirty_ = true;
}

void BoardRenderer::buildBuffers() {
    const int W = board_.w, H = board_.h, L = board_.layers;
    const BoardPalette pal = boardPalette(skin_, darkTheme_);
    const bool pcb = (skin_ == BoardSkin::Pcb);
    std::vector<float> layerOut[kMaxLayers], layerCol[kMaxLayers];
    std::vector<float> vPads, vVias;

    if (W > 0 && H > 0 && L > 0) {
        auto id = [&](int x, int y, int l) { return l * W * H + y * W + x; };
        std::vector<int> occ((size_t)W * H * L, -1);
        for (int n = 0; n < (int)board_.nets.size(); ++n)
            for (const auto& c : board_.nets[n].route) occ[id(c.x, c.y, c.l)] = n;

        std::set<std::pair<int,int>> padSet;
        for (const auto& net : board_.nets) {
            for (const auto& p : net.pins) {
                const float cx = p.x + 0.5f, cy = p.y + 0.5f;
                if (pcb)
                    addQuad(vPads, cx, cy, 0.44f, 0.44f,
                            pal.hole[0], pal.hole[1], pal.hole[2], 1.0f);
                addQuad(vPads, cx, cy, 0.36f, 0.36f,
                        pal.pad[0], pal.pad[1], pal.pad[2], 2.0f);
                padSet.insert({p.x, p.y});
            }
        }

        const float tw = trackWidth_;
        const float th = tw * 0.5f;
        const float ow = std::max(0.030f, tw * 0.22f);
        const float oth = th + ow * 0.5f;
        auto emit = [&](int x, int y, int l, int n) {
            if (l < 0 || l >= kMaxLayers) return;
            float col[3];
            layerCopperColor(pal, l, L, col);
            if (layerColorOn_[l])
                for (int i = 0; i < 3; ++i) col[i] = layerColor_[l][i];
            if (n >= 0 && n < (int)board_.nets.size() && board_.nets[n].hasColor)
                for (int i = 0; i < 3; ++i) col[i] = board_.nets[n].color[i];
            std::vector<float>& out = layerOut[l];
            std::vector<float>& fill = layerCol[l];
            const float cx = x + 0.5f, cy = y + 0.5f;
            addQuad(out, cx, cy, oth, oth,
                    pal.trackOutline[0], pal.trackOutline[1], pal.trackOutline[2], 1.0f);
            addQuad(fill, cx, cy, th, th, col[0], col[1], col[2], 1.0f);
            if (x + 1 < W && occ[id(x + 1, y, l)] == n) {
                addSegment(out, cx, cy, x + 1.5f, cy, tw + ow,
                           pal.trackOutline[0], pal.trackOutline[1], pal.trackOutline[2]);
                addSegment(fill, cx, cy, x + 1.5f, cy, tw, col[0], col[1], col[2]);
            }
            if (y + 1 < H && occ[id(x, y + 1, l)] == n) {
                addSegment(out, cx, cy, cx, y + 1.5f, tw + ow,
                           pal.trackOutline[0], pal.trackOutline[1], pal.trackOutline[2]);
                addSegment(fill, cx, cy, cx, y + 1.5f, tw, col[0], col[1], col[2]);
            }
        };

        for (int n = 0; n < (int)board_.nets.size(); ++n)
            for (const auto& c : board_.nets[n].route) emit(c.x, c.y, c.l, n);

        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                if (padSet.count({x, y})) continue;
                for (int l = 0; l + 1 < L; ++l) {
                    int a = occ[id(x, y, l)], b2 = occ[id(x, y, l + 1)];
                    if (a >= 0 && a == b2) {
                        addQuad(vVias, x + 0.5f, y + 0.5f, 0.27f, 0.27f,
                                pal.hole[0], pal.hole[1], pal.hole[2], 1.0f);
                        addQuad(vVias, x + 0.5f, y + 0.5f, 0.21f, 0.21f,
                                pal.via[0], pal.via[1], pal.via[2], 2.0f);
                        break;
                    }
                }
            }
        }
    }

    for (int i = 0; i < kMaxLayers; ++i) {
        std::vector<float> v = std::move(layerOut[i]);
        v.insert(v.end(), layerCol[i].begin(), layerCol[i].end());
        uploadVBO(vboLayer_[i], v, countLayer_[i]);
    }
    uploadVBO(vboPads_, vPads, countPads_);
    uploadVBO(vboVias_, vVias, countVias_);

    dirty_ = false;
    ++rebuildCount_;
}

void BoardRenderer::render(const float* viewProj, const bool* visible,
                           const float* alpha, int layers) {
    if (!hasBoard_) return;
    if (dirty_) buildBuffers();

    glUseProgram(program_);
    glUniformMatrix4fv(uViewProj_, 1, GL_FALSE, viewProj);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const int n = std::min(layers, kMaxLayers);
    for (int l = n - 1; l >= 0; --l) {
        if (!visible[l] || countLayer_[l] == 0) continue;
        glUniform1f(uAlpha_, alpha[l]);
        glBindVertexArray(vaoLayer_[l]);
        glDrawArrays(GL_TRIANGLES, 0, countLayer_[l]);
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

void BoardRenderer::render(const float* viewProj, bool showTop, bool showBottom,
                           float topAlpha, float bottomAlpha) {
    bool visible[kMaxLayers] = {showTop, showBottom, false, false};
    float alpha[kMaxLayers] = {topAlpha, bottomAlpha, 1.0f, 1.0f};
    render(viewProj, visible, alpha, 2);
}
} // namespace sr
