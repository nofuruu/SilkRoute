// Router grid multi-layer: A* + negotiated congestion (PathFinder).
// Ide: tiap iterasi semua net di-route ulang; sel yang diperebutkan makin mahal
// (biaya historis + penalti kemacetan) sampai tidak ada lagi net yang bertabrakan.
#include "router/router.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <queue>

namespace sr {
namespace {

struct QItem {
    float f;
    int   idx;
    bool operator<(const QItem& o) const { return f > o.f; } // min-heap
};

} // namespace

RouteStats Router::route(Board& b) {
    using clock = std::chrono::steady_clock;
    const auto t0 = clock::now();

    const int W = b.w, H = b.h, L = b.layers;
    const int N = W * H * L;
    const int plane = W * H;
    auto id = [&](int x, int y, int l) { return l * plane + y * W + x; };

    std::vector<int>   padOwner(N, -1);   // sel ini adalah pad milik net mana
    std::vector<int>   usage(N, 0);       // berapa net memakai sel ini
    std::vector<float> hist(N, 0.f);      // biaya historis
    std::vector<float> g(N, 0.f);
    std::vector<int>   parent(N, -1);
    std::vector<unsigned> seen(N, 0);     // stamp agar tidak perlu clear tiap A*
    std::vector<unsigned> inTree(N, 0);
    unsigned seenStamp = 0, treeStamp = 0;

    const int nNets = (int)b.nets.size();
    for (int n = 0; n < nNets; ++n)
        for (const Pin& p : b.nets[n].pins)
            for (int l = 0; l < L; ++l) padOwner[id(p.x, p.y, l)] = n;

    // Urutan: net dengan bounding box terbesar lebih dulu.
    std::vector<int> order(nNets);
    for (int i = 0; i < nNets; ++i) order[i] = i;
    auto hpwl = [&](const Net& net) {
        int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
        for (auto& p : net.pins) {
            x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
            y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
        }
        return (x1 - x0) + (y1 - y0);
    };
    std::sort(order.begin(), order.end(),
              [&](int a, int c) { return hpwl(b.nets[a]) > hpwl(b.nets[c]); });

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
                int x = c % W, y = (c / W) % H;
                g[c] = 0; parent[c] = -1; seen[c] = seenStamp;
                pq.push({(float)(std::abs(x - tx) + std::abs(y - ty)), c});
            }

            int goal = -1;
            while (!pq.empty()) {
                QItem it = pq.top(); pq.pop();
                int c = it.idx;
                int cx = c % W, cy = (c / W) % H, cl = c / plane;
                float gc = g[c];
                float hc = (float)(std::abs(cx - tx) + std::abs(cy - ty));
                if (it.f > gc + hc + 1e-3f) continue;   // entri usang
                if (cx == tx && cy == ty) { goal = c; break; }

                auto relax = [&](int nx, int ny, int nl, float extra) {
                    int nc = id(nx, ny, nl);
                    if (padOwner[nc] >= 0 && padOwner[nc] != n) return; // pad net lain: terblokir
                    float cost = (1.f + hist[nc]) * (1.f + pres * usage[nc]) + extra;
                    float ng = gc + cost;
                    if (seen[nc] != seenStamp || ng < g[nc]) {
                        seen[nc] = seenStamp; g[nc] = ng; parent[nc] = c;
                        pq.push({ng + (float)(std::abs(nx - tx) + std::abs(ny - ty)), nc});
                    }
                };
                for (int d = 0; d < 4; ++d) {
                    int nx = cx + dx[d], ny = cy + dy[d];
                    if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                    relax(nx, ny, cl, 0.f);
                }
                if (cl > 0)     relax(cx, cy, cl - 1, p_.viaCost);
                if (cl < L - 1) relax(cx, cy, cl + 1, p_.viaCost);
            }
            if (goal < 0) return false;

            for (int c = goal; c != -1; c = parent[c]) addTree(c);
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
        if (over == 0 && allRouted) { st.ok = true; break; }
        pres *= p_.presMult;
    }

    // statistik akhir
    st.routedNets = 0; st.length = 0; st.vias = 0;
    for (const Net& net : b.nets) {
        if (net.routed) ++st.routedNets;
        st.length += (int)net.route.size();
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
    return st;
}

} // namespace sr
