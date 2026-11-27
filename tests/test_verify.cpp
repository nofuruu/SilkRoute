#include <catch2/catch_test_macros.hpp>

#include "core/board.hpp"
#include "core/generator.hpp"
#include "core/verify.hpp"
#include "router/ordering.hpp"
#include "router/router.hpp"

using namespace sr;

TEST_CASE("dua net tidak bertemu: routed dan verify OK", "[verify]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net n0;
    n0.name = "N0";
    n0.pins = {{1, 1}, {1, 5}};
    Net n1;
    n1.name = "N1";
    n1.pins = {{5, 1}, {5, 5}};
    b.nets = {n0, n1};

    Router r;
    RouteStats s = r.route(b);
    REQUIRE(s.routedNets == s.totalNets);
    auto vr = verify(b);
    REQUIRE(vr.ok);
}

TEST_CASE("dua net yang bersilang: routed dan verify OK", "[verify]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net n0;
    n0.name = "N0";
    n0.pins = {{1, 3}, {5, 3}};
    Net n1;
    n1.name = "N1";
    n1.pins = {{3, 1}, {3, 5}};
    b.nets = {n0, n1};

    Router r;
    RouteStats s = r.route(b);
    REQUIRE(s.routedNets == s.totalNets);
    auto vr = verify(b);
    REQUIRE(vr.ok);
}

TEST_CASE("board mustahil: ok == false, tidak crash", "[verify]") {
    Board b;
    b.w = 3;
    b.h = 3;
    b.layers = 1;
    Net n0;
    n0.name = "N0";
    n0.pins = {{0, 0}, {2, 2}};
    Net n1;
    n1.name = "N1";
    n1.pins = {{0, 1}, {1, 1}, {2, 1}, {1, 0}, {1, 2}};
    b.nets = {n0, n1};

    Router r;
    RouteStats s = r.route(b);
    REQUIRE(!s.ok);
}

TEST_CASE("verify menolak dua net memakai sel yang sama", "[verify]") {
    Board b;
    b.w = 2;
    b.h = 2;
    b.layers = 1;
    Net n0;
    n0.name = "N0";
    n0.pins = {{0, 0}};
    n0.route = {{0, 0, 0}};
    n0.routed = true;
    Net n1;
    n1.name = "N1";
    n1.pins = {{1, 1}};
    n1.route = {{0, 0, 0}};
    n1.routed = true;
    b.nets = {n0, n1};

    auto vr = verify(b);
    REQUIRE(!vr.ok);
}

TEST_CASE("bendCost > 0 tidak meningkatkan tikungan pada pin diagonal", "[bend]") {
    auto makeBoard = []() {
        Board b;
        b.w = 10;
        b.h = 10;
        b.layers = 2;
        Net n0;
        n0.name = "N0";
        n0.pins = {{1, 1}, {8, 8}};
        b.nets = {n0};
        return b;
    };

    // bendCost = 0: perilaku lama
    RouterParams p0;
    p0.bendCost = 0.0f;
    Router r0(p0);
    Board b0 = makeBoard();
    RouteStats s0 = r0.route(b0);
    REQUIRE(s0.routedNets == s0.totalNets);

    // bendCost = 1.0: dengan penalti tikungan
    RouterParams p1;
    p1.bendCost = 1.0f;
    Router r1(p1);
    Board b1 = makeBoard();
    RouteStats s1 = r1.route(b1);
    REQUIRE(s1.routedNets == s1.totalNets);

    REQUIRE(s1.turns <= s0.turns);
}

TEST_CASE("makeOrder menghasilkan permutasi valid untuk tiap strategi", "[ordering]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    for (int i = 0; i < 12; ++i) {
        Net n;
        n.name = "N" + std::to_string(i);
        n.pins = {{i % 10, i / 10}, {(i + 3) % 10, (i + 5) / 10}};
        b.nets.push_back(std::move(n));
    }

    for (NetOrder o : {NetOrder::HpwlDesc, NetOrder::HpwlAsc, NetOrder::WeightedRandom}) {
        auto ord = makeOrder(b, o, 42);
        REQUIRE((int)ord.size() == 12);
        std::vector<int> seen(12, 0);
        for (int idx : ord) {
            REQUIRE(idx >= 0);
            REQUIRE(idx < 12);
            ++seen[idx];
        }
        for (int i = 0; i < 12; ++i) REQUIRE(seen[i] == 1);
    }
}

TEST_CASE("HpwlDesc berurutan menurun berdasarkan HPWL", "[ordering]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    // Net 0: HPWL kecil, Net 1: HPWL besar
    Net n0; n0.name = "N0"; n0.pins = {{0, 0}, {1, 1}};   // HPWL = 2
    Net n1; n1.name = "N1"; n1.pins = {{0, 0}, {8, 8}};   // HPWL = 16
    Net n2; n2.name = "N2"; n2.pins = {{2, 2}, {3, 3}};   // HPWL = 2
    b.nets = {n0, n1, n2};

    auto ord = makeOrder(b, NetOrder::HpwlDesc, 1);
    REQUIRE(ord[0] == 1); // HPWL terbesar dulu
    // N0 dan N2 sama HPWL (2), keduanya tinggal di posisi 1 dan 2 (urutan bebas)
    bool midIs0or2 = (ord[1] == 0) || (ord[1] == 2);
    REQUIRE(midIs0or2);
    bool lastIs0or2 = (ord[2] == 0) || (ord[2] == 2);
    REQUIRE(lastIs0or2);
    REQUIRE(ord[1] != ord[2]);
}

