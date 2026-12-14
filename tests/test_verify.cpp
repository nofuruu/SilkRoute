#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <filesystem>
#include <fstream>

#include "core/board.hpp"
#include "core/commands/command_stack.hpp"
#include "core/commands/component_commands.hpp"
#include "core/commands/move_pin_command.hpp"
#include "core/components/component.hpp"
#include "core/components/manual_route.hpp"
#include "core/drc.hpp"
#include "core/features.hpp"
#include "core/generator.hpp"
#include "core/io/board_io.hpp"
#include "core/templates.hpp"
#include "core/verify.hpp"
#include "ml/heatmap.hpp"
#include "router/ordering.hpp"
#include "router/params.hpp"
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

TEST_CASE("MovePinCommand: do/undo/redo memulihkan board persis", "[commands]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net n0;
    n0.name = "N0";
    n0.pins = {{1, 1}, {5, 5}};
    n0.route = {{1, 1, 0}, {2, 1, 0}, {3, 1, 0}};
    n0.routed = true;
    Net n1;
    n1.name = "N1";
    n1.pins = {{7, 7}};
    b.nets = {n0, n1};

    const Board before = b; // snapshot untuk perbandingan

    CommandStack stack;
    auto cmd = std::make_unique<MovePinCommand>(b, 0, 0, 2, 2);
    REQUIRE(cmd->valid());
    REQUIRE(stack.execute(std::move(cmd)));

    REQUIRE(b.nets[0].pins[0].x == 2);
    REQUIRE(b.nets[0].pins[0].y == 2);
    REQUIRE(b.nets[0].route.empty());
    REQUIRE(!b.nets[0].routed);
    REQUIRE(stack.canUndo());
    REQUIRE(!stack.canRedo());

    REQUIRE(stack.undo());
    REQUIRE(b.nets[0].pins[0].x == before.nets[0].pins[0].x);
    REQUIRE(b.nets[0].pins[0].y == before.nets[0].pins[0].y);
    REQUIRE(b.nets[0].route.size() == before.nets[0].route.size());
    for (size_t i = 0; i < before.nets[0].route.size(); ++i) {
        REQUIRE(b.nets[0].route[i].x == before.nets[0].route[i].x);
        REQUIRE(b.nets[0].route[i].y == before.nets[0].route[i].y);
        REQUIRE(b.nets[0].route[i].l == before.nets[0].route[i].l);
    }
    REQUIRE(b.nets[0].routed == before.nets[0].routed);
    REQUIRE(!stack.canUndo());
    REQUIRE(stack.canRedo());

    REQUIRE(stack.redo());
    REQUIRE(b.nets[0].pins[0].x == 2);
    REQUIRE(b.nets[0].pins[0].y == 2);
    REQUIRE(b.nets[0].route.empty());
    REQUIRE(!b.nets[0].routed);
}

TEST_CASE("MovePinCommand menolak sel di luar board / terpakai pin lain", "[commands]") {
    Board b;
    b.w = 5;
    b.h = 5;
    b.layers = 2;
    Net n0;
    n0.name = "N0";
    n0.pins = {{1, 1}, {2, 2}};
    Net n1;
    n1.name = "N1";
    n1.pins = {{4, 4}};
    b.nets = {n0, n1};

    CommandStack stack;

    auto out = std::make_unique<MovePinCommand>(b, 0, 0, 5, 0); // di luar board
    REQUIRE(!out->valid());
    REQUIRE(!stack.execute(std::move(out)));

    auto sameNet = std::make_unique<MovePinCommand>(b, 0, 0, 2, 2); // pin lain di net sama
    REQUIRE(!sameNet->valid());
    REQUIRE(!stack.execute(std::move(sameNet)));

    auto otherNet = std::make_unique<MovePinCommand>(b, 0, 0, 4, 4); // pin net lain
    REQUIRE(!otherNet->valid());
    REQUIRE(!stack.execute(std::move(otherNet)));

    REQUIRE(b.nets[0].pins[0].x == 1);
    REQUIRE(b.nets[0].pins[0].y == 1);
    REQUIRE(!stack.canUndo());
}

TEST_CASE("board_io: round-trip simpan/muat mempertahankan board", "[io]") {
    Board b = makeRandomBoard(20, 15, 10, 5);
    b.nets[0].route = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {1, 1, 1}};
    b.nets[0].routed = true;
    b.nets[2].route = {{5, 5, 1}};
    b.nets[2].routed = true;

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_roundtrip.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));
    REQUIRE(err.empty());

    Board c;
    REQUIRE(loadBoard(path.string(), c, &err));
    REQUIRE(err.empty());

    REQUIRE(c.w == b.w);
    REQUIRE(c.h == b.h);
    REQUIRE(c.layers == b.layers);
    REQUIRE(c.nets.size() == b.nets.size());
    for (size_t i = 0; i < b.nets.size(); ++i) {
        REQUIRE(c.nets[i].name == b.nets[i].name);
        REQUIRE(c.nets[i].routed == b.nets[i].routed);
        REQUIRE(c.nets[i].pins.size() == b.nets[i].pins.size());
        for (size_t j = 0; j < b.nets[i].pins.size(); ++j) {
            REQUIRE(c.nets[i].pins[j].x == b.nets[i].pins[j].x);
            REQUIRE(c.nets[i].pins[j].y == b.nets[i].pins[j].y);
        }
        REQUIRE(c.nets[i].route.size() == b.nets[i].route.size());
        for (size_t j = 0; j < b.nets[i].route.size(); ++j) {
            REQUIRE(c.nets[i].route[j].x == b.nets[i].route[j].x);
            REQUIRE(c.nets[i].route[j].y == b.nets[i].route[j].y);
            REQUIRE(c.nets[i].route[j].l == b.nets[i].route[j].l);
        }
    }
    std::filesystem::remove(path);
}

TEST_CASE("board_io: file bukan srboard ditolak", "[io]") {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_bad.srboard";
    {
        std::ofstream f(path);
        f << "bukan board\n";
    }
    Board b;
    std::string err;
    REQUIRE(!loadBoard(path.string(), b, &err));
    REQUIRE(!err.empty());
    std::filesystem::remove(path);

    REQUIRE(!loadBoard("/tmp/silkroute_tidak_ada_12345.srboard", b, &err));
}

