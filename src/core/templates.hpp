#pragma once
// Template board siap pakai untuk layar awal (pilih PCB apa yang mau dibuat).
// Header-only, bebas GUI, sehingga bisa dipakai juga oleh test/CLI.
#include <initializer_list>
#include <string>
#include <vector>

#include "core/board.hpp"
#include "core/components/component.hpp"

namespace sr {

enum class BoardTemplate { Blank, DemoBoard, LedMatrix, SensorNode };

struct TemplateInfo {
    BoardTemplate kind;
    const char* name;
    const char* desc;
    int w, h;
};

inline const std::vector<TemplateInfo>& boardTemplates() {
    static const std::vector<TemplateInfo> infos = {
        {BoardTemplate::Blank, "Kosong", "Board kosong, atur ukuran sendiri", 100, 70},
        {BoardTemplate::DemoBoard, "Demo PCB", "Contoh board catu daya 5V: filter + LED indikator", 48, 32},
        {BoardTemplate::LedMatrix, "LED Matrix", "Deret LED + resistor", 40, 30},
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
        case BoardTemplate::DemoBoard:     b.w = 48; b.h = 32; break;
        case BoardTemplate::LedMatrix:     b.w = 40; b.h = 30; break;
        case BoardTemplate::SensorNode:    b.w = 40; b.h = 30; break;
        default:                           b.w = blankW; b.h = blankH; break;
    }
    if (b.w <= 0) b.w = 1;
    if (b.h <= 0) b.h = 1;
    b.layers = 2;

    switch (kind) {
        case BoardTemplate::DemoBoard:
            detail::place(b, ComponentKind::Header, 4, 3, 0, "J1", {"VIN", "GND", "5V", "GND"});
            detail::place(b, ComponentKind::Capacitor, 4, 8, 0, "C1", {"VIN", "GND"});
            detail::place(b, ComponentKind::Capacitor, 4, 12, 0, "C2", {"5V", "GND"});
            detail::place(b, ComponentKind::Resistor, 20, 5, 0, "R1", {"5V", "LED"});
            detail::place(b, ComponentKind::Led, 20, 10, 0, "D1", {"LED", "GND"});
            detail::place(b, ComponentKind::Header, 18, 18, 0, "J2", {"5V", "GND", "5V", "GND"});
            detail::place(b, ComponentKind::TestPoint, 42, 22, 0, "TP1", {"5V"});
            b.texts.push_back(BoardText{17, 1, "CATU DAYA 5V"});
            b.texts.push_back(BoardText{3, 1, "IN"});
            b.texts.push_back(BoardText{27, 17, "OUT"});
            b.shapes.push_back(BoardShape{ShapeKind::Rect, 2, 2, 16, 15, false});
            b.shapes.push_back(BoardShape{ShapeKind::Rect, 17, 16, 26, 21, false});
            break;
        case BoardTemplate::LedMatrix:
            for (int i = 0; i < 4; ++i) {
                const std::string r = "R" + std::to_string(i + 1);
                const std::string d = "D" + std::to_string(i + 1);
                const std::string net = "LED" + std::to_string(i + 1);
                detail::place(b, ComponentKind::Resistor, 4, 6 + i * 5, 0, r.c_str(),
                              {"VCC", net.c_str()});
                detail::place(b, ComponentKind::Led, 12, 6 + i * 5, 0, d.c_str(),
                              {net.c_str(), "GND"});
            }
            detail::place(b, ComponentKind::Header, 4, 2, 0, "J1", {"VCC", "GND", "VCC", "GND"});
            detail::place(b, ComponentKind::Header, 4, 26, 0, "J2", {"SIG", "EN", "SIG", "EN"});
            b.texts.push_back(BoardText{4, 24, "LED MATRIX"});
            break;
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