TEST_CASE("HpwlAsc berurutan naik berdasarkan HPWL", "[ordering]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net n0; n0.name = "N0"; n0.pins = {{0, 0}, {1, 1}};   // HPWL = 2
    Net n1; n1.name = "N1"; n1.pins = {{0, 0}, {8, 8}};   // HPWL = 16
    Net n2; n2.name = "N2"; n2.pins = {{2, 2}, {3, 3}};   // HPWL = 2
    b.nets = {n0, n1, n2};

    auto ord = makeOrder(b, NetOrder::HpwlAsc, 1);
    bool n1Somewhere = (ord[0] == 1) || (ord[1] == 1) || (ord[2] == 1);
    REQUIRE(n1Somewhere);
    REQUIRE(ord.back() == 1); // HPWL terbesar di akhir
}

TEST_CASE("generator: seed sama menghasilkan board identik", "[generator]") {
    Board b1 = makeRandomBoard(60, 40, 40, 1);
    Board b2 = makeRandomBoard(60, 40, 40, 1);
    REQUIRE(b1.nets.size() == b2.nets.size());
    for (size_t i = 0; i < b1.nets.size(); ++i) {
        REQUIRE(b1.nets[i].pins.size() == b2.nets[i].pins.size());
        for (size_t j = 0; j < b1.nets[i].pins.size(); ++j) {
            REQUIRE(b1.nets[i].pins[j].x == b2.nets[i].pins[j].x);
            REQUIRE(b1.nets[i].pins[j].y == b2.nets[i].pins[j].y);
        }
    }
}

TEST_CASE("generator: seed berbeda menghasilkan board berbeda", "[generator]") {
    Board b1 = makeRandomBoard(60, 40, 40, 1);
    Board b2 = makeRandomBoard(60, 40, 40, 2);
    bool sama = true;
    if (b1.nets.size() != b2.nets.size()) sama = false;
    for (size_t i = 0; sama && i < b1.nets.size(); ++i) {
        if (b1.nets[i].pins.size() != b2.nets[i].pins.size()) { sama = false; break; }
        for (size_t j = 0; j < b1.nets[i].pins.size(); ++j) {
            if (b1.nets[i].pins[j].x != b2.nets[i].pins[j].x ||
                b1.nets[i].pins[j].y != b2.nets[i].pins[j].y) { sama = false; break; }
        }
    }
    REQUIRE(!sama);
}

TEST_CASE("callback progres dipanggil sekali per iterasi", "[progress]") {
    Board b = makeRandomBoard(30, 20, 20, 3);
    RouterParams p;
    p.maxIter = 8;
    Router r(p);

    std::vector<RouteProgress> seen;
    r.setProgressCallback([&](const RouteProgress& pr) {
        seen.push_back(pr);
        return true;
    });

    RouteStats s = r.route(b);
    REQUIRE(!seen.empty());
    REQUIRE((int)seen.size() == s.iterations);
    for (size_t i = 0; i < seen.size(); ++i) {
        REQUIRE(seen[i].iteration == (int)i + 1);
        REQUIRE(seen[i].routedNets >= 0);
        REQUIRE(seen[i].overused >= 0);
    }
}

TEST_CASE("callback false menghentikan routing, board tetap valid dibaca", "[progress]") {
    Board b = makeRandomBoard(30, 20, 20, 3);
    Router r;

    int calls = 0;
    r.setProgressCallback([&](const RouteProgress& pr) {
        ++calls;
        REQUIRE(pr.iteration == 1);
        return false; // batalkan
    });

    RouteStats s = r.route(b);
    REQUIRE(calls == 1);
    REQUIRE(s.iterations == 1);
    REQUIRE_NOTHROW(verify(b));

    // Board tetap konsisten: semua sel route di dalam batas.
    for (const Net& net : b.nets) {
        for (const GridPt& c : net.route) {
            REQUIRE(c.x >= 0);
            REQUIRE(c.x < b.w);
            REQUIRE(c.y >= 0);
            REQUIRE(c.y < b.h);
            REQUIRE(c.l >= 0);
            REQUIRE(c.l < b.layers);
        }
    }
}

TEST_CASE("preset mode: parameter valid dan maxIter terurut", "[preset]") {
    RouterParams c = presetFor(Mode::Cepat);
    RouterParams s = presetFor(Mode::Seimbang);
    RouterParams o = presetFor(Mode::Optimal);

    REQUIRE(c.maxIter > 0);
    REQUIRE(s.maxIter > 0);
    REQUIRE(o.maxIter > 0);
    REQUIRE(c.maxIter < s.maxIter);
    REQUIRE(s.maxIter < o.maxIter);

    for (const RouterParams* p : {&c, &s, &o}) {
        REQUIRE(p->viaCost > 0.0f);
        REQUIRE(p->histInc >= 0.0f);
        REQUIRE(p->presInit >= 0.0f);
        REQUIRE(p->presMult >= 1.0f);
        REQUIRE(p->bendCost >= 0.0f);
    }
}
