// Router grid multi-layer: A* + negotiated congestion (PathFinder).
// Ide: tiap iterasi semua net di-route ulang; sel yang diperebutkan makin mahal
// (biaya historis + penalti kemacetan) sampai tidak ada lagi net yang bertabrakan.
// State A* diperluas menjadi (cell, dir) dengan dir in {START=0, X=1, Y=2}
// untuk mendukung bendCost (penalti tikungan di layer yang sama).
#include "router/ordering.hpp"
#include "router/router.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <queue>
#include <string>

namespace sr {
namespace {

struct QItem {
    float f;
    int   idx;
    bool operator<(const QItem& o) const { return f > o.f; } // min-heap
};

} // namespace

RouterParams presetFor(Mode m) {
    RouterParams p; // default sudah Seimbang
    switch (m) {
        case Mode::Cepat:    p.maxIter = 10;  break; // berhenti dini, boleh sisa overuse
        case Mode::Seimbang: p.maxIter = 40;  break; // default
        case Mode::Optimal:  p.maxIter = 100; break; // batas besar (berhenti saat konvergen)
    }
    return p;
}

int countRouteTurns(const std::vector<GridPt>& route) {
    if (route.size() < 2) return 0;
    int turns = 0;
    int prevDir = -1; // -1 = belum ada, 0 = horizontal, 1 = vertikal
    for (size_t i = 1; i < route.size(); ++i) {
        const GridPt& a = route[i - 1];
        const GridPt& b = route[i];
        if (a.x == b.x && a.y == b.y && a.l == b.l) continue; // sel sama, lewati
        if (a.l != b.l) { prevDir = -1; continue; }           // via: reset arah
        int dir = (b.x != a.x) ? 0 : 1;                       // 0=horizontal, 1=vertikal
        if (prevDir != -1 && prevDir != dir) ++turns;
        prevDir = dir;
    }
    return turns;
}

RouteStats Router::route(Board& b) {
    using clock = std::chrono::steady_clock;
    const auto t0 = clock::now();

    const int W = b.w, H = b.h, L = b.layers;
    const int N = W * H * L;
    const int plane = W * H;
    const int DIRS = 3; // 0=START, 1=X(horizontal), 2=Y(vertikal)
    const int S = N * DIRS;
    auto id = [&](int x, int y, int l) { return l * plane + y * W + x; };
    auto sid = [&](int c, int d) { return c * DIRS + d; };

    std::vector<int>   padOwner(N, -1);   // sel ini adalah pad milik net mana
    std::vector<int>   usage(N, 0);       // berapa net memakai sel ini
    std::vector<float> hist(N, 0.f);      // biaya historis
    // Bias awal dari model ML (opsional). Ukuran salah diabaikan -> nol.
    if (p_.initialHist.size() == (size_t)N)
        std::copy(p_.initialHist.begin(), p_.initialHist.end(), hist.begin());
    std::vector<float> g(S, 0.f);
    std::vector<int>   parent(S, -1);
    std::vector<unsigned> seen(S, 0);     // stamp agar tidak perlu clear tiap A*
    std::vector<unsigned> inTree(N, 0);
    unsigned seenStamp = 0, treeStamp = 0;

    const int nNets = (int)b.nets.size();
    for (int n = 0; n < nNets; ++n)
        for (const Pin& p : b.nets[n].pins)
            for (int l = 0; l < L; ++l) padOwner[id(p.x, p.y, l)] = n;

    // Net locked (rute manual): pertahankan rute, jadikan selnya hambatan keras
    // bagi net lain, dan jangan ikut di-rip-up / diroute ulang.
    for (int n = 0; n < nNets; ++n) {
        if (!b.nets[n].locked) continue;
        for (const GridPt& c : b.nets[n].route) {
            const int cell = id(c.x, c.y, c.l);
            if (cell < 0 || cell >= N) continue;
            if (padOwner[cell] < 0) padOwner[cell] = n;
            ++usage[cell];
        }
    }

    // Urutan net: delegation ke strategi yang dapat diganti (makeOrder).
    // Dipanggil sekali sebelum loop iterasi agar perilaku default (HpwlDesc)
    // identik dengan implementasi lama. Net locked tidak ikut.
    std::vector<int> order = makeOrder(b, p_.order, p_.orderSeed);
    order.erase(std::remove_if(order.begin(), order.end(),
                               [&](int n) { return b.nets[n].locked; }),
                order.end());

    float pres = p_.presInit;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    // Route satu net (multi-pin: sambungkan pin satu per satu ke pohon yang sudah ada).
    auto routeNet = [&](int n) -> bool {
        Net& net = b.nets[n];
        net.route.clear();
        net.routed = false;
        if (net.pins.size() < 2) { net.routed = true; return true; }

        ++treeStamp;
        std::vector<int> tree;
        auto addTree = [&](int c) {
            if (inTree[c] != treeStamp) { inTree[c] = treeStamp; tree.push_back(c); }
        };
        for (int l = 0; l < L; ++l) addTree(id(net.pins[0].x, net.pins[0].y, l));

        std::vector<bool> done(net.pins.size(), false);
        done[0] = true;

        for (size_t k = 1; k < net.pins.size(); ++k) {
            // pilih pin terdekat (manhattan) dari pin yang sudah tersambung
            int best = -1, bestD = 1 << 30;
            for (size_t j = 1; j < net.pins.size(); ++j) {
                if (done[j]) continue;
                for (size_t i = 0; i < net.pins.size(); ++i) {
                    if (!done[i]) continue;
                    int d = std::abs(net.pins[j].x - net.pins[i].x) +
                            std::abs(net.pins[j].y - net.pins[i].y);
                    if (d < bestD) { bestD = d; best = (int)j; }
                }
            }
            const int tx = net.pins[best].x, ty = net.pins[best].y;

            ++seenStamp;
            std::priority_queue<QItem> pq;
            for (int c : tree) {
                int s = sid(c, 0); // START state: tidak ada arah sebelumnya
                g[s] = 0; parent[s] = -1; seen[s] = seenStamp;
                int x = c % W, y = (c / W) % H;
                pq.push({(float)(std::abs(x - tx) + std::abs(y - ty)), s});
            }

            int goalState = -1;
            while (!pq.empty()) {
                QItem it = pq.top(); pq.pop();
                int s = it.idx;
                int c = s / DIRS;
                int dir = s % DIRS;
                int cx = c % W, cy = (c / W) % H, cl = c / plane;
                float gc = g[s];
                float hc = (float)(std::abs(cx - tx) + std::abs(cy - ty));
                if (it.f > gc + hc + 1e-3f) continue;   // entri usang
                if (cx == tx && cy == ty) { goalState = s; break; }

                auto relax = [&](int nx, int ny, int nl, float extra, int ndir) {
                    int nc = id(nx, ny, nl);
                    if (padOwner[nc] >= 0 && padOwner[nc] != n) return; // pad net lain: terblokir
                    float cost = (1.f + hist[nc]) * (1.f + pres * usage[nc]) + extra;
                    float ng = gc + cost;
                    int ns = sid(nc, ndir);
                    if (seen[ns] != seenStamp || ng < g[ns]) {
                        seen[ns] = seenStamp; g[ns] = ng; parent[ns] = s;
                        pq.push({ng + (float)(std::abs(nx - tx) + std::abs(ny - ty)), ns});
                    }
                };
                for (int d = 0; d < 4; ++d) {
                    int nx = cx + dx[d], ny = cy + dy[d];
                    if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                    int ndir;
                    float extra = 0.f;
                    if (d < 2) { // gerak horizontal
                        ndir = 1; // arah X
                        if (dir == 2) extra = p_.bendCost; // tikungan Y -> X
                    } else {   // gerak vertikal
                        ndir = 2; // arah Y
                        if (dir == 1) extra = p_.bendCost; // tikungan X -> Y
                    }
                    // dir == 0 (START): tidak ada penalti tikungan pada gerak pertama
                    relax(nx, ny, cl, extra, ndir);
                }
                if (cl > 0)     relax(cx, cy, cl - 1, p_.viaCost, 0); // via: reset arah
                if (cl < L - 1) relax(cx, cy, cl + 1, p_.viaCost, 0); // via: reset arah
            }
            if (goalState < 0) return false;

            for (int s = goalState; s != -1; s = parent[s]) addTree(s / DIRS);
            done[best] = true;
            for (int l = 0; l < L; ++l) addTree(id(tx, ty, l));
        }

        for (int c : tree)
            net.route.push_back({c % W, (c / W) % H, c / plane});
        net.routed = true;
        return true;
    };

    RouteStats st;
    st.totalNets = nNets;

    for (int iter = 1; iter <= p_.maxIter; ++iter) {
        st.iterations = iter;
        bool allRouted = true;

        for (int n : order) {
            for (auto& c : b.nets[n].route) --usage[id(c.x, c.y, c.l)];  // rip-up
            if (!routeNet(n)) allRouted = false;
            for (auto& c : b.nets[n].route) ++usage[id(c.x, c.y, c.l)];
        }

        int over = 0;
        for (int c = 0; c < N; ++c)
            if (usage[c] > 1) { ++over; hist[c] += p_.histInc; }
        st.overused = over;
        st.routedNets = 0;
        for (const Net& net : b.nets)
            if (net.routed || (net.locked && !net.route.empty())) ++st.routedNets;

        // Progres + titik pembatalan (dipanggil sekali per iterasi).
        if (cb_ && !cb_(RouteProgress{iter, over, st.routedNets})) break;

        if (over == 0 && allRouted) { st.ok = true; break; }

        // Prioritas net bentrok di iterasi berikutnya: net yang memakai sel
        // dengan usage > 1 di-routing lebih dulu agar segera mencari alternatif.
        std::vector<bool> isContended(nNets, false);
        for (int n = 0; n < nNets; ++n) {
            for (const auto& c : b.nets[n].route) {
                if (usage[id(c.x, c.y, c.l)] > 1) {
                    isContended[n] = true;
                    break;
                }
            }
        }
        std::vector<int> nextOrder;
        nextOrder.reserve(nNets);
        for (int n : order) { if (isContended[n]) nextOrder.push_back(n); }
        for (int n : order) { if (!isContended[n]) nextOrder.push_back(n); }
        order = std::move(nextOrder);

        pres *= p_.presMult;
    }

    // statistik akhir
    st.routedNets = 0; st.length = 0; st.vias = 0; st.turns = 0;
    for (const Net& net : b.nets) {
        if (net.routed || (net.locked && !net.route.empty())) ++st.routedNets;
        st.length += (int)net.route.size();
        st.turns += countRouteTurns(net.route);
        std::vector<char> has(N, 0);
        for (auto& c : net.route) has[id(c.x, c.y, c.l)] = 1;
        std::vector<char> isPin(plane, 0);
        for (auto& p : net.pins) isPin[p.y * W + p.x] = 1;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                if (isPin[y * W + x]) continue;
                for (int l = 0; l + 1 < L; ++l)
                    if (has[id(x, y, l)] && has[id(x, y, l + 1)]) ++st.vias;
            }
    }
    st.ms = std::chrono::duration<double, std::milli>(clock::now() - t0).count();
    lastUsage_ = std::move(usage);