TEST_CASE("extractFeatures menghitung fitur board dengan benar", "[features]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net n0; n0.name = "N0"; n0.pins = {{0, 0}, {4, 0}}; // HPWL 4
    Net n1; n1.name = "N1"; n1.pins = {{0, 0}, {5, 0}}; // HPWL 5
    Net n2; n2.name = "N2"; n2.pins = {{0, 0}, {9, 9}}; // HPWL 18 (panjang, > 10)
    Net n3; n3.name = "N3"; n3.pins = {{0, 0}, {1, 0}}; // HPWL 1
    b.nets = {n0, n1, n2, n3};

    BoardFeatures f = extractFeatures(b);
    REQUIRE(f.w == 10);
    REQUIRE(f.h == 10);
    REQUIRE(f.layers == 2);
    REQUIRE(f.netCount == 4);
    REQUIRE(f.pinCount == 8);
    REQUIRE(f.avgPinsPerNet == Catch::Approx(2.0));
    REQUIRE(f.avgHpwl == Catch::Approx(7.0));    // (4+5+18+1)/4
    REQUIRE(f.maxHpwl == Catch::Approx(18.0));
    REQUIRE(f.pinDensity == Catch::Approx(0.08)); // 8/100
    REQUIRE(f.longNetRatio == Catch::Approx(0.25));
}

TEST_CASE("extractFeatures deterministik untuk board yang sama", "[features]") {
    Board b1 = makeRandomBoard(60, 40, 40, 1);
    Board b2 = makeRandomBoard(60, 40, 40, 1);
    BoardFeatures f1 = extractFeatures(b1);
    BoardFeatures f2 = extractFeatures(b2);

    REQUIRE(f1.w == f2.w);
    REQUIRE(f1.h == f2.h);
    REQUIRE(f1.layers == f2.layers);
    REQUIRE(f1.netCount == f2.netCount);
    REQUIRE(f1.pinCount == f2.pinCount);
    REQUIRE(f1.avgPinsPerNet == f2.avgPinsPerNet);
    REQUIRE(f1.avgHpwl == f2.avgHpwl);
    REQUIRE(f1.maxHpwl == f2.maxHpwl);
    REQUIRE(f1.pinDensity == f2.pinDensity);
    REQUIRE(f1.longNetRatio == f2.longNetRatio);
}

TEST_CASE("extractFeatures aman untuk board kosong", "[features]") {
    Board b; // w = h = 0, tanpa net
    BoardFeatures f = extractFeatures(b);
    REQUIRE(f.netCount == 0);
    REQUIRE(f.pinCount == 0);
    REQUIRE(f.avgPinsPerNet == 0.0);
    REQUIRE(f.avgHpwl == 0.0);
    REQUIRE(f.maxHpwl == 0.0);
    REQUIRE(f.pinDensity == 0.0);
    REQUIRE(f.longNetRatio == 0.0);
}

TEST_CASE("komponen: spec pin dan tambah menyinkronkan net", "[components]") {
    Board b;
    b.w = 40;
    b.h = 30;

    const Component resistor = makeComponent(ComponentKind::Resistor, 2, 2, 0, "R1");
    REQUIRE(componentPinCount(resistor) == 2);
    const GridPt p0 = componentPinWorld(resistor, 0);
    const GridPt p1 = componentPinWorld(resistor, 1);
    REQUIRE(p0.x == 2);
    REQUIRE(p0.y == 2);
    REQUIRE(p1.x == 4);
    REQUIRE(p1.y == 2);

    addComponentToBoard(b, resistor);
    REQUIRE(b.components.size() == 1);
    REQUIRE(b.nets.size() == 2);
    REQUIRE(findNetIndex(b, "R1.1") >= 0);
    REQUIRE(findNetIndex(b, "R1.2") >= 0);

    const int net = findNetIndex(b, "R1.2");
    REQUIRE(net >= 0);
    REQUIRE(b.nets[net].pins.size() == 1);
    REQUIRE(b.nets[net].pins[0].x == 4);
    REQUIRE(b.nets[net].pins[0].y == 2);
}

TEST_CASE("komponen: add/move/rotate/delete dengan undo-redo", "[components]") {
    Board b;
    b.w = 40;
    b.h = 30;
    CommandStack stack;

    auto add = std::make_unique<AddComponentCommand>(b, ComponentKind::Capacitor, 5, 5, 0);
    REQUIRE(add->valid());
    REQUIRE(stack.execute(std::move(add)));
    REQUIRE(b.components.size() == 1);
    REQUIRE(b.components[0].ref == "C1");
    REQUIRE(b.nets.size() == 2);

    auto move = std::make_unique<MoveComponentCommand>(b, 0, 10, 8);
    REQUIRE(move->valid());
    REQUIRE(stack.execute(std::move(move)));
    REQUIRE(b.components[0].x == 10);
    REQUIRE(b.components[0].y == 8);
    const int net1 = findNetIndex(b, "C1.2");
    REQUIRE(net1 >= 0);
    REQUIRE(b.nets[net1].pins[0].x == 12);
    REQUIRE(b.nets[net1].pins[0].y == 8);

    auto rot = std::make_unique<RotateComponentCommand>(b, 0, 90);
    REQUIRE(rot->valid());
    REQUIRE(stack.execute(std::move(rot)));
    const GridPt p1 = componentPinWorld(b.components[0], 1);
    REQUIRE(p1.x == 10);
    REQUIRE(p1.y == 10);

    REQUIRE(stack.undo());
    REQUIRE(b.components[0].rotation == 0);
    REQUIRE(stack.undo());
    REQUIRE(b.components[0].x == 5);
    REQUIRE(b.components[0].y == 5);

    auto del = std::make_unique<DeleteComponentCommand>(b, 0);
    REQUIRE(del->valid());
    REQUIRE(stack.execute(std::move(del)));
    REQUIRE(b.components.empty());
    REQUIRE(b.nets.empty());
    REQUIRE(stack.undo());
    REQUIRE(b.components.size() == 1);
    REQUIRE(b.nets.size() == 2);
}

TEST_CASE("komponen: pin net bisa digabung dan di-undo", "[components]") {
    Board b;
    b.w = 40;
    b.h = 30;
    addComponentToBoard(b, makeComponent(ComponentKind::Resistor, 2, 2, 0, "R1"));
    addComponentToBoard(b, makeComponent(ComponentKind::Resistor, 10, 2, 0, "R2"));

    const int target = findNetIndex(b, "R1.1");
    REQUIRE(target >= 0);
    REQUIRE(b.nets[target].pins.size() == 1);

    CommandStack stack;
    auto cmd = std::make_unique<SetComponentPinNetCommand>(b, 1, 0, "R1.1");
    REQUIRE(cmd->valid());
    REQUIRE(stack.execute(std::move(cmd)));
    const int merged = findNetIndex(b, "R1.1");
    REQUIRE(merged >= 0);
    REQUIRE(b.nets[merged].pins.size() == 2);
    REQUIRE(findNetIndex(b, "R2.1") < 0);

    REQUIRE(stack.undo());
    REQUIRE(findNetIndex(b, "R2.1") >= 0);
    REQUIRE(b.nets[findNetIndex(b, "R1.1")].pins.size() == 1);
}

