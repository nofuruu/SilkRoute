// Bandingkan routing tanpa vs dengan bias kemacetan dari model ONNX.
// Pemakaian: silkroute_bench_bias [--model PATH] [--scale F] [--gw G] [--gh G]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "core/board.hpp"
#include "core/generator.hpp"
#include "core/verify.hpp"
#include "ml/heatmap.hpp"
#include "ml/inference/congestion.hpp"
#include "router/router.hpp"

using namespace sr;

namespace {

struct Bench { const char* name; int w, h, nets; unsigned seed; };
const Bench kBench[] = {
    {"small", 60, 40, 40, 1},
    {"mid-a", 60, 40, 60, 2},
    {"mid-b", 60, 40, 60, 3},
    {"mid-c", 60, 40, 60, 4},
    {"large", 100, 70, 150, 7},
};

} // namespace

int main(int argc, char** argv) {
    std::string modelPath = "ml_training/model/congestion.onnx";
    std::string csvPath;
    float scale = 1.0f;
    int gw = 32, gh = 32;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--model") == 0) modelPath = argv[++i];
        else if (std::strcmp(argv[i], "--scale") == 0) scale = (float)std::atof(argv[++i]);
        else if (std::strcmp(argv[i], "--gw") == 0) gw = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--gh") == 0) gh = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--csv") == 0) csvPath = argv[++i];
    }

    CongestionModel model;
    std::string err;
    const bool haveModel = model.load(modelPath, &err);
    if (!haveModel) {
        std::fprintf(stderr, "peringatan: %s\n", err.c_str());
        std::fprintf(stderr, "benchmark tetap jalan, bias dianggap nol (skala %.2f)\n", scale);
    } else {
        std::printf("model: %s | grid %dx%d | skala bias %.3f\n\n", modelPath.c_str(), gw, gh,
                    scale);
    }

    FILE* csv = nullptr;
    if (!csvPath.empty()) {
        csv = std::fopen(csvPath.c_str(), "w");
        if (csv)
            std::fprintf(csv, "bench,variant,completion,overuse,iter,vias,length,ms,verify\n");
    }

    std::printf("%-6s %-7s %6s %8s %5s %6s %8s %8s\n", "bench", "varian", "route",
                "overuse", "iter", "vias", "length", "ms");
    for (const Bench& t : kBench) {
        Board b0 = makeRandomBoard(t.w, t.h, t.nets, t.seed);
        Router r0;
        RouteStats s0 = r0.route(b0);
        VerifyResult v0 = verify(b0);

        Board b1 = makeRandomBoard(t.w, t.h, t.nets, t.seed);
        RouterParams p1;
        std::vector<float> coarse;
        if (haveModel) {
            std::string perr;
            if (!model.predict(b1, gw, gh, coarse, &perr)) {
                std::fprintf(stderr, "prediksi gagal untuk %s: %s\n", t.name, perr.c_str());
                coarse.clear();
            }
        }
        p1.initialHist = coarse.empty() ? std::vector<float>{}
                                        : expandBias(b1, coarse, gw, gh, scale);
        Router r1(p1);
        RouteStats s1 = r1.route(b1);
        VerifyResult v1 = verify(b1);

        auto completion = [](const RouteStats& s) {
            return s.totalNets > 0 ? 100.0 * s.routedNets / s.totalNets : 0.0;
        };
        std::printf("%-6s %-7s %5.0f%% %8d %5d %6d %8d %8.1f %s\n", t.name, "tanpa",
                    completion(s0), s0.overused, s0.iterations, s0.vias, s0.length, s0.ms,
                    v0.ok ? "LULUS" : "GAGAL");
        std::printf("%-6s %-7s %5.0f%% %8d %5d %6d %8d %8.1f %s\n", t.name, "bias",
                    completion(s1), s1.overused, s1.iterations, s1.vias, s1.length, s1.ms,
                    v1.ok ? "LULUS" : "GAGAL");

        if (csv) {
            std::fprintf(csv, "%s,tanpa,%.2f,%d,%d,%d,%d,%.3f,%d\n", t.name, completion(s0),
                         s0.overused, s0.iterations, s0.vias, s0.length, s0.ms, v0.ok ? 1 : 0);
            std::fprintf(csv, "%s,bias,%.2f,%d,%d,%d,%d,%.3f,%d\n", t.name, completion(s1),
                         s1.overused, s1.iterations, s1.vias, s1.length, s1.ms, v1.ok ? 1 : 0);
        }
    }
    if (csv) std::fclose(csv);
    return 0;
}
