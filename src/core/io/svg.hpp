#pragma once
// Export board ke SVG (dipakai CLI dan GUI). Header-only agar ringan.
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/board.hpp"

namespace sr {

inline void writeSvg(const Board& b, const std::string& path) {
    const int S = 12;
    std::vector<int> occ((size_t)b.layers * b.w * b.h, -1);
    auto id = [&](int x, int y, int l) { return (l * b.h + y) * b.w + x; };
    for (size_t n = 0; n < b.nets.size(); ++n)
        for (const auto& c : b.nets[n].route) occ[id(c.x, c.y, c.l)] = (int)n;

    std::ofstream f(path);
    f << "<svg xmlns='http://www.w3.org/2000/svg' width='" << b.w * S << "' height='"
      << b.h * S << "' viewBox='0 0 " << b.w * S << ' ' << b.h * S << "'>\n"
      << "<rect width='100%' height='100%' fill='#0b3d2e'/>\n";
    const char* col[2] = {"#e5484d", "#4c8dff"};
    for (int l = b.layers - 1; l >= 0; --l) {
        f << "<g stroke='" << col[l % 2] << "' stroke-width='" << S * 0.4
          << "' stroke-linecap='round' opacity='0.85'>\n";
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x) {
                int o = occ[id(x, y, l)];
                if (o < 0) continue;
                if (x + 1 < b.w && occ[id(x + 1, y, l)] == o)
                    f << "<line x1='" << x * S + S / 2 << "' y1='" << y * S + S / 2
                      << "' x2='" << (x + 1) * S + S / 2 << "' y2='" << y * S + S / 2 << "'/>\n";
                if (y + 1 < b.h && occ[id(x, y + 1, l)] == o)
                    f << "<line x1='" << x * S + S / 2 << "' y1='" << y * S + S / 2
                      << "' x2='" << x * S + S / 2 << "' y2='" << (y + 1) * S + S / 2 << "'/>\n";
            }
        f << "</g>\n";
    }
    // via: sel yang dipakai net sama di dua layer, bukan pad
    std::set<std::pair<int,int>> pads;
    for (const auto& n : b.nets) for (const auto& p : n.pins) pads.insert({p.x, p.y});
    for (int y = 0; y < b.h; ++y)
        for (int x = 0; x < b.w; ++x)
            if (!pads.count({x, y}) && b.layers > 1 && occ[id(x, y, 0)] >= 0 &&
                occ[id(x, y, 0)] == occ[id(x, y, 1)])
                f << "<circle cx='" << x * S + S / 2 << "' cy='" << y * S + S / 2
                  << "' r='" << S * 0.3 << "' fill='#f5d90a' stroke='#222'/>\n";
    for (const auto& n : b.nets)
        for (const auto& p : n.pins)
            f << "<circle cx='" << p.x * S + S / 2 << "' cy='" << p.y * S + S / 2
              << "' r='" << S * 0.42 << "' fill='#d4af37' stroke='#222'/>\n";
    f << "</svg>\n";
}

} // namespace sr