TEST_CASE("manual route: apply/undo dan tolak sel di luar board", "[components]") {
    Board b;
    b.w = 20;
    b.h = 15;
    addComponentToBoard(b, makeComponent(ComponentKind::Header, 2, 2, 0, "J1"));
    const int net = findNetIndex(b, "J1.1");
    REQUIRE(net >= 0);

    CommandStack stack;
    auto good = std::make_unique<ManualRouteCommand>(
        b, net, std::vector<GridPt>{{2, 2, 0}, {3, 2, 0}, {3, 3, 0}});
    REQUIRE(good->valid());
    REQUIRE(stack.execute(std::move(good)));
    REQUIRE(b.nets[net].route.size() == 3);
    REQUIRE(!b.nets[net].routed);

    REQUIRE(stack.undo());
    REQUIRE(b.nets[net].route.empty());

    auto bad = std::make_unique<ManualRouteCommand>(
        b, net, std::vector<GridPt>{{20, 2, 0}});
    REQUIRE(!bad->valid());
}

TEST_CASE("manual route: merge pin beda net lalu undo", "[components][commands]") {
    Board b;
    b.w = 20;
    b.h = 15;
    b.layers = 2;
    addComponentToBoard(b, makeComponent(ComponentKind::Header, 2, 2, 0, "J1"));
    const int r1 = addComponentToBoard(
        b, makeComponent(ComponentKind::Resistor, 10, 6, 0, "R1"));
    const int src = findNetIndex(b, "J1.4");
    REQUIRE(src >= 0);
    REQUIRE(findNetIndex(b, "R1.1") >= 0);
    REQUIRE(findNetIndex(b, "R1.1") != src);

    Board merged = b;
    SetComponentPinNetCommand mergeCmd(merged, r1, 0, "J1.4");
    REQUIRE(mergeCmd.valid());
    mergeCmd.apply();
    const int mergedSrc = findNetIndex(merged, "J1.4");
    REQUIRE(mergedSrc >= 0);
    REQUIRE(findNetIndex(merged, "R1.1") < 0);

    const ManualRouteResult res = buildManualRoute(
        merged, mergedSrc, std::vector<GridPt>{{5, 2, 0}, {10, 6, 0}});
    REQUIRE(res.ok);
    ManualRouteCommand routeCmd(merged, mergedSrc, res.cells, false);
    REQUIRE(routeCmd.valid());
    routeCmd.apply();
    REQUIRE(merged.nets[mergedSrc].pins.size() == 2);
    const size_t routeCells = merged.nets[mergedSrc].route.size();
    REQUIRE(routeCells == res.cells.size());

    CommandStack stack;
    REQUIRE(stack.execute(std::make_unique<ReplaceBoardCommand>(b, std::move(merged))));
    const int after = findNetIndex(b, "J1.4");
    REQUIRE(after >= 0);
    REQUIRE(b.nets[after].pins.size() == 2);
    REQUIRE(b.nets[after].route.size() == routeCells);
    REQUIRE(findNetIndex(b, "R1.1") < 0);

    REQUIRE(stack.undo());
    const int restored = findNetIndex(b, "J1.4");
    REQUIRE(restored >= 0);
    REQUIRE(b.nets[restored].pins.size() == 1);
    REQUIRE(b.nets[restored].route.empty());
    REQUIRE(findNetIndex(b, "R1.1") >= 0);
}

TEST_CASE("board_io: round-trip komponen", "[components][io]") {
    Board b;
    b.w = 40;
    b.h = 30;
    addComponentToBoard(b, makeComponent(ComponentKind::Resistor, 2, 2, 0, "R1"));
    addComponentToBoard(b, makeComponent(ComponentKind::Lcd, 10, 10, 0, "U1"));

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_components.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));
    REQUIRE(err.empty());

    Board c;
    REQUIRE(loadBoard(path.string(), c, &err));
    REQUIRE(err.empty());
    REQUIRE(c.components.size() == 2);
    REQUIRE(c.components[0].ref == "R1");
    REQUIRE(c.components[1].kind == ComponentKind::Lcd);
    REQUIRE(c.components[1].ref == "U1");
    REQUIRE(c.components[1].netNames.size() == 4);
    REQUIRE(c.nets.size() == b.nets.size());

    std::filesystem::remove(path);
}

TEST_CASE("manual route: pembentuk sel ortogonal dan deteksi tabrakan", "[components]") {
    Board b;
    b.w = 10;
    b.h = 8;
    b.layers = 2;
    Net n;
    n.name = "N";
    n.pins = {{1, 1}, {6, 1}};
    b.nets.push_back(n);

    ManualRouteResult straight = buildManualRoute(b, 0, {{1, 1, 0}, {6, 1, 0}});
    REQUIRE(straight.ok);
    REQUIRE(straight.cells.size() == 6);
    REQUIRE(straight.cells.front().x == 1);
    REQUIRE(straight.cells.back().x == 6);

    ManualRouteResult layer = buildManualRoute(
        b, 0, std::vector<GridPt>{{1, 1, 0}, {1, 5, 1}, {6, 5, 1}});
    REQUIRE(layer.ok);
    bool hasVia = false;
    for (const GridPt& c : layer.cells)
        if (c.x == 1 && c.y == 1 && c.l == 1) hasVia = true;
    REQUIRE(hasVia);

    Net other;
    other.name = "O";
    other.route = {{3, 1, 0}};
    b.nets.push_back(other);
    ManualRouteResult blocked = buildManualRoute(b, 0, {{1, 1, 0}, {6, 1, 0}});
    REQUIRE(!blocked.ok);
    REQUIRE(!blocked.error.empty());
}

TEST_CASE("template: semua template punya komponen di dalam board", "[templates]") {
    for (const TemplateInfo& info : boardTemplates()) {
        Board b = makeTemplateBoard(info.kind, 50, 40);
        REQUIRE(b.w > 0);
        REQUIRE(b.h > 0);
        for (const Component& c : b.components) {
            REQUIRE(componentFitsBoard(b, c));
        }
        for (const Net& n : b.nets) {
            REQUIRE(!n.name.empty());
            for (const Pin& p : n.pins) {
                REQUIRE(p.x >= 0);
                REQUIRE(p.y >= 0);
                REQUIRE(p.x < b.w);
                REQUIRE(p.y < b.h);
            }
        }
    }
}

