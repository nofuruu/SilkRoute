#pragma once
// Template board siap pakai untuk layar awal (pilih PCB apa yang mau dibuat).
// Header-only, bebas GUI, sehingga bisa dipakai juga oleh test/CLI.
#include <initializer_list>
#include <string>
#include <vector>

#include "core/board.hpp"
#include "core/components/component.hpp"

namespace sr {

enum class BoardTemplate { Blank, SensorNode };

struct TemplateInfo {
    BoardTemplate kind;
    const char* name;
    const char* desc;
    int w, h;
};

inline const std::vector<TemplateInfo>& boardTemplates() {
    static const std::vector<TemplateInfo> infos = {
        {BoardTemplate::Blank, "Kosong", "Board kosong, atur ukuran sendiri", 100, 70},
        {BoardTemplate::SensorNode, "Sensor Node", "Header, LCD, RC, test point", 40, 30},
    };
    return infos;
}

namespace detail {

inline void place(Board& b, ComponentKind kind, int x, int y, int rot, const char* ref,
                  std::initializer_list<const char*> nets) {
    Component c = makeComponent(kind, x, y, rot, ref);
    if ((int)nets.size() == componentPinCount(c)) c.netNames.assign(nets.begin(), nets.end());
    addComponentToBoard(b, c);
}

} // namespace detail

inline Board makeTemplateBoard(BoardTemplate kind, int blankW = 100, int blankH = 70) {
    Board b;
    switch (kind) {
        case BoardTemplate::SensorNode:    b.w = 40; b.h = 30; break;
        default:                           b.w = blankW; b.h = blankH; break;
    }
    if (b.w <= 0) b.w = 1;
    if (b.h <= 0) b.h = 1;
    b.layers = 2;

    switch (kind) {
        case BoardTemplate::SensorNode:
            detail::place(b, ComponentKind::Header, 3, 2, 0, "J1", {"VCC", "GND", "SDA", "SCL"});
            detail::place(b, ComponentKind::Lcd, 12, 10, 0, "U1", {"VCC", "GND", "SDA", "SCL"});
            detail::place(b, ComponentKind::Resistor, 4, 18, 0, "R1", {"VCC", "SIG"});
            detail::place(b, ComponentKind::Led, 10, 18, 0, "D1", {"SIG", "GND"});
            detail::place(b, ComponentKind::Capacitor, 22, 18, 0, "C1", {"VCC", "GND"});
            detail::place(b, ComponentKind::TestPoint, 34, 20, 0, "TP1", {"SIG"});
            b.texts.push_back(BoardText{12, 6, "SENSOR NODE"});
            break;
        default:
            break;
    }
    return b;
}

} // namespace sr
