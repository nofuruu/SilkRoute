#include "core/generator.hpp"

#include <random>
#include <set>

namespace sr {

Board makeRandomBoard(int w, int h, int nNets, unsigned seed, int layers) {
    Board b;
    b.w = w;
    b.h = h;
    b.layers = layers > 0 ? layers : 2;
    std::mt19937 rng(seed);
    std::set<std::pair<int,int>> used;
    auto pick = [&]() {
        for (;;) {
            int x = 1 + (int)(rng() % (w - 2)), y = 1 + (int)(rng() % (h - 2));
            bool near = false;
            for (int ax = -1; ax <= 1 && !near; ++ax)
                for (int ay = -1; ay <= 1; ++ay)
                    if (used.count({x + ax, y + ay})) { near = true; break; }
            if (!near) { used.insert({x, y}); return Pin{x, y}; }
        }
    };
    for (int i = 0; i < nNets; ++i) {
        Net n; n.name = "N" + std::to_string(i);
        int pins = (rng() % 4 == 0) ? 3 : 2;
        for (int k = 0; k < pins; ++k) n.pins.push_back(pick());
        b.nets.push_back(std::move(n));
    }
    return b;
}

} // namespace sr