TEST_CASE("template: semua template bisa dirutekan dan lolos verify", "[templates]") {
    for (const TemplateInfo& info : boardTemplates()) {
        INFO(info.name);
        Board b = makeTemplateBoard(info.kind, 50, 40);
        Router r;
        RouteStats s = r.route(b);
        REQUIRE(s.routedNets == s.totalNets);
        REQUIRE(s.overused == 0);
        auto vr = verify(b);
        REQUIRE(vr.ok);
    }
}

TEST_CASE("board_io: round-trip teks dan bentuk", "[io][annotations]") {
    Board b = makeTemplateBoard(BoardTemplate::SensorNode);
    b.texts.clear();
    b.texts.push_back(BoardText{3, 4, "LABEL ATAS", 1.5f});
    b.texts.push_back(BoardText{5, 6, "dua kata", 2.25f});
    b.shapes.push_back(BoardShape{ShapeKind::Rect, 2, 2, 8, 6, false});
    b.shapes.push_back(BoardShape{ShapeKind::Circle, 10, 10, 14, 14, true});
    b.shapes.push_back(BoardShape{ShapeKind::Line, 1, 1, 20, 1, false});

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_annotations.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));
    Board c;
    REQUIRE(loadBoard(path.string(), c, &err));
    REQUIRE(c.texts.size() == b.texts.size());
    REQUIRE(c.shapes.size() == b.shapes.size());
    REQUIRE(c.texts[0].text == "LABEL ATAS");
    REQUIRE(c.texts[1].text == "dua kata");
    REQUIRE(c.texts[0].size == Catch::Approx(1.5f));
    REQUIRE(c.texts[1].size == Catch::Approx(2.25f));
    REQUIRE(c.shapes[1].kind == ShapeKind::Circle);
    REQUIRE(c.shapes[1].filled);
    REQUIRE(c.shapes[2].x1 == 20);
    std::filesystem::remove(path);
}

TEST_CASE("board_io: file versi 1 (tanpa ukuran teks) dimuat dengan default",
          "[io][annotations]") {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_v1.srboard";
    {
        std::ofstream f(path);
        f << "srboard 1\n";
        f << "size 10 10 2\n";
        f << "nets 0\n";
        f << "components 0\n";
        f << "texts 1\n";
        f << "text 3 4 hello world\n";
        f << "shapes 0\n";
    }
    Board b;
    std::string err;
    REQUIRE(loadBoard(path.string(), b, &err));
    REQUIRE(b.texts.size() == 1);
    REQUIRE(b.texts[0].text == "hello world");
    REQUIRE(b.texts[0].size == Catch::Approx(1.0f));
    std::filesystem::remove(path);
}

TEST_CASE("params: file valid dimuat benar (objek params bersarang)", "[params]") {    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_params_valid.json";
    {
        std::ofstream f(path);
        f << R"({
            "params": {
                "maxIter": 60,
                "viaCost": 3.5,
                "bendCost": 1.25,
                "histInc": 0.75,
                "presInit": 0.4,
                "presMult": 2.0,
                "order": "random",
                "orderSeed": 9
            },
            "history": [ { "params": { "maxIter": 1, "order": "hpwl_asc" } } ]
        })";
    }

    std::string err = "belum kosong";
    const RouterParams p = loadParams(path.string(), &err);
    REQUIRE(err.empty());
    REQUIRE(p.maxIter == 60);
    REQUIRE(p.viaCost == Catch::Approx(3.5f));
    REQUIRE(p.bendCost == Catch::Approx(1.25f));
    REQUIRE(p.histInc == Catch::Approx(0.75f));
    REQUIRE(p.presInit == Catch::Approx(0.4f));
    REQUIRE(p.presMult == Catch::Approx(2.0f));
    REQUIRE(p.order == NetOrder::WeightedRandom);
    REQUIRE(p.orderSeed == 9);

    std::filesystem::remove(path);
}

TEST_CASE("params: kunci hilang memakai default dan format datar didukung", "[params]") {
    const RouterParams def;
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_params_partial.json";
    {
        std::ofstream f(path);
        f << R"({"maxIter": 25, "order": "hpwl_asc"})";
    }

    std::string err;
    const RouterParams p = loadParams(path.string(), &err);
    REQUIRE(err.empty());
    REQUIRE(p.maxIter == 25);
    REQUIRE(p.order == NetOrder::HpwlAsc);
    REQUIRE(p.viaCost == def.viaCost);
    REQUIRE(p.bendCost == def.bendCost);
    REQUIRE(p.histInc == def.histInc);
    REQUIRE(p.presInit == def.presInit);
    REQUIRE(p.presMult == def.presMult);
    REQUIRE(p.orderSeed == def.orderSeed);

    std::filesystem::remove(path);
}

TEST_CASE("params: file rusak / tidak ada menghasilkan error jelas, tidak crash", "[params]") {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_params_broken.json";
    {
        std::ofstream f(path);
        f << R"({"params": {"maxIter": 60, "order": })";
    }

    std::string err;
    REQUIRE_NOTHROW(loadParams(path.string(), &err));
    REQUIRE(!err.empty());

    std::filesystem::remove(path);

    err.clear();
    REQUIRE_NOTHROW(loadParams("/tmp/silkroute_params_tidak_ada_12345.json", &err));
    REQUIRE(!err.empty());
}

