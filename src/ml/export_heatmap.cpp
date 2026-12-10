// Ekspor dataset heatmap kemacetan dari router (tahap3/task4).
// Tiap sampel: header "w h layers gw gh nets seed", lalu 3 baris float:
//   1) pinDensity  2) netBbox  3) overuse label
// Pemakaian: silkroute_export_heatmap [--count N] [--out DIR] [--gw G] [--gh G]
//                                    [--seed0 S] [--maxIter M]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

#include "core/board.hpp"
#include "core/generator.hpp"
#include "ml/heatmap.hpp"
#include "router/router.hpp"

using namespace sr;

namespace {

struct Size { int w, h; };
const Size kSizes[] = {{60, 40}, {70, 45}, {80, 60}, {50, 35}, {90, 60}, {60, 40}};

void writeFloats(std::ostream& os, const std::vector<float>& v) {
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) os << ' ';
        os << v[i];
    }
    os << '\n';
}

} // namespace

int main(int argc, char** argv) {
    int count = 120;
    std::string outDir = "ml_training/data/heatmaps";
    int gw = 32, gh = 32;
    unsigned seed0 = 2000;
    int maxIter = 12;

    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--count") == 0) count = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--out") == 0) outDir = argv[++i];
        else if (std::strcmp(argv[i], "--gw") == 0) gw = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--gh") == 0) gh = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--seed0") == 0) seed0 = (unsigned)std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--maxIter") == 0) maxIter = std::atoi(argv[++i]);
    }
    if (count <= 0 || gw <= 0 || gh <= 0 || maxIter <= 0) {
        std::fprintf(stderr, "argumen tidak valid\n");
        return 2;
    }

    std::error_code ec;
    std::filesystem::create_directories(outDir, ec);
    if (ec) {
        std::fprintf(stderr, "tidak bisa membuat folder %s: %s\n", outDir.c_str(),
                     ec.message().c_str());
        return 2;
    }

    std::ofstream manifest(outDir + "/manifest.txt");
    manifest << "file w h layers gw gh nets seed pinMin pinMax labelMax\n";

    const int nSizes = (int)(sizeof(kSizes) / sizeof(kSizes[0]));
    for (int i = 0; i < count; ++i) {
        const Size sz = kSizes[i % nSizes];
        const unsigned seed = seed0 + (unsigned)i;
        int nets = (sz.w * sz.h) / 60;
        if (nets < 20) nets = 20;

        Board b = makeRandomBoard(sz.w, sz.h, nets, seed);
        RouterParams p;
        p.maxIter = maxIter;
        Router r(p);
        RouteStats st = r.route(b);
        (void)st;

        const std::vector<float> pin = pinDensityHeatmap(b, gw, gh);
        const std::vector<float> bbox = netBboxHeatmap(b, gw, gh);
        const std::vector<float> label = overuseHeatmap(b, r.lastUsage(), gw, gh);

        char name[64];
        std::snprintf(name, sizeof(name), "sample_%04d.txt", i);
        const std::string path = outDir + "/" + name;
        std::ofstream f(path);
        if (!f) {
            std::fprintf(stderr, "gagal menulis %s\n", path.c_str());
            return 2;
        }
        f << std::setprecision(6);
        f << b.w << ' ' << b.h << ' ' << b.layers << ' ' << gw << ' ' << gh << ' '
          << (int)b.nets.size() << ' ' << seed << '\n';
        writeFloats(f, pin);
        writeFloats(f, bbox);
        writeFloats(f, label);

        float pinMin = 1e9f, pinMax = 0.f, labelMax = 0.f;
        for (float v : pin) { if (v < pinMin) pinMin = v; if (v > pinMax) pinMax = v; }
        for (float v : label) if (v > labelMax) labelMax = v;
        if (pinMin > 1e8f) pinMin = 0.f;
        manifest << name << ' ' << b.w << ' ' << b.h << ' ' << b.layers << ' ' << gw
                 << ' ' << gh << ' ' << (int)b.nets.size() << ' ' << seed << ' '
                 << pinMin << ' ' << pinMax << ' ' << labelMax << '\n';
    }

    std::printf("ekspor %d sampel ke %s (grid %dx%d)\n", count, outDir.c_str(), gw, gh);
    return 0;
}
