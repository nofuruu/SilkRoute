// Demo headless: generate board acak -> route -> verifikasi -> export SVG.
// Pemakaian:
//   silkroute_cli [width height nets seed out.svg]      (posisional, lama)
//   silkroute_cli --w W --h H --nets N --seed S --svg P --json
//   Tambahan: --maxIter --viaCost --bendCost --histInc --presInit --presMult
//             --order <hpwl_desc|hpwl_asc|random> --mode <cepat|seimbang|optimal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>
#include <set>
#include <string>

#include "core/board.hpp"
#include "core/generator.hpp"
#include "core/verify.hpp"
#include "router/router.hpp"

using namespace sr;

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

static bool getFlag(int argc, char** argv, const char* name, std::string& out) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], name) == 0 && i + 1 < argc) {
            out = argv[i + 1];
            return true;
        }
    }
    return false;
}

static bool hasFlag(int argc, char** argv, const char* name) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], name) == 0) return true;
    }
    return false;
}

static NetOrder parseOrder(const std::string& v) {
    if (v == "hpwl_desc") return NetOrder::HpwlDesc;
    if (v == "hpwl_asc") return NetOrder::HpwlAsc;
    if (v == "random") return NetOrder::WeightedRandom;
    return NetOrder::HpwlDesc;
}

int main(int argc, char** argv) {
    // Default
    int w = 60, h = 40, nets = 40;
    unsigned seed = 1;
    std::string out = "board.svg";
    bool jsonMode = false;

    RouterParams p;

    // Flag parsing
    std::string s;
    // Preset mode dulu; flag parameter individual di bawah boleh menimpanya.
    if (getFlag(argc, argv, "--mode", s)) {
        Mode m = Mode::Seimbang;
        if (s == "cepat") m = Mode::Cepat;
        else if (s == "optimal") m = Mode::Optimal;
        p = presetFor(m);
    }
    if (getFlag(argc, argv, "--w", s)) w = std::atoi(s.c_str());
    if (getFlag(argc, argv, "--h", s)) h = std::atoi(s.c_str());
    if (getFlag(argc, argv, "--nets", s)) nets = std::atoi(s.c_str());
    if (getFlag(argc, argv, "--seed", s)) seed = (unsigned)std::atoi(s.c_str());
    if (getFlag(argc, argv, "--maxIter", s)) p.maxIter = std::atoi(s.c_str());
    if (getFlag(argc, argv, "--viaCost", s)) p.viaCost = (float)std::atof(s.c_str());
    if (getFlag(argc, argv, "--bendCost", s)) p.bendCost = (float)std::atof(s.c_str());
    if (getFlag(argc, argv, "--histInc", s)) p.histInc = (float)std::atof(s.c_str());
    if (getFlag(argc, argv, "--presInit", s)) p.presInit = (float)std::atof(s.c_str());
    if (getFlag(argc, argv, "--presMult", s)) p.presMult = (float)std::atof(s.c_str());
    if (getFlag(argc, argv, "--order", s)) p.order = parseOrder(s);
    if (getFlag(argc, argv, "--orderSeed", s)) p.orderSeed = (unsigned)std::atoi(s.c_str());
    if (getFlag(argc, argv, "--svg", s)) out = s;
    jsonMode = hasFlag(argc, argv, "--json");

    // Positional backward-compatible: W H NETS SEED out.svg
    int pos = 0;
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] != '-') {
            switch (pos) {
                case 0: w = std::atoi(argv[i]); break;
                case 1: h = std::atoi(argv[i]); break;
                case 2: nets = std::atoi(argv[i]); break;
                case 3: seed = (unsigned)std::atoi(argv[i]); break;
                case 4: out = argv[i]; break;
            }
            ++pos;
        }
    }

    Board b = makeRandomBoard(w, h, nets, seed);
    Router r(p);
    RouteStats s_ = r.route(b);
    auto vr = verify(b);
    bool valid = vr.ok;
    if (!vr.ok && !jsonMode) std::printf("verifikasi: %s\n", vr.message.c_str());

    if (jsonMode) {
        double completion = s_.totalNets > 0 ? (double)s_.routedNets / s_.totalNets * 100.0 : 0.0;
        std::printf("{\"ok\":%s,\"verify\":%s,\"completion\":%.2f,\"routed\":%d,\"total\":%d,"
                    "\"overused\":%d,\"vias\":%d,\"length\":%d,\"iterations\":%d,\"ms\":%.3f,"
                    "\"w\":%d,\"h\":%d,\"nets\":%d,\"seed\":%u,"
                    "\"maxIter\":%d,\"viaCost\":%.3f,\"bendCost\":%.3f,\"histInc\":%.3f,"
                    "\"presInit\":%.3f,\"presMult\":%.3f,\"order\":%d,\"orderSeed\":%u}\n",
                    valid ? "true" : "false", vr.ok ? "true" : "false",
                    completion, s_.routedNets, s_.totalNets, s_.overused, s_.vias,
                    s_.length, s_.iterations, s_.ms,
                    w, h, nets, seed,
                    p.maxIter, p.viaCost, p.bendCost, p.histInc,
                    p.presInit, p.presMult, (int)p.order, p.orderSeed);
    } else {
        std::printf("board %dx%d, %d net | iterasi %d | routed %d/%d | overuse %d | via %d | panjang %d | %.1f ms\n",
                    w, h, s_.totalNets, s_.iterations, s_.routedNets, s_.totalNets, s_.overused, s_.vias, s_.length, s_.ms);
        std::printf("verifikasi independen: %s\n", valid ? "LULUS (0 tabrakan, semua net terhubung)" : "GAGAL");
        writeSvg(b, out);
        std::printf("SVG: %s\n", out.c_str());
    }

    return valid && s_.ok ? 0 : 1;
}
