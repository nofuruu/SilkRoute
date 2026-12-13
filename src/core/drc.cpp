#include "core/drc.hpp"

#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace sr {
namespace {

long long pairKey(int a, int b, int l) {
    if (a > b) std::swap(a, b);
    return ((long long)a << 40) ^ ((long long)b << 8) ^ (long long)(l + 1);
}

} // namespace

DrcResult runDrc(const Board& b) {
    DrcResult r;
    r.trackWidth = std::clamp(b.rules.trackWidth, 1, 8);
    r.clearance = std::clamp(b.rules.clearance, 0, 16);
    const int W = b.w, H = b.h, L = b.layers;
    if (W <= 0 || H <= 0 || L <= 0) {
        r.message = "OK (empty board)";
        return r;
    }
    const size_t N = (size_t)W * H * L;
    std::vector<int> owner(N, -1);
    std::vector<unsigned char> pad(N, 0);
    auto id = [&](int x, int y, int l) { return (size_t)((l * H + y) * W + x); };
    auto addCollision = [&](int a, int c, int x, int y, int l) {
        ++r.violationCount;
        if (r.violations.size() < 64) {
            DrcViolation v;
            v.netA = a;
            v.netB = c;
            v.x = x;
            v.y = y;
            v.l = l;
            v.reason = "overlap";
            r.violations.push_back(v);
        }
    };

    for (size_t n = 0; n < b.nets.size(); ++n) {
        const int ni = (int)n;
        for (const Pin& p : b.nets[n].pins) {
            if (p.x < 0 || p.y < 0 || p.x >= W || p.y >= H) continue;
            for (int l = 0; l < L; ++l) {
                const size_t c = id(p.x, p.y, l);
                if (owner[c] >= 0 && owner[c] != ni) addCollision(owner[c], ni, p.x, p.y, l);
                owner[c] = ni;
                pad[c] = 1;
            }
        }
        for (const GridPt& c : b.nets[n].route) {
            if (c.x < 0 || c.y < 0 || c.x >= W || c.y >= H || c.l < 0 || c.l >= L) continue;
            const size_t k = id(c.x, c.y, c.l);
            if (owner[k] >= 0 && owner[k] != ni) addCollision(owner[k], ni, c.x, c.y, c.l);
            owner[k] = ni;
            ++r.checkedCells;
        }
    }

    const int radius = r.trackWidth + r.clearance;
    if (radius > 1) {
        std::set<long long> reported;
        for (int l = 0; l < L; ++l) {
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    const int a = owner[id(x, y, l)];
                    if (a < 0) continue;
                    for (int dy = -radius + 1; dy <= radius - 1; ++dy) {
                        const int ny = y + dy;
                        if (ny < 0 || ny >= H) continue;
                        for (int dx = -radius + 1; dx <= radius - 1; ++dx) {
                            if (dx == 0 && dy == 0) continue;
                            const int nx = x + dx;
                            if (nx < 0 || nx >= W) continue;
                            const size_t k = id(nx, ny, l);
                            const int c = owner[k];
                            if (c < 0 || c == a) continue;
                            if (pad[id(x, y, l)] && pad[k]) continue;
                            const long long key = pairKey(a, c, l);
                            if (!reported.insert(key).second) continue;
                            ++r.violationCount;
                            if (r.violations.size() < 64) {
                                DrcViolation v;
                                v.netA = a;
                                v.netB = c;
                                v.x = x;
                                v.y = y;
                                v.l = l;
                                v.reason = "clearance";
                                r.violations.push_back(v);
                            }
                        }
                    }
                }
            }
        }
    }

    r.ok = (r.violationCount == 0);
    if (r.ok) {
        r.message = "OK · " + std::to_string(r.checkedCells) + " cells";
    } else {
        r.message = std::to_string(r.violationCount) + " violation(s) · clearance " +
                    std::to_string(r.clearance) + " · width " +
                    std::to_string(r.trackWidth);
    }
    return r;
}

} // namespace sr
