#pragma once
// Model komponen sederhana: spec pin, penempatan, dan sinkronisasi ke net.
// Header-only agar mudah dipakai core, test, dan GUI tanpa dependensi GUI.
#include <cctype>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/board.hpp"

namespace sr {

struct ComponentPinSpec {
    int dx = 0, dy = 0;
    const char* name = "";
};

struct ComponentSpec {
    const char* label = "";
    const char* prefix = "";
    int bodyW = 1, bodyH = 1;
    std::vector<ComponentPinSpec> pins;
    const char* display = nullptr; // nama UI; label tetap dipakai di file
};

inline constexpr int kComponentKindCount = (int)ComponentKind::Count;

inline const ComponentSpec& componentSpec(ComponentKind kind) {
    static const ComponentSpec specs[kComponentKindCount] = {
        {"Resistor", "R", 3, 1, {{0, 0, "1"}, {2, 0, "2"}}},
        {"Kapasitor", "C", 3, 1, {{0, 0, "1"}, {2, 0, "2"}}},
        {"LED", "D", 3, 1, {{0, 0, "A"}, {2, 0, "K"}}},
        {"LCD", "U", 8, 3, {{1, 0, "VCC"}, {3, 0, "GND"}, {5, 0, "SDA"}, {7, 0, "SCL"}}},
        {"Header", "J", 4, 1, {{0, 0, "1"}, {1, 0, "2"}, {2, 0, "3"}, {3, 0, "4"}}},
        {"TestPoint", "TP", 1, 1, {{0, 0, "1"}}},
        {"Induktor", "L", 3, 1, {{0, 0, "1"}, {2, 0, "2"}}},
        {"Kristal", "Y", 3, 1, {{0, 0, "1"}, {2, 0, "2"}}},
        {"Saklar", "SW", 3, 2, {{0, 2, "1"}, {2, 2, "2"}}},
        {"Dioda", "D", 3, 1, {{0, 0, "A"}, {2, 0, "K"}}},
        {"Transistor", "Q", 3, 2,
         {{0, 2, "E"}, {1, 2, "B"}, {2, 2, "C"}}},
        {"DIP8",
         "U",
         4,
         4,
         {{0, 0, "1"},
          {0, 1, "2"},
          {0, 2, "3"},
          {0, 3, "4"},
          {3, 3, "5"},
          {3, 2, "6"},
          {3, 1, "7"},
          {3, 0, "8"}},
         "IC DIP-8"},
        {"Regulator",
         "VR",
         3,
         2,
         {{0, 2, "IN"}, {1, 2, "GND"}, {2, 2, "OUT"}}},
    };
    const int i = (int)kind;
    return specs[(i >= 0 && i < kComponentKindCount) ? i : 0];
}

inline const char* componentKindName(ComponentKind kind) {
    return componentSpec(kind).label;
}

inline const char* componentKindDisplayName(ComponentKind kind) {
    const ComponentSpec& s = componentSpec(kind);
    return s.display ? s.display : s.label;
}

inline bool componentKindFromName(const std::string& name, ComponentKind& out) {
    for (int i = 0; i < kComponentKindCount; ++i) {
        if (name == componentSpec((ComponentKind)i).label) {
            out = (ComponentKind)i;
            return true;
        }
    }
    return false;
}

inline int componentPinCount(const Component& c) {
    return (int)componentSpec(c.kind).pins.size();
}

inline void rotateOffset(int rotation, int dx, int dy, int& ox, int& oy) {
    switch (((rotation % 360) + 360) % 360) {
        case 90:  ox = -dy; oy = dx;  break;
        case 180: ox = -dx; oy = -dy; break;
        case 270: ox = dy;  oy = -dx; break;
        default:  ox = dx;  oy = dy;  break;
    }
}

inline GridPt componentPinWorld(const Component& c, int pinIndex) {
    const ComponentSpec& spec = componentSpec(c.kind);
    GridPt p{c.x, c.y, 0};
    if (pinIndex >= 0 && pinIndex < (int)spec.pins.size()) {
        int ox = 0, oy = 0;
        rotateOffset(c.rotation, spec.pins[pinIndex].dx, spec.pins[pinIndex].dy, ox, oy);
        p.x += ox;
        p.y += oy;
    }
    return p;
}

inline void componentBodyRect(const Component& c, int& x0, int& y0, int& x1, int& y1) {
    const ComponentSpec& spec = componentSpec(c.kind);
    const int cx[4] = {0, spec.bodyW, spec.bodyW, 0};
    const int cy[4] = {0, 0, spec.bodyH, spec.bodyH};
    x0 = y0 = 1000000000;
    x1 = y1 = -1000000000;
    for (int i = 0; i < 4; ++i) {
        int ox = 0, oy = 0;
        rotateOffset(c.rotation, cx[i], cy[i], ox, oy);
        const int px = c.x + ox, py = c.y + oy;
        if (px < x0) x0 = px;
        if (py < y0) y0 = py;
        if (px > x1) x1 = px;
        if (py > y1) y1 = py;
    }
}

inline int findNetIndex(const Board& b, const std::string& name) {
    for (int i = 0; i < (int)b.nets.size(); ++i)
        if (b.nets[i].name == name) return i;
    return -1;
}

inline int getOrCreateNet(Board& b, const std::string& name) {
    const int i = findNetIndex(b, name);
    if (i >= 0) return i;
    Net n;
    n.name = name;
    b.nets.push_back(std::move(n));
    return (int)b.nets.size() - 1;
}

inline std::string nextComponentRef(const Board& b, ComponentKind kind) {
    const ComponentSpec& spec = componentSpec(kind);
    const std::string prefix = spec.prefix;
    int maxN = 0;
    // Scan semua komponen, bukan hanya kind yang sama: beberapa kind berbagi
    // prefix (LED/Dioda = "D", LCD/DIP8 = "U") sehingga ref harus unik global.
    for (const Component& c : b.components) {
        if (c.ref.size() <= prefix.size()) continue;
        if (c.ref.compare(0, prefix.size(), prefix) != 0) continue;
        if (!std::isdigit((unsigned char)c.ref[prefix.size()])) continue;
        const int n = std::atoi(c.ref.c_str() + prefix.size());
        if (n > maxN) maxN = n;
    }
    return prefix + std::to_string(maxN + 1);
}

inline Component makeComponent(ComponentKind kind, int x, int y, int rotation,
                               std::string ref) {
    Component c;
    c.kind = kind;
    c.x = x;
    c.y = y;
    c.rotation = ((rotation % 360) + 360) % 360;
    c.ref = std::move(ref);
    const ComponentSpec& spec = componentSpec(kind);
    c.netNames.reserve(spec.pins.size());
    for (const ComponentPinSpec& p : spec.pins)
        c.netNames.push_back(c.ref + "." + p.name);
    return c;
}

inline bool pointBlockedByPin(const Board& b, int x, int y) {
    for (const Net& n : b.nets)
        for (const Pin& p : n.pins)
            if (p.x == x && p.y == y) return true;
    return false;
}

inline bool componentFitsBoard(const Board& b, const Component& c) {
    for (int i = 0; i < componentPinCount(c); ++i) {
        const GridPt p = componentPinWorld(c, i);
        if (p.x < 0 || p.y < 0 || p.x >= b.w || p.y >= b.h) return false;
    }
    int x0, y0, x1, y1;
    componentBodyRect(c, x0, y0, x1, y1);
    return x0 >= 0 && y0 >= 0 && x1 <= b.w && y1 <= b.h;
}

// True bila badan komponen c beririsan dengan badan komponen lain, atau salah
// satu pin c jatuh tepat di sel pin komponen lain. Sentuhan tepi saja bukan
// tumpang tindih. ignoreIndex dipakai saat memindahkan/memutar komponen sendiri.
inline std::string componentOverlapRef(const Board& b, const Component& c,
                                       int ignoreIndex = -1) {
    int x0, y0, x1, y1;
    componentBodyRect(c, x0, y0, x1, y1);

    std::vector<GridPt> pins;
    for (int i = 0; i < componentPinCount(c); ++i)
        pins.push_back(componentPinWorld(c, i));

    for (int j = 0; j < (int)b.components.size(); ++j) {
        if (j == ignoreIndex) continue;
        const Component& o = b.components[j];
        int ox0, oy0, ox1, oy1;
        componentBodyRect(o, ox0, oy0, ox1, oy1);
        if (x0 < ox1 && x1 > ox0 && y0 < oy1 && y1 > oy0) return o.ref;
        for (int k = 0; k < componentPinCount(o); ++k) {
            const GridPt q = componentPinWorld(o, k);
            for (const GridPt& p : pins)
                if (p.x == q.x && p.y == q.y) return o.ref;
        }
    }
    return {};
}

inline bool componentOverlaps(const Board& b, const Component& c, int ignoreIndex = -1) {
    return !componentOverlapRef(b, c, ignoreIndex).empty();
}

inline int addComponentToBoard(Board& b, const Component& c) {
    Component copy = c;
    if (copy.id == 0) {
        int maxId = 0;
        for (const Component& other : b.components)
            if (other.id > maxId) maxId = other.id;
        copy.id = maxId + 1;
    }
    const int pinCount = componentPinCount(copy);
    for (int i = 0; i < pinCount; ++i) {
        const GridPt p = componentPinWorld(copy, i);
        const int ni = getOrCreateNet(b, copy.netNames[i]);
        b.nets[ni].pins.push_back(Pin{p.x, p.y});
    }
    b.components.push_back(std::move(copy));
    return (int)b.components.size() - 1;
}

inline void removeComponentFromBoard(Board& b, int componentIndex) {
    if (componentIndex < 0 || componentIndex >= (int)b.components.size()) return;
    const Component c = b.components[componentIndex];
    const int pinCount = componentPinCount(c);
    for (int i = 0; i < pinCount; ++i) {
        const GridPt p = componentPinWorld(c, i);
        const int ni = findNetIndex(b, c.netNames[i]);
        if (ni < 0) continue;
        std::vector<Pin>& pins = b.nets[ni].pins;
        for (size_t k = 0; k < pins.size(); ++k) {
            if (pins[k].x == p.x && pins[k].y == p.y) {
                pins.erase(pins.begin() + (long)k);
                break;
            }
        }
        if (pins.empty()) b.nets.erase(b.nets.begin() + ni);
    }
    b.components.erase(b.components.begin() + componentIndex);
}

inline void movePinInNet(Board& b, const std::string& netName,
                         int oldX, int oldY, int newX, int newY) {
    const int ni = findNetIndex(b, netName);
    if (ni < 0) return;
    for (Pin& p : b.nets[ni].pins) {
        if (p.x == oldX && p.y == oldY) {
            p.x = newX;
            p.y = newY;
            // Pin pindah => rute lama tidak valid lagi; lepas juga kuncinya.
            b.nets[ni].route.clear();
            b.nets[ni].routed = false;
            b.nets[ni].locked = false;
            return;
        }
    }
}

} // namespace sr
