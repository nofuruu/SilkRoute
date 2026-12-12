// Demo headless: generate board acak -> route -> verifikasi -> export SVG.
// Pemakaian:
//   silkroute_cli [width height nets seed out.svg]      (posisional, lama)
//   silkroute_cli --w W --h H --nets N --seed S --svg P --json
//   Tambahan: --params <file.json> --layers --maxIter --viaCost --bendCost --histInc
//             --presInit --presMult --order <hpwl_desc|hpwl_asc|random>
//             --mode <cepat|seimbang|optimal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>
#include <set>
#include <string>

#include "core/board.hpp"
#include "core/features.hpp"
#include "core/generator.hpp"
#include "core/io/svg.hpp"
#include "core/verify.hpp"
#include "router/params.hpp"
#include "router/router.hpp"

using namespace sr;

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
    int w = 60, h = 40, nets = 40, layers = 2;
    unsigned seed = 1;
    std::string out = "board.svg";
    bool jsonMode = false;
    bool featuresMode = false;

    RouterParams p;

    // Flag parsing
    std::string s;
    // Parameter dari file dimuat dulu; flag eksplisit di bawah menimpanya.
    if (getFlag(argc, argv, "--params", s)) {
        std::string perr;
        p = loadParams(s, &perr);
        if (!perr.empty()) {
            std::fprintf(stderr, "error: gagal memuat params '%s': %s\n", s.c_str(), perr.c_str());
            return 2;
        }
    }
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
    if (getFlag(argc, argv, "--layers", s)) layers = std::atoi(s.c_str());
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
    featuresMode = hasFlag(argc, argv, "--features");

    // Positional backward-compatible: W H NETS SEED out.svg
    // Lewati nilai flag bernama agar tidak salah dibaca sebagai argumen posisional.
    auto takesValue = [](const char* a) {
        static const char* names[] = {
            "--mode", "--w", "--h", "--nets", "--layers", "--seed", "--maxIter", "--viaCost",
            "--bendCost", "--histInc", "--presInit", "--presMult", "--order",
            "--orderSeed", "--svg", "--params"};
        for (const char* n : names)
            if (std::strcmp(a, n) == 0) return true;
        return false;
    };
    int pos = 0;
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-') {
            if (takesValue(argv[i]) && i + 1 < argc) ++i;
            continue;
        }
        switch (pos) {
            case 0: w = std::atoi(argv[i]); break;
            case 1: h = std::atoi(argv[i]); break;
            case 2: nets = std::atoi(argv[i]); break;
            case 3: seed = (unsigned)std::atoi(argv[i]); break;
            case 4: out = argv[i]; break;
        }
        ++pos;
    }

    Board b = makeRandomBoard(w, h, nets, seed, layers);
    Router r(p);
    RouteStats s_ = r.route(b);
    auto vr = verify(b);
    bool valid = vr.ok;
    if (!vr.ok && !jsonMode) std::printf("verifikasi: %s\n", vr.message.c_str());

    if (jsonMode) {
        double completion = s_.totalNets > 0 ? (double)s_.routedNets / s_.totalNets * 100.0 : 0.0;
        std::printf("{\"ok\":%s,\"verify\":%s,\"completion\":%.2f,\"routed\":%d,\"total\":%d,"
                    "\"overused\":%d,\"vias\":%d,\"length\":%d,\"iterations\":%d,\"ms\":%.3f,"
                    "\"w\":%d,\"h\":%d,\"layers\":%d,\"nets\":%d,\"seed\":%u,"
                    "\"maxIter\":%d,\"viaCost\":%.3f,\"bendCost\":%.3f,\"histInc\":%.3f,"
                    "\"presInit\":%.3f,\"presMult\":%.3f,\"order\":%d,\"orderSeed\":%u",
                    valid ? "true" : "false", vr.ok ? "true" : "false",
                    completion, s_.routedNets, s_.totalNets, s_.overused, s_.vias,
                    s_.length, s_.iterations, s_.ms,
                    w, h, layers, nets, seed,
                    p.maxIter, p.viaCost, p.bendCost, p.histInc,
                    p.presInit, p.presMult, (int)p.order, p.orderSeed);
        std::printf(",\"failures\":[");
        for (size_t i = 0; i < s_.failures.size(); ++i) {
            const NetFailure& f = s_.failures[i];
            if (i) std::printf(",");
            std::printf("{\"net\":%d,\"name\":\"%s\",\"reason\":\"%s\"}", f.net,
                        (f.net >= 0 && f.net < (int)b.nets.size())
                            ? b.nets[f.net].name.c_str() : "",
                        f.reason.c_str());
        }
        std::printf("]");
        if (featuresMode) {
            BoardFeatures f = extractFeatures(b);
            std::printf(",\"features\":{\"w\":%d,\"h\":%d,\"layers\":%d,\"netCount\":%d,"
                        "\"pinCount\":%d,\"avgPinsPerNet\":%.4f,\"avgHpwl\":%.4f,"
                        "\"maxHpwl\":%.4f,\"pinDensity\":%.6f,\"longNetRatio\":%.6f}",
                        f.w, f.h, f.layers, f.netCount, f.pinCount, f.avgPinsPerNet,
                        f.avgHpwl, f.maxHpwl, f.pinDensity, f.longNetRatio);
        }
        std::printf("}\n");
    } else {
        std::printf("board %dx%d %dL, %d net | iterasi %d | routed %d/%d | overuse %d | via %d | panjang %d | %.1f ms\n",
                    w, h, layers, s_.totalNets, s_.iterations, s_.routedNets, s_.totalNets, s_.overused, s_.vias, s_.length, s_.ms);
        std::printf("verifikasi independen: %s\n", valid ? "LULUS (0 tabrakan, semua net terhubung)" : "GAGAL");
        writeSvg(b, out);
        std::printf("SVG: %s\n", out.c_str());
    }

    return valid && s_.ok ? 0 : 1;
}
