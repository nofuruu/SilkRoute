#pragma once
#include "core/board.hpp"
#include "router/ordering.hpp"

#include <functional>
#include <utility>
#include <vector>

namespace sr {

// Parameter ini adalah target tuning (Bayesian Optimization / ML di tahap berikutnya).
struct RouterParams {
    int   maxIter  = 40;     // iterasi negotiated congestion
    float viaCost  = 6.0f;   // biaya pindah layer
    float histInc = 0.6f;   // kenaikan biaya historis pada sel yang bentrok
    float presInit = 0.5f;   // faktor penalti kemacetan awal
    float presMult = 1.5f;   // pengali penalti per iterasi
    float bendCost = 1.0f;   // biaya tikungan di layer yang sama (0 = perilaku lama)
    NetOrder order = NetOrder::HpwlDesc;   // strategi urutan net
    unsigned orderSeed = 1;                // seed untuk WeightedRandom
    // Bias awal biaya historis per sel (ukuran W*H*L). Kosong = nol (tanpa model).
    // Dipakai prediktor kemacetan ML; router tetap valid tanpa bias.
    std::vector<float> initialHist;
};

// Mode kecepatan (lihat K4). Nilai parameter diambil dari presetFor().
enum class Mode { Cepat, Seimbang, Optimal };

// Preset parameter untuk tiap mode. Seimbang = default.
RouterParams presetFor(Mode m);

struct NetFailure {
    int net = -1;
    std::string reason;
};

struct RouteStats {
    int    iterations = 0;
    int    routedNets = 0;
    int    totalNets  = 0;
    int    overused   = 0;   // jumlah sel yang dipakai >1 net (harus 0 = tidak bertabrakan)
    int    vias       = 0;
    int    length     = 0;   // total sel tembaga
    int    turns      = 0;   // total tikungan pada semua net
    double ms         = 0;
    bool   ok         = false;
    std::vector<NetFailure> failures;   // net yang gagal / masih bentrok
};

// Progres per iterasi, dikirim ke callback tanpa dependensi GUI.
struct RouteProgress {
    int iteration  = 0;
    int overused   = 0;
    int routedNets = 0;
};

class Router {
public:
    // Callback dipanggil sekali per iterasi; mengembalikan false = batalkan.
    using ProgressCallback = std::function<bool(const RouteProgress&)>;

    explicit Router(RouterParams p = {}) : p_(p) {}
    void setProgressCallback(ProgressCallback cb) { cb_ = std::move(cb); }
    // Mengisi Net::route dan Net::routed pada board.
    RouteStats route(Board& b);
    // Heatmap usage akhir (ukuran W*H*L) dari panggilan route() terakhir.
    const std::vector<int>& lastUsage() const { return lastUsage_; }
private:
    RouterParams p_;
    ProgressCallback cb_;
    std::vector<int> lastUsage_;
};

} // namespace sr
