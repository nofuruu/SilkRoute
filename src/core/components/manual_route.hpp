#pragma once
// Pembentuk sel manual route dari waypoint (garis ortogonal per layer).
#include <string>
#include <vector>

#include "core/board.hpp"

namespace sr {

struct ManualRouteResult {
    bool ok = false;
    std::string error;
    std::vector<GridPt> cells;
};

inline ManualRouteResult buildManualRoute(const Board& b, int netIndex,
                                          const std::vector<GridPt>& waypoints) {
    ManualRouteResult res;
    if (netIndex < 0 || netIndex >= (int)b.nets.size()) {
        res.error = "invalid net";
        return res;
    }
    if (waypoints.size() < 2) {
        res.error = "needs at least two points";
        return res;
    }

    const int W = b.w, H = b.h, L = b.layers;
    std::vector<int> occ((size_t)W * H * L, -1);
    for (int n = 0; n < (int)b.nets.size(); ++n)
        for (const GridPt& c : b.nets[n].route) {
            if (c.x < 0 || c.y < 0 || c.x >= W || c.y >= H || c.l < 0 || c.l >= L) continue;
            occ[((size_t)c.l * H + c.y) * W + c.x] = n;
        }
    std::vector<int> pinOwner((size_t)W * H, -1);
    for (int n = 0; n < (int)b.nets.size(); ++n)
        for (const Pin& p : b.nets[n].pins) {
            if (p.x < 0 || p.y < 0 || p.x >= W || p.y >= H) continue;
            pinOwner[(size_t)p.y * W + p.x] = n;
        }

    std::vector<char> used((size_t)W * H * L, 0);
    auto add = [&](int x, int y, int l) -> bool {
        if (x < 0 || y < 0 || x >= W || y >= H || l < 0 || l >= L) {
            res.error = "outside board";
            return false;
        }
        const size_t idx = ((size_t)l * H + y) * W + x;
        const int owner = occ[idx];
        if (owner >= 0 && owner != netIndex) {
            res.error = "collision with another net";
            return false;
        }
        const int po = pinOwner[(size_t)y * W + x];
        if (po >= 0 && po != netIndex) {
            res.error = "hits another net's pin";
            return false;
        }
        if (!used[idx]) {
            used[idx] = 1;
            res.cells.push_back(GridPt{x, y, l});
        }
        return true;
    };

    const GridPt start = waypoints.front();
    if (!add(start.x, start.y, start.l)) return res;

    for (size_t i = 1; i < waypoints.size(); ++i) {
        GridPt a = waypoints[i - 1];
        const GridPt c = waypoints[i];
        if (a.l != c.l) {
            if (!add(a.x, a.y, c.l)) return res;
        }
        const int layer = c.l;
        int x = a.x;
        while (x != c.x) {
            x += (c.x > x) ? 1 : -1;
            if (!add(x, a.y, layer)) return res;
        }
        int y = a.y;
        while (y != c.y) {
            y += (c.y > y) ? 1 : -1;
            if (!add(c.x, y, layer)) return res;
        }
    }

    const GridPt last = waypoints.back();
    if (last.l != 0 && !add(last.x, last.y, 0)) return res;

    res.ok = true;
    return res;
}

} // namespace sr
