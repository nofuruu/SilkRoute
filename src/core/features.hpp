#pragma once
// Fitur ringkas board untuk dataset ML. Header-only, tanpa dependensi GUI.
#include "core/board.hpp"

#include <algorithm>

namespace sr {

// Fitur deterministik: hanya bergantung pada w/h/layers dan posisi pin.
struct BoardFeatures {
    int    w = 0, h = 0, layers = 0;
    int    netCount = 0;
    int    pinCount = 0;
    double avgPinsPerNet = 0.0;
    double avgHpwl = 0.0;      // rata-rata HPWL (Manhattan bounding box) per net
    double maxHpwl = 0.0;
    double pinDensity = 0.0;   // pinCount / (w*h)
    double longNetRatio = 0.0; // fraksi net dengan HPWL > 0.5*(w+h)
};

// HPWL satu net: (maxX-minX) + (maxY-minY) dari seluruh pin.
inline int netHpwl(const Net& n) {
    if (n.pins.empty()) return 0;
    int minX = n.pins[0].x, maxX = n.pins[0].x;
    int minY = n.pins[0].y, maxY = n.pins[0].y;
    for (const Pin& p : n.pins) {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    return (maxX - minX) + (maxY - minY);
}

inline BoardFeatures extractFeatures(const Board& b) {
    BoardFeatures f;
    f.w = b.w;
    f.h = b.h;
    f.layers = b.layers;
    f.netCount = (int)b.nets.size();

    long long hpwlSum = 0;
    int longNets = 0;
    const double longThresh = 0.5 * (b.w + b.h);
    for (const Net& n : b.nets) {
        f.pinCount += (int)n.pins.size();
        const int hp = netHpwl(n);
        hpwlSum += hp;
        if (hp > f.maxHpwl) f.maxHpwl = hp;
        if (hp > longThresh) ++longNets;
    }

    if (f.netCount > 0) {
        f.avgPinsPerNet = (double)f.pinCount / f.netCount;
        f.avgHpwl = (double)hpwlSum / f.netCount;
        f.longNetRatio = (double)longNets / f.netCount;
    }
    const double area = (double)b.w * b.h;
    f.pinDensity = area > 0.0 ? (double)f.pinCount / area : 0.0;
    return f;
}

} // namespace sr
