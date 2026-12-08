#pragma once
// Struktur data inti Silkroute. Koordinat dalam satuan grid (1 grid = mis. 0.5 mm).
#include <string>
#include <vector>

namespace sr {

struct GridPt { int x, y, l; };   // l = indeks layer (0 = top, 1 = bottom)
struct Pin    { int x, y; };      // pad through-hole: menempati semua layer

struct Net {
    std::string name;
    std::vector<Pin>    pins;
    std::vector<GridPt> route;    // hasil routing: sel-sel grid tembaga milik net ini
    bool routed = false;
};

enum class ComponentKind { Resistor, Capacitor, Led, Lcd, Header, TestPoint };

struct Component {
    int id = 0;
    ComponentKind kind = ComponentKind::Resistor;
    std::string ref;                 // R1, C2, U3, ...
    int x = 0, y = 0;                // origin (grid)
    int rotation = 0;                // 0, 90, 180, 270
    std::vector<std::string> netNames; // satu per pin, urut sesuai spec
};

struct Board {
    int w = 0, h = 0;
    int layers = 2;
    std::vector<Net> nets;
    std::vector<Component> components;
};

} // namespace sr
