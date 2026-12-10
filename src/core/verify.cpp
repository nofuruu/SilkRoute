#include "core/verify.hpp"

#include <set>
#include <vector>

namespace sr {

VerifyResult verify(const Board& b) {
    const int N = b.layers * b.w * b.h;
    std::vector<int> occ(N, -1);
    auto id = [&](int x, int y, int l) { return (l * b.h + y) * b.w + x; };

    for (size_t n = 0; n < b.nets.size(); ++n) {
        for (const auto& c : b.nets[n].route) {
            int& o = occ[id(c.x, c.y, c.l)];
            if (o >= 0 && o != (int)n) {
                return {false, "tabrakan di (" + std::to_string(c.x) + "," +
                            std::to_string(c.y) + ",L" + std::to_string(c.l) + ")",
                        o};
            }
            o = (int)n;
        }
    }

    for (size_t ni = 0; ni < b.nets.size(); ++ni) {
        const Net& net = b.nets[ni];
        // Net dengan <2 pin tidak perlu dihubungkan (mis. TestPoint tunggal).
        // Router sudah menandainya routed; jangan gagalkan verify karenanya.
        if (net.pins.size() < 2) continue;

        std::set<int> cells;
        for (const auto& c : net.route) cells.insert(id(c.x, c.y, c.l));
        if (cells.empty()) {
            return {false, "net " + net.name + " tidak memiliki sel", (int)ni};
        }

        std::set<int> vis;
        std::vector<int> st{*cells.begin()};
        vis.insert(st[0]);
        while (!st.empty()) {
            int c = st.back();
            st.pop_back();
            int pl = b.w * b.h;
            int l = c / pl;
            int y = (c / b.w) % b.h;
            int x = c % b.w;
            int nb[6][3] = {{x + 1, y, l}, {x - 1, y, l},
                            {x, y + 1, l}, {x, y - 1, l},
                            {x, y, l + 1}, {x, y, l - 1}};
            for (const auto& q : nb) {
                if (q[0] < 0 || q[1] < 0 || q[2] < 0 ||
                    q[0] >= b.w || q[1] >= b.h || q[2] >= b.layers) continue;
                int nc = id(q[0], q[1], q[2]);
                if (cells.count(nc) && !vis.count(nc)) {
                    vis.insert(nc);
                    st.push_back(nc);
                }
            }
        }
        if (vis.size() != cells.size()) {
            return {false, "net " + net.name + " tidak terhubung", (int)ni};
        }
        // Pad diasumsikan through-hole: cukup cek keberadaan di layer 0.
        for (const auto& p : net.pins) {
            if (!cells.count(id(p.x, p.y, 0))) {
                return {false, "pin net " + net.name + " tidak terjangkau", (int)ni};
            }
        }
    }

    return {true, "OK"};
}

} // namespace sr