TEST_CASE("heatmap: pin, bbox, overuse, dan expandBias konsisten", "[ml][heatmap]") {
    Board b;
    b.w = 4;
    b.h = 4;
    b.layers = 1;
    Net n;
    n.name = "N";
    n.pins = {{0, 0}, {3, 3}};
    b.nets = {n};

    const std::vector<float> pin = pinDensityHeatmap(b, 2, 2);
    REQUIRE(pin.size() == 4);
    REQUIRE(pin[0] == Catch::Approx(0.25f)); // pin (0,0), bin 2x2 berisi 4 sel
    REQUIRE(pin[3] == Catch::Approx(0.25f)); // pin (3,3)
    REQUIRE(pin[1] == Catch::Approx(0.f));
    REQUIRE(pin[2] == Catch::Approx(0.f));

    const std::vector<float> bbox = netBboxHeatmap(b, 2, 2);
    REQUIRE(bbox.size() == 4);
    for (float v : bbox) REQUIRE(v == Catch::Approx(1.0f)); // satu net menutupi semua bin

    std::vector<int> usage((size_t)b.w * b.h * b.layers, 0);
    usage[0] = 3; // overuse 2 di sel (0,0)
    const std::vector<float> over = overuseHeatmap(b, usage, 2, 2);
    REQUIRE(over.size() == 4);
    REQUIRE(over[0] == Catch::Approx(0.5f)); // 2 / (4 sel * 1 layer)
    REQUIRE(over[1] == Catch::Approx(0.f));

    const std::vector<float> coarse = {0.1f, 0.2f, 0.3f, 0.4f};
    const std::vector<float> bias = expandBias(b, coarse, 2, 2, 2.0f);
    REQUIRE(bias.size() == (size_t)b.w * b.h * b.layers);
    REQUIRE(bias[0] == Catch::Approx(0.2f));   // bin kiri-atas
    REQUIRE(bias[3] == Catch::Approx(0.4f));   // x=3,y=0 -> bin kanan-atas
    REQUIRE(bias[12] == Catch::Approx(0.6f));  // x=0,y=3 -> bin kiri-bawah
    REQUIRE(bias[15] == Catch::Approx(0.8f));  // bin kanan-bawah
}

TEST_CASE("router: initialHist nol identik dengan tanpa bias", "[ml][router]") {
    RouterParams withBias;
    withBias.maxIter = 8;
    withBias.initialHist.assign((size_t)30 * 20 * 2, 0.f);

    RouterParams without;
    without.maxIter = 8;

    Board b0 = makeRandomBoard(30, 20, 20, 3);
    Board b1 = makeRandomBoard(30, 20, 20, 3);
    Router r0(without);
    Router r1(withBias);
    const RouteStats s0 = r0.route(b0);
    const RouteStats s1 = r1.route(b1);

    REQUIRE(s1.iterations == s0.iterations);
    REQUIRE(s1.overused == s0.overused);
    REQUIRE(s1.routedNets == s0.routedNets);
    REQUIRE(s1.vias == s0.vias);
    REQUIRE(s1.length == s0.length);
    REQUIRE(verify(b1).ok == verify(b0).ok);
}


TEST_CASE("T1 verify: net <2 pin diabaikan, net 2 pin tanpa rute tetap gagal", "[verify][t1]") {
    // (a) board hanya TestPoint (1 pin)
    Board tp;
    tp.w = 10;
    tp.h = 10;
    tp.layers = 2;
    Net t;
    t.name = "TP1";
    t.pins = {{2, 2}};
    t.routed = true;
    tp.nets = {t};
    REQUIRE(verify(tp).ok);

    // (b) board kosong
    Board empty;
    empty.w = 10;
    empty.h = 10;
    empty.layers = 2;
    REQUIRE(verify(empty).ok);

    // (c) campuran: 1 pin + 2 pin yang terhubung
    Board mix;
    mix.w = 10;
    mix.h = 10;
    mix.layers = 2;
    Net one;
    one.name = "ONE";
    one.pins = {{1, 1}};
    one.routed = true;
    Net two;
    two.name = "TWO";
    two.pins = {{2, 2}, {5, 2}};
    two.route = {{2, 2, 0}, {3, 2, 0}, {4, 2, 0}, {5, 2, 0}};
    two.routed = true;
    mix.nets = {one, two};
    REQUIRE(verify(mix).ok);

    // (d) net 2 pin tanpa rute tetap GAGAL
    Board bad;
    bad.w = 10;
    bad.h = 10;
    bad.layers = 2;
    Net unrouted;
    unrouted.name = "U";
    unrouted.pins = {{2, 2}, {5, 2}};
    bad.nets = {unrouted};
    REQUIRE(!verify(bad).ok);
}

TEST_CASE("T1 router: net 1 pin dihitung routed dan verify OK", "[verify][router][t1]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net one;
    one.name = "TP";
    one.pins = {{1, 1}};
    Net two;
    two.name = "N";
    two.pins = {{2, 2}, {6, 2}};
    b.nets = {one, two};

    Router r;
    RouteStats s = r.route(b);
    REQUIRE(s.totalNets == 2);
    REQUIRE(s.routedNets == 2);
    REQUIRE(verify(b).ok);
}

TEST_CASE("T2 router: net locked tidak di-rip-up dan selnya tidak dipakai net lain",
          "[router][t2][lock]") {
    Board b;
    b.w = 21;
    b.h = 11;
    b.layers = 2;

    Net lockedNet;
    lockedNet.name = "LOCK";
    lockedNet.pins = {{2, 5}, {18, 5}};
    for (int x = 2; x <= 18; ++x) lockedNet.route.push_back(GridPt{x, 5, 0});
    lockedNet.locked = true;

    Net other;
    other.name = "OTHER";
    other.pins = {{10, 1}, {10, 9}};
    b.nets = {lockedNet, other};

    const std::vector<GridPt> before = b.nets[0].route;
    Router r;
    RouteStats s = r.route(b);

    REQUIRE(b.nets[0].locked);
    REQUIRE(b.nets[0].route.size() == before.size());
    for (size_t i = 0; i < before.size(); ++i) {
        REQUIRE(b.nets[0].route[i].x == before[i].x);
        REQUIRE(b.nets[0].route[i].y == before[i].y);
        REQUIRE(b.nets[0].route[i].l == before[i].l);
    }
    REQUIRE(s.totalNets == 2);
    REQUIRE(s.routedNets == 2);

    for (const GridPt& c : b.nets[1].route) {
        const bool inLocked = c.l == 0 && c.y == 5 && c.x >= 2 && c.x <= 18;
        REQUIRE(!inLocked);
    }
    REQUIRE(verify(b).ok);
}

TEST_CASE("T2 manual route mengunci net; hapus rute membuka kunci",
          "[commands][t2][lock]") {
    Board b;
    b.w = 20;
    b.h = 15;
    addComponentToBoard(b, makeComponent(ComponentKind::Header, 2, 2, 0, "J1"));
    const int net = findNetIndex(b, "J1.1");
    REQUIRE(net >= 0);

    CommandStack stack;
    auto good = std::make_unique<ManualRouteCommand>(
        b, net, std::vector<GridPt>{{2, 2, 0}, {3, 2, 0}, {3, 3, 0}});
    REQUIRE(stack.execute(std::move(good)));
    REQUIRE(b.nets[net].locked);

    auto clear = std::make_unique<ManualRouteCommand>(
        b, net, std::vector<GridPt>{}, true);
    REQUIRE(stack.execute(std::move(clear)));
    REQUIRE(!b.nets[net].locked);
    REQUIRE(b.nets[net].route.empty());
}