    // Laporan per-net: net tanpa rute atau yang selnya masih dipakai bersama.
    st.failures.clear();
    for (int n = 0; n < nNets; ++n) {
        const Net& net = b.nets[n];
        if (net.pins.size() < 2) continue;
        const bool hasRoute = net.routed || (net.locked && !net.route.empty());
        if (!hasRoute) {
            if (!net.locked) {
                // Deteksi pin yang terkepung pad net lain (4 arah ortho pada
                // layer 0; pad through-hole memblokir semua layer). Ini
                // menjelaskan kegagalan pada komponen yang sangat rapat.
                static const int ddx[4] = {1, -1, 0, 0};
                static const int ddy[4] = {0, 0, 1, -1};
                bool trapped = false;
                for (const Pin& p : net.pins) {
                    bool anyFree = false;
                    for (int d = 0; d < 4; ++d) {
                        const int nx = p.x + ddx[d], ny = p.y + ddy[d];
                        if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                        const int owner = padOwner[id(nx, ny, 0)];
                        if (owner < 0 || owner == n) { anyFree = true; break; }
                    }
                    if (!anyFree) { trapped = true; break; }
                }
                st.failures.push_back(
                    {n, trapped ? "pin terkepung pad net lain (rapat)"
                                : "tidak ada jalur (terblokir)"});
            }
            continue;
        }
        int bad = 0;
        for (const GridPt& c : net.route)
            if (lastUsage_[id(c.x, c.y, c.l)] > 1) ++bad;
        if (bad > 0)
            st.failures.push_back({n, "masih bentrok di " + std::to_string(bad) + " sel"});
    }
    return st;
}

} // namespace sr
