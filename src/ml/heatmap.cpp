#include "ml/heatmap.hpp"

#include <algorithm>
#include <cstddef>

namespace sr {
namespace {

inline int binX(int x, int w, int gw) {
    int bx = (int)((long long)x * gw / w);
    if (bx < 0) bx = 0;
    if (bx >= gw) bx = gw - 1;
    return bx;
}

inline int binY(int y, int h, int gh) {
    int by = (int)((long long)y * gh / h);
    if (by < 0) by = 0;
    if (by >= gh) by = gh - 1;
    return by;
}

// Jumlah sel halus yang jatuh ke tiap bin (untuk normalisasi rata-rata).
std::vector<int> binCounts(int w, int h, int gw, int gh) {
    std::vector<int> counts((size_t)gw * gh, 0);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            ++counts[(size_t)binY(y, h, gh) * gw + binX(x, w, gw)];
    return counts;
}

} // namespace

std::vector<float> pinDensityHeatmap(const Board& b, int gw, int gh) {
    std::vector<float> out((size_t)gw * gh, 0.f);
    if (gw <= 0 || gh <= 0 || b.w <= 0 || b.h <= 0) return out;
    std::vector<int> counts = binCounts(b.w, b.h, gw, gh);
    for (const Net& n : b.nets)
        for (const Pin& p : n.pins)
            ++out[(size_t)binY(p.y, b.h, gh) * gw + binX(p.x, b.w, gw)];
    for (size_t i = 0; i < out.size(); ++i)
        if (counts[i] > 0) out[i] = out[i] / (float)counts[i];
    return out;
}

std::vector<float> netBboxHeatmap(const Board& b, int gw, int gh) {
    std::vector<float> out((size_t)gw * gh, 0.f);
    if (gw <= 0 || gh <= 0 || b.w <= 0 || b.h <= 0) return out;
    const float invNets = b.nets.empty() ? 0.f : 1.f / (float)b.nets.size();
    for (const Net& n : b.nets) {
        if (n.pins.empty()) continue;
        int minx = n.pins[0].x, maxx = n.pins[0].x;
        int miny = n.pins[0].y, maxy = n.pins[0].y;
        for (const Pin& p : n.pins) {
            minx = std::min(minx, p.x);
            maxx = std::max(maxx, p.x);
            miny = std::min(miny, p.y);
            maxy = std::max(maxy, p.y);
        }
        const int bx0 = binX(minx, b.w, gw), bx1 = binX(maxx, b.w, gw);
        const int by0 = binY(miny, b.h, gh), by1 = binY(maxy, b.h, gh);
        for (int by = by0; by <= by1; ++by)
            for (int bx = bx0; bx <= bx1; ++bx)
                out[(size_t)by * gw + bx] += invNets;
    }
    return out;
}

std::vector<float> overuseHeatmap(const Board& b, const std::vector<int>& usage,
                                  int gw, int gh) {
    std::vector<float> out((size_t)gw * gh, 0.f);
    if (gw <= 0 || gh <= 0 || b.w <= 0 || b.h <= 0) return out;
    const int layers = b.layers > 0 ? b.layers : 1;
    if (usage.size() != (size_t)b.w * b.h * layers) return out;
    std::vector<int> counts = binCounts(b.w, b.h, gw, gh);
    for (int l = 0; l < layers; ++l)
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x) {
                const int over = usage[(size_t)l * b.w * b.h + (size_t)y * b.w + x];
                if (over > 1)
                    out[(size_t)binY(y, b.h, gh) * gw + binX(x, b.w, gw)] +=
                        (float)(over - 1);
            }
    for (size_t i = 0; i < out.size(); ++i)
        if (counts[i] > 0) out[i] = std::min(1.f, out[i] / ((float)counts[i] * layers));
    return out;
}

std::vector<float> expandBias(const Board& b, const std::vector<float>& coarse,
                              int gw, int gh, float scale) {
    const int layers = b.layers > 0 ? b.layers : 1;
    std::vector<float> out((size_t)b.w * b.h * layers, 0.f);
    if (gw <= 0 || gh <= 0 || b.w <= 0 || b.h <= 0) return out;
    if (coarse.size() != (size_t)gw * gh) return out;
    for (int l = 0; l < layers; ++l)
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x) {
                const float v =
                    coarse[(size_t)binY(y, b.h, gh) * gw + binX(x, b.w, gw)] * scale;
                out[(size_t)l * b.w * b.h + (size_t)y * b.w + x] = v;
            }
    return out;
}

} // namespace sr
