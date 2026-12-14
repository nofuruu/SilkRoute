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
    bool locked = false;          // rute manual: jangan ditimpa auto-route
    bool hasColor = false;        // warna jalur khusus per-net (false = warna layer)
    float color[3] = {0.0f, 0.0f, 0.0f};
};

enum class ComponentKind {
    Resistor,
    Capacitor,
    Led,
    Lcd,
    Header,
    TestPoint,
    Inductor,
    Crystal,
    Switch,
    Diode,
    Transistor,
    Dip8,
    Regulator,
    Count // sentinel, bukan komponen
};

struct Component {
    int id = 0;
    ComponentKind kind = ComponentKind::Resistor;
    std::string ref;                 // R1, C2, U3, ...
    int x = 0, y = 0;                // origin (grid)
    int rotation = 0;                // 0, 90, 180, 270
    std::vector<std::string> netNames; // satu per pin, urut sesuai spec
};

// Anotasi bebas di atas board: teks (label, silkscreen) dan geometri.
enum class ShapeKind { Rect, Circle, Line };

struct BoardText {
    int x = 0, y = 0;                // posisi kiri-atas dalam grid
    std::string text;
    float size = 1.0f;               // tinggi huruf dalam sel grid
};

struct BoardShape {
    ShapeKind kind = ShapeKind::Rect;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool filled = false;
};

struct DesignRules {
    int trackWidth = 1;   // lebar tembaga dalam sel grid
    int clearance = 0;    // jarak minimum antar-net dalam sel grid
};

struct Board {
    int w = 0, h = 0;
    int layers = 2;
    DesignRules rules;
    std::vector<Net> nets;
    std::vector<Component> components;
    std::vector<BoardText> texts;
    std::vector<BoardShape> shapes;
};

// Ambang kapasitas diturunkan dari benchmark: mid-b (60x40, 60 net) masih
// LULUS, sedangkan large (100x70, 150 net) GAGAL dengan overuse 414. Batas
// dipilih di antara keduanya agar board yang berisiko diberi peringatan lebih
// awal tanpa mengganggu template kecil.
inline constexpr int kCapacityMultiPinNets = 80;
inline constexpr long long kCapacityWorkLimit = 500000;  // w*h*nets

// Kembalikan pesan peringatan bila board melampaui kapasitas aman; kosong bila
// masih dalam batas. Hanya informasi UI, tidak mengubah perilaku router.
inline std::string capacityWarning(const Board& b) {
    int multi = 0;
    for (const Net& n : b.nets)
        if (n.pins.size() >= 2) ++multi;
    const long long work = (long long)b.w * b.h * (long long)b.nets.size();
    if (multi <= kCapacityMultiPinNets && work <= kCapacityWorkLimit) return {};
    return "Large board: " + std::to_string(multi) + " multi-pin nets, " +
           std::to_string(work) + " cell-nets. Routing may be slow or fail; " +
           "use Fast mode.";
}

// Hapus semua rute hasil auto-route (net tidak locked). Rute manual yang
// dikunci dipertahankan karena sengaja dibuat pengguna. Mengembalikan jumlah
// net yang dibersihkan.
inline int clearAutoRoutes(Board& b) {
    int cleared = 0;
    for (Net& n : b.nets) {
        if (n.locked) continue;
        if (!n.route.empty() || n.routed) {
            n.route.clear();
            n.routed = false;
            ++cleared;
        }
    }
    return cleared;
}

} // namespace sr
