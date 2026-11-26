#pragma once
#include "core/board.hpp"

namespace sr {

// Parameter ini adalah target tuning (Bayesian Optimization / ML di tahap berikutnya).
struct RouterParams {
    int   maxIter  = 40;     // iterasi negotiated congestion
    float viaCost  = 6.0f;   // biaya pindah layer
    float histInc  = 0.6f;   // kenaikan biaya historis pada sel yang bentrok
    float presInit = 0.5f;   // faktor penalti kemacetan awal
    float presMult = 1.5f;   // pengali penalti per iterasi
};

struct RouteStats {
    int    iterations = 0;
    int    routedNets = 0;
    int    totalNets  = 0;
    int    overused   = 0;   // jumlah sel yang dipakai >1 net (harus 0 = tidak bertabrakan)
    int    vias       = 0;
    int    length     = 0;   // total sel tembaga
    double ms         = 0;
    bool   ok         = false;
};

class Router {
public:
    explicit Router(RouterParams p = {}) : p_(p) {}
    // Mengisi Net::route dan Net::routed pada board.
    RouteStats route(Board& b);
private:
    RouterParams p_;
};

} // namespace sr
