// Demo headless: generate board acak -> route -> verifikasi -> export SVG.
// Pemakaian: silkroute_cli [width height nets seed out.svg]
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
#include <set>
#include <string>

#include "core/board.hpp"
#include "router/router.hpp"

using namespace sr;

static Board makeRandomBoard(int w, int h, int nNets, unsigned seed) {
    Board b; b.w = w; b.h = h; b.layers = 2;
    std::mt19937 rng(seed);
    std::set<std::pair<int,int>> used;
    auto pick = [&]() {
        for (;;) {
            int x = 1 + (int)(rng() % (w - 2)), y = 1 + (int)(rng() % (h - 2));
            // jaga jarak antar pad agar masih ada ruang lewat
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

static void writeSvg(const Board& b, const std::string& path) {
    const int S = 12;
    std::vector<int> occ(b.layers * b.w * b.h, -1);
    auto id = [&](int x, int y, int l) { return (l * b.h + y) * b.w + x; };
    for (size_t n = 0; n < b.nets.size(); ++n)
        for (auto& c : b.nets[n].route) occ[id(c.x, c.y, c.l)] = (int)n;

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
    for (auto& n : b.nets) for (auto& p : n.pins) pads.insert({p.x, p.y});
    for (int y = 0; y < b.h; ++y)
        for (int x = 0; x < b.w; ++x)
            if (!pads.count({x, y}) && occ[id(x, y, 0)] >= 0 && occ[id(x, y, 0)] == occ[id(x, y, 1)])
                f << "<circle cx='" << x * S + S / 2 << "' cy='" << y * S + S / 2
                  << "' r='" << S * 0.3 << "' fill='#f5d90a' stroke='#222'/>\n";
    for (auto& n : b.nets)
        for (auto& p : n.pins)
            f << "<circle cx='" << p.x * S + S / 2 << "' cy='" << p.y * S + S / 2
              << "' r='" << S * 0.42 << "' fill='#d4af37' stroke='#222'/>\n";
    f << "</svg>\n";
}

// Verifikasi independen: tidak boleh ada sel dipakai >1 net, dan tiap net harus terhubung.
static bool verify(const Board& b) {
    std::vector<int> occ(b.layers * b.w * b.h, -1);
    auto id = [&](int x, int y, int l) { return (l * b.h + y) * b.w + x; };
    for (size_t n = 0; n < b.nets.size(); ++n)
        for (auto& c : b.nets[n].route) {
            int& o = occ[id(c.x, c.y, c.l)];
            if (o >= 0 && o != (int)n) { std::printf("TABRAKAN di (%d,%d,L%d)\n", c.x, c.y, c.l); return false; }
            o = (int)n;
        }
    for (auto& net : b.nets) {
        std::set<int> cells;
        for (auto& c : net.route) cells.insert(id(c.x, c.y, c.l));
        if (cells.empty()) return false;
        std::set<int> vis; std::vector<int> st{*cells.begin()};
        vis.insert(st[0]);
        while (!st.empty()) {
            int c = st.back(); st.pop_back();
            int pl = b.w * b.h, l = c / pl, y = (c / b.w) % b.h, x = c % b.w;
            int nb[6][3] = {{x+1,y,l},{x-1,y,l},{x,y+1,l},{x,y-1,l},{x,y,l+1},{x,y,l-1}};
            for (auto& q : nb) {
                if (q[0]<0||q[1]<0||q[2]<0||q[0]>=b.w||q[1]>=b.h||q[2]>=b.layers) continue;
                int nc = id(q[0], q[1], q[2]);
                if (cells.count(nc) && !vis.count(nc)) { vis.insert(nc); st.push_back(nc); }
            }
        }
        if (vis.size() != cells.size()) { std::printf("Net %s tidak terhubung\n", net.name.c_str()); return false; }
        for (auto& p : net.pins)
            if (!cells.count(id(p.x, p.y, 0))) { std::printf("Pin net %s tidak terjangkau\n", net.name.c_str()); return false; }
    }
    return true;
}

int main(int argc, char** argv) {
    int w = 60, h = 40, nets = 40; unsigned seed = 1;
    std::string out = "board.svg";
    if (argc >= 4) { w = std::atoi(argv[1]); h = std::atoi(argv[2]); nets = std::atoi(argv[3]); }
    if (argc >= 5) seed = (unsigned)std::atoi(argv[4]);
    if (argc >= 6) out = argv[5];

    Board b = makeRandomBoard(w, h, nets, seed);
    Router r;
    RouteStats s = r.route(b);
    bool valid = verify(b);

    std::printf("board %dx%d, %d net | iterasi %d | routed %d/%d | overuse %d | via %d | panjang %d | %.1f ms\n",
                w, h, s.totalNets, s.iterations, s.routedNets, s.totalNets, s.overused, s.vias, s.length, s.ms);
    std::printf("verifikasi independen: %s\n", valid ? "LULUS (0 tabrakan, semua net terhubung)" : "GAGAL");
    writeSvg(b, out);
    std::printf("SVG: %s\n", out.c_str());
    return valid && s.ok ? 0 : 1;
}