TEST_CASE("T2 board_io menyimpan locked dan file lama tetap termuat",
          "[io][t2][lock]") {
    Board b;
    b.w = 12;
    b.h = 8;
    b.layers = 2;
    Net n;
    n.name = "N";
    n.pins = {{1, 1}, {4, 1}};
    n.route = {{1, 1, 0}, {2, 1, 0}, {3, 1, 0}, {4, 1, 0}};
    n.locked = true;
    b.nets = {n};

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_t2_lock.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));

    Board loaded;
    REQUIRE(loadBoard(path.string(), loaded, &err));
    REQUIRE(loaded.nets.size() == 1);
    REQUIRE(loaded.nets[0].locked);
    REQUIRE(loaded.nets[0].route.size() == n.route.size());
    for (size_t i = 0; i < n.route.size(); ++i) {
        REQUIRE(loaded.nets[0].route[i].x == n.route[i].x);
        REQUIRE(loaded.nets[0].route[i].y == n.route[i].y);
        REQUIRE(loaded.nets[0].route[i].l == n.route[i].l);
    }

    // Simulasikan file .srboard lama: buang baris "locked".
    const std::filesystem::path oldPath =
        std::filesystem::temp_directory_path() / "silkroute_t2_old.srboard";
    {
        std::ifstream in(path);
        std::ofstream out(oldPath);
        std::string line;
        while (std::getline(in, line)) {
            if (line.compare(0, 7, "locked ") == 0) continue;
            out << line << '\n';
        }
    }
    Board oldLoaded;
    REQUIRE(loadBoard(oldPath.string(), oldLoaded, &err));
    REQUIRE(oldLoaded.nets.size() == 1);
    REQUIRE(!oldLoaded.nets[0].locked);

    std::filesystem::remove(path);
    std::filesystem::remove(oldPath);
}

TEST_CASE("T3 router: laporan per-net untuk board terkurung", "[router][t3][failure]") {
    Board b;
    b.w = 11;
    b.h = 11;
    b.layers = 2;

    Net target;
    target.name = "TARGET";
    target.pins = {{5, 5}, {1, 1}};   // satu di dalam ring, satu di luar

    Net wall;
    wall.name = "WALL";
    for (int x = 3; x <= 7; ++x) {
        wall.pins.push_back(Pin{x, 3});
        wall.pins.push_back(Pin{x, 7});
    }
    for (int y = 4; y <= 6; ++y) {
        wall.pins.push_back(Pin{3, y});
        wall.pins.push_back(Pin{7, y});
    }
    b.nets = {target, wall};

    Router r;
    RouteStats s = r.route(b);
    REQUIRE(!s.ok);

    bool found = false;
    for (const NetFailure& f : s.failures) {
        if (f.net == 0) {
            found = true;
            REQUIRE(f.reason == "no path (blocked)");
        }
    }
    REQUIRE(found);
}

TEST_CASE("T3 router: board sukses tidak punya failure", "[router][t3][failure]") {
    Board b;
    b.w = 12;
    b.h = 8;
    b.layers = 2;
    Net a;
    a.name = "A";
    a.pins = {{1, 1}, {1, 6}};
    Net c;
    c.name = "B";
    c.pins = {{10, 1}, {10, 6}};
    b.nets = {a, c};

    Router r;
    RouteStats s = r.route(b);
    REQUIRE(s.ok);
    REQUIRE(s.failures.empty());
}

TEST_CASE("T3 verify melaporkan indeks net yang gagal", "[verify][t3]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net a;
    a.name = "A";
    a.pins = {{1, 1}, {5, 1}};
    a.route = {{1, 1, 0}, {2, 1, 0}, {3, 1, 0}, {4, 1, 0}, {5, 1, 0}};
    a.routed = true;
    Net c = a;
    c.name = "B";
    b.nets = {a, c};

    const VerifyResult vr = verify(b);
    REQUIRE(!vr.ok);
    REQUIRE(vr.netIndex >= 0);
}

TEST_CASE("T4 komponen: sentuhan tepi bukan tumpang tindih", "[components][t4][overlap]") {
    Board b;
    b.w = 30;
    b.h = 20;
    addComponentToBoard(b, makeComponent(ComponentKind::Lcd, 2, 2, 0, "U1"));

    Component touch = makeComponent(ComponentKind::Lcd, 10, 2, 0, "U2");
    REQUIRE(!componentOverlaps(b, touch));
    REQUIRE(!componentOverlaps(b, touch, 0));
}

TEST_CASE("T4 komponen: badan beririsan satu sel terdeteksi", "[components][t4][overlap]") {
    Board b;
    b.w = 30;
    b.h = 20;
    addComponentToBoard(b, makeComponent(ComponentKind::Lcd, 2, 2, 0, "U1"));

    Component overlap = makeComponent(ComponentKind::Lcd, 9, 2, 0, "U2");
    REQUIRE(componentOverlaps(b, overlap));
    REQUIRE(componentOverlapRef(b, overlap) == "U1");
}

TEST_CASE("T4 komponen: perintah tambah/pindah menolak tumpang tindih",
          "[components][t4][overlap]") {
    Board b;
    b.w = 30;
    b.h = 20;
    addComponentToBoard(b, makeComponent(ComponentKind::Lcd, 2, 2, 0, "U1"));

    CommandStack stack;
    auto add = std::make_unique<AddComponentCommand>(b, ComponentKind::Lcd, 5, 3, 0, "U2");
    REQUIRE(!add->valid());
    REQUIRE(!stack.execute(std::move(add)));

    const int moved = addComponentToBoard(
        b, makeComponent(ComponentKind::Lcd, 20, 10, 0, "U2"));
    auto move = std::make_unique<MoveComponentCommand>(b, moved, 5, 3);
    REQUIRE(!move->valid());
    REQUIRE(!stack.execute(std::move(move)));
}

TEST_CASE("T4 template: tidak ada komponen yang bertumpuk", "[templates][t4][overlap]") {
    for (const TemplateInfo& info : boardTemplates()) {
        Board b = makeTemplateBoard(info.kind);
        for (int i = 0; i < (int)b.components.size(); ++i) {
            REQUIRE(!componentOverlaps(b, b.components[i], i));
        }
    }
}

TEST_CASE("T5 kapasitas: board besar diperingatkan, template tidak", "[t5][capacity]") {
    const Board large = makeRandomBoard(100, 70, 150, 7);
    REQUIRE(!capacityWarning(large).empty());

    const Board mid = makeRandomBoard(60, 40, 60, 3);
    REQUIRE(capacityWarning(mid).empty());

    for (const TemplateInfo& info : boardTemplates()) {
        const Board b = makeTemplateBoard(info.kind);
        REQUIRE(capacityWarning(b).empty());
    }
}

