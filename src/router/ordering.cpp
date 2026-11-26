#include "router/ordering.hpp"

#include <algorithm>
#include <numeric>
#include <random>

namespace sr {

std::vector<int> makeOrder(const Board& b, NetOrder order, unsigned seed) {
    const int nNets = (int)b.nets.size();
    std::vector<int> orderIdx(nNets);
    std::iota(orderIdx.begin(), orderIdx.end(), 0);
    if (nNets <= 1) return orderIdx;

    auto hpwl = [&](int n) {
        int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
        for (const auto& p : b.nets[n].pins) {
            x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
            y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
        }
        return (x1 - x0) + (y1 - y0);
    };

    switch (order) {
        case NetOrder::HpwlDesc:
            std::sort(orderIdx.begin(), orderIdx.end(),
                      [&](int a, int c) { return hpwl(a) > hpwl(c); });
            break;
        case NetOrder::HpwlAsc:
            std::sort(orderIdx.begin(), orderIdx.end(),
                      [&](int a, int c) { return hpwl(a) < hpwl(c); });
            break;
        case NetOrder::WeightedRandom: {
            std::mt19937 rng(seed);
            // Bobot = HPWL + 1 (semakin besar semakin sering diambil awal).
            std::vector<float> weight(nNets);
            float total = 0.f;
            for (int n = 0; n < nNets; ++n) {
                weight[n] = (float)(hpwl(n) + 1);
                total += weight[n];
            }
            std::vector<int> remaining = orderIdx;
            orderIdx.clear();
            while (!remaining.empty()) {
                std::uniform_real_distribution<float> dist(0.f, total);
                float pick = dist(rng);
                float acc = 0.f;
                size_t chosen = 0;
                for (size_t i = 0; i < remaining.size(); ++i) {
                    acc += weight[remaining[i]];
                    if (pick <= acc) { chosen = i; break; }
                }
                orderIdx.push_back(remaining[chosen]);
                total -= weight[remaining[chosen]];
                remaining.erase(remaining.begin() + (long long)chosen);
            }
            break;
        }
    }
    return orderIdx;
}

} // namespace sr