TEST_CASE("T5 kapasitas: ambang net multi-pin dan luas x net", "[t5][capacity]") {
    Board many;
    many.w = 10;
    many.h = 10;
    for (int i = 0; i <= kCapacityMultiPinNets; ++i) {
        Net n;
        n.name = "N" + std::to_string(i);
        n.pins = {{0, 0}, {1, 1}};
        many.nets.push_back(n);
    }
    REQUIRE(!capacityWarning(many).empty());

    Board wide;
    wide.w = 1000;
    wide.h = 1000;
    wide.nets.push_back(Net{});
    REQUIRE((long long)wide.w * wide.h * (long long)wide.nets.size() >
            kCapacityWorkLimit);
    REQUIRE(!capacityWarning(wide).empty());
}

TEST_CASE("generator: parameter layers dihormati, default 2", "[generator][capacity]") {
    REQUIRE(makeRandomBoard(20, 15, 10, 5).layers == 2);
    REQUIRE(makeRandomBoard(20, 15, 10, 5, 0).layers == 2);
    Board four = makeRandomBoard(20, 15, 10, 5, 4);
    REQUIRE(four.layers == 4);
}

TEST_CASE("large 4-layer: LULUS dengan overuse 0", "[capacity][large]") {
    Board b = makeRandomBoard(100, 70, 150, 7, 4);
    REQUIRE(b.layers == 4);
    Router r;
    RouteStats s = r.route(b);
    REQUIRE(s.routedNets == s.totalNets);
    REQUIRE(s.overused == 0);
    REQUIRE(s.ok);
    REQUIRE(verify(b).ok);
}

TEST_CASE("T6 integrasi: manual lock bertahan saat auto-route dan save/load",
          "[t6][integration][lock]") {
    Board flow;
    flow.w = 30;
    flow.h = 20;
    flow.layers = 2;
    CommandStack fs;
    REQUIRE(fs.execute(std::make_unique<AddComponentCommand>(
        flow, ComponentKind::Resistor, 2, 2, 0, "R1")));
    REQUIRE(fs.execute(std::make_unique<AddComponentCommand>(
        flow, ComponentKind::Resistor, 10, 10, 0, "R2")));
    REQUIRE(fs.execute(std::make_unique<SetComponentPinNetCommand>(flow, 0, 1, "R1.1")));
    REQUIRE(fs.execute(std::make_unique<SetComponentPinNetCommand>(flow, 1, 1, "R2.1")));

    const int net = findNetIndex(flow, "R1.1");
    REQUIRE(net >= 0);
    const ManualRouteResult res =
        buildManualRoute(flow, net, std::vector<GridPt>{{2, 2, 0}, {4, 2, 0}});
    REQUIRE(res.ok);
    REQUIRE(fs.execute(std::make_unique<ManualRouteCommand>(flow, net, res.cells, true)));
    REQUIRE(flow.nets[net].locked);

    const std::vector<GridPt> manual = flow.nets[net].route;
    Router r;
    RouteStats s = r.route(flow);
    REQUIRE(s.ok);
    REQUIRE(flow.nets[net].locked);
    REQUIRE(flow.nets[net].route.size() == manual.size());
    for (size_t i = 0; i < manual.size(); ++i) {
        REQUIRE(flow.nets[net].route[i].x == manual[i].x);
        REQUIRE(flow.nets[net].route[i].y == manual[i].y);
        REQUIRE(flow.nets[net].route[i].l == manual[i].l);
    }
    REQUIRE(verify(flow).ok);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_t6.srboard";
    std::string err;
    REQUIRE(saveBoard(flow, path.string(), &err));
    Board loaded;
    REQUIRE(loadBoard(path.string(), loaded, &err));
    REQUIRE(loaded.nets.size() == flow.nets.size());
    REQUIRE(loaded.nets[net].locked);
    REQUIRE(verify(loaded).ok);
    std::filesystem::remove(path);
}

TEST_CASE("komponen: kind baru punya pin unik dan masuk board", "[components][kinds]") {
    const ComponentKind kinds[] = {
        ComponentKind::Inductor, ComponentKind::Crystal, ComponentKind::Switch,
        ComponentKind::Diode, ComponentKind::Transistor, ComponentKind::Dip8,
        ComponentKind::Regulator};
    for (ComponentKind k : kinds) {
        Board b;
        b.w = 24;
        b.h = 24;
        b.layers = 2;
        const Component c = makeComponent(k, 4, 4, 0, nextComponentRef(b, k));
        REQUIRE(componentPinCount(c) >= 2);
        REQUIRE(componentFitsBoard(b, c));
        std::vector<std::pair<int, int>> seen;
        for (int i = 0; i < componentPinCount(c); ++i) {
            const GridPt p = componentPinWorld(c, i);
            for (const auto& q : seen)
                REQUIRE(!(q.first == p.x && q.second == p.y));
            seen.push_back({p.x, p.y});
        }
        const size_t netsBefore = b.nets.size();
        addComponentToBoard(b, c);
        REQUIRE(b.components.size() == 1);
        REQUIRE(b.nets.size() == netsBefore + (size_t)componentPinCount(c));
    }
    REQUIRE(std::string(componentKindDisplayName(ComponentKind::Dip8)) == "IC DIP-8");
}

TEST_CASE("komponen: ref unik global untuk prefix yang sama", "[components][kinds]") {
    Board b;
    b.w = 40;
    b.h = 30;
    int x = 2;
    auto add = [&](ComponentKind k) {
        const std::string ref = nextComponentRef(b, k);
        addComponentToBoard(b, makeComponent(k, x, 2, 0, ref));
        x += 6;
        return ref;
    };
    REQUIRE(add(ComponentKind::Led) == "D1");
    REQUIRE(add(ComponentKind::Diode) == "D2");
    REQUIRE(add(ComponentKind::Lcd) == "U1");
    REQUIRE(add(ComponentKind::Dip8) == "U2");
    REQUIRE(add(ComponentKind::Switch) == "SW1");
    REQUIRE(add(ComponentKind::Regulator) == "VR1");
}

TEST_CASE("komponen: DIP8 8 pin dan rotasi tetap unik", "[components][kinds]") {
    const Component c = makeComponent(ComponentKind::Dip8, 5, 5, 90, "U1");
    REQUIRE(componentPinCount(c) == 8);
    REQUIRE(componentPinWorld(c, 0).x == 5);
    REQUIRE(componentPinWorld(c, 0).y == 5); // pin 1 = origin
    std::vector<std::pair<int, int>> seen;
    for (int i = 0; i < 8; ++i) {
        const GridPt p = componentPinWorld(c, i);
        for (const auto& q : seen)
            REQUIRE(!(q.first == p.x && q.second == p.y));
        seen.push_back({p.x, p.y});
    }
}

TEST_CASE("komponen: pin IC bisa digabung ke net komponen lain", "[components][kinds]") {
    Board b;
    b.w = 40;
    b.h = 30;
    addComponentToBoard(b, makeComponent(ComponentKind::Resistor, 2, 2, 0, "R1"));
    const int dip = addComponentToBoard(b,
                                        makeComponent(ComponentKind::Dip8, 12, 5, 0, "U1"));
    REQUIRE(componentPinCount(b.components[dip]) == 8);

    CommandStack stack;
    auto cmd = std::make_unique<SetComponentPinNetCommand>(b, dip, 4, "R1.1");
    REQUIRE(cmd->valid());
    REQUIRE(stack.execute(std::move(cmd)));
    const int net = findNetIndex(b, "R1.1");
    REQUIRE(net >= 0);
    REQUIRE(b.nets[net].pins.size() == 2);
    REQUIRE(b.components[dip].netNames[4] == "R1.1");
    REQUIRE(stack.undo());
    REQUIRE(b.nets[findNetIndex(b, "R1.1")].pins.size() == 1);
}

TEST_CASE("board_io: round-trip komponen kind baru", "[components][io][kinds]") {
    Board b;
    b.w = 40;
    b.h = 30;
    b.layers = 2;
    addComponentToBoard(b, makeComponent(ComponentKind::Transistor, 2, 2, 0, "Q1"));
    addComponentToBoard(b, makeComponent(ComponentKind::Regulator, 10, 2, 0, "VR1"));
    addComponentToBoard(b, makeComponent(ComponentKind::Dip8, 20, 8, 90, "U1"));

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_kinds.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));
    Board loaded;
    REQUIRE(loadBoard(path.string(), loaded, &err));
    REQUIRE(loaded.components.size() == b.components.size());
    for (size_t i = 0; i < b.components.size(); ++i) {
        REQUIRE(loaded.components[i].kind == b.components[i].kind);
        REQUIRE(loaded.components[i].ref == b.components[i].ref);
        REQUIRE(loaded.components[i].netNames == b.components[i].netNames);
    }
    std::filesystem::remove(path);
}

TEST_CASE("DRC: clearance dan lebar jalur nyata", "[drc]") {
    Board b;
    b.w = 10;
    b.h = 10;
    b.layers = 2;
    Net a;
    a.name = "A";
    a.pins = {{1, 1}};
    a.route = {{1, 1, 0}, {2, 1, 0}};
    a.routed = true;
    Net c;
    c.name = "B";
    c.pins = {{1, 2}};
    c.route = {{1, 2, 0}, {2, 2, 0}};
    c.routed = true;
    b.nets = {a, c};

    b.rules = {1, 0};
    DrcResult r = runDrc(b);
    REQUIRE(r.ok);

    b.rules = {1, 1};
    r = runDrc(b);
    REQUIRE(!r.ok);
    REQUIRE(r.violationCount > 0);

    b.rules = {2, 0};
    r = runDrc(b);
    REQUIRE(!r.ok);

    b.rules = {1, 0};
    b.nets[1].route.push_back({2, 1, 0});
    r = runDrc(b);
    REQUIRE(!r.ok);
}

TEST_CASE("board_io: design rules tersimpan", "[io][drc]") {
    Board b;
    b.w = 12;
    b.h = 10;
    b.layers = 4;
    b.rules = {2, 1};
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_rules.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));
    Board loaded;
    REQUIRE(loadBoard(path.string(), loaded, &err));
    REQUIRE(loaded.rules.trackWidth == 2);
    REQUIRE(loaded.rules.clearance == 1);
    REQUIRE(loaded.layers == 4);
    std::filesystem::remove(path);
}

TEST_CASE("board_io: warna per-net tersimpan (srboard v4)", "[io][color]") {
    Board b;
    b.w = 12;
    b.h = 10;
    b.layers = 2;
    Net n;
    n.name = "SIG";
    n.pins = {{1, 1}, {5, 1}};
    n.hasColor = true;
    n.color[0] = 0.25f;
    n.color[1] = 0.50f;
    n.color[2] = 0.75f;
    b.nets.push_back(n);
    Net m;
    m.name = "GND";
    m.pins = {{1, 3}};
    b.nets.push_back(m);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "silkroute_color.srboard";
    std::string err;
    REQUIRE(saveBoard(b, path.string(), &err));
    Board loaded;
    REQUIRE(loadBoard(path.string(), loaded, &err));
    REQUIRE(loaded.nets.size() == 2);
    REQUIRE(loaded.nets[0].hasColor);
    REQUIRE(loaded.nets[0].color[0] == Catch::Approx(0.25f).margin(0.01f));
    REQUIRE(loaded.nets[0].color[1] == Catch::Approx(0.50f).margin(0.01f));
    REQUIRE(loaded.nets[0].color[2] == Catch::Approx(0.75f).margin(0.01f));
    REQUIRE(!loaded.nets[1].hasColor);
    std::filesystem::remove(path);
}

TEST_CASE("clearAutoRoutes: hapus rute auto, pertahankan manual", "[route][undo]") {
    Board b;
    b.w = 12;
    b.h = 10;
    b.layers = 2;
    Net autoNet;
    autoNet.name = "AUTO";
    autoNet.pins = {{1, 1}, {5, 1}};
    autoNet.route = {{1, 1, 0}, {2, 1, 0}, {5, 1, 0}};
    autoNet.routed = true;
    b.nets.push_back(autoNet);
    Net manual;
    manual.name = "MANUAL";
    manual.pins = {{1, 3}, {5, 3}};
    manual.route = {{1, 3, 0}, {3, 3, 0}};
    manual.routed = true;
    manual.locked = true;
    b.nets.push_back(manual);

    const int cleared = clearAutoRoutes(b);
    REQUIRE(cleared == 1);
    REQUIRE(b.nets[0].route.empty());
    REQUIRE(!b.nets[0].routed);
    REQUIRE(b.nets[1].route.size() == 2);
    REQUIRE(b.nets[1].routed);
    REQUIRE(b.nets[1].locked);
}
