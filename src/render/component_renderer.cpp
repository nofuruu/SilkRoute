#include "render/component_renderer.hpp"

#include <algorithm>
#include <cmath>

#include "core/components/component.hpp"
#include "render/overlay_renderer.hpp"

namespace sr {
namespace {

void rotateLocal(int rotation, float x, float y, float& ox, float& oy) {
    switch (((rotation % 360) + 360) % 360) {
        case 90:  ox = -y; oy = x;  break;
        case 180: ox = -x; oy = -y; break;
        case 270: ox = y;  oy = -x; break;
        default:  ox = x;  oy = y;  break;
    }
}

struct Pen {
    OverlayRenderer& ov;
    const Component& c;
    float width;
    float r, g, b, a;

    void line(float x0, float y0, float x1, float y1, float wmul = 1.0f) const {
        float ox0, oy0, ox1, oy1;
        rotateLocal(c.rotation, x0, y0, ox0, oy0);
        rotateLocal(c.rotation, x1, y1, ox1, oy1);
        ov.addLine((float)c.x + ox0, (float)c.y + oy0,
                   (float)c.x + ox1, (float)c.y + oy1,
                   width * wmul, r, g, b, a);
    }

    void ring(float x, float y, float radius, float wmul = 1.0f) const {
        float ox, oy;
        rotateLocal(c.rotation, x, y, ox, oy);
        ov.addCircle((float)c.x + ox, (float)c.y + oy, radius,
                     width * wmul, r, g, b, a, 24);
    }

    void disc(float x, float y, float radius, float alphaMul = 1.0f) const {
        float ox, oy;
        rotateLocal(c.rotation, x, y, ox, oy);
        ov.addCircleFilled((float)c.x + ox, (float)c.y + oy, radius,
                           r, g, b, a * alphaMul, 24);
    }

    void rectFill(float x0, float y0, float x1, float y1,
                  float alphaMul = 1.0f) const {
        float ax, ay, bx, by;
        rotateLocal(c.rotation, x0, y0, ax, ay);
        rotateLocal(c.rotation, x1, y1, bx, by);
        const float wx0 = (float)c.x + std::min(ax, bx);
        const float wy0 = (float)c.y + std::min(ay, by);
        const float wx1 = (float)c.x + std::max(ax, bx);
        const float wy1 = (float)c.y + std::max(ay, by);
        ov.addRectFilled(wx0, wy0, wx1, wy1, r, g, b, a * alphaMul);
    }

    void rectOutline(float x0, float y0, float x1, float y1,
                     float wmul = 1.0f) const {
        float ax, ay, bx, by;
        rotateLocal(c.rotation, x0, y0, ax, ay);
        rotateLocal(c.rotation, x1, y1, bx, by);
        const float wx0 = (float)c.x + std::min(ax, bx);
        const float wy0 = (float)c.y + std::min(ay, by);
        const float wx1 = (float)c.x + std::max(ax, bx);
        const float wy1 = (float)c.y + std::max(ay, by);
        ov.addRect(wx0, wy0, wx1, wy1, width * wmul, r, g, b, a);
    }
};

void drawPins(OverlayRenderer& ov, const Board& board, const Component& c,
              const BoardPalette& pal, float zoom, bool selected) {
    (void)board;
    const ComponentSpec& spec = componentSpec(c.kind);
    for (int i = 0; i < (int)spec.pins.size(); ++i) {
        const GridPt p = componentPinWorld(c, i);
        const float cx = p.x + 0.5f, cy = p.y + 0.5f;
        // Pad digambar ulang agar tetap di atas fill badan komponen.
        ov.addCircleFilled(cx, cy, 0.36f, pal.hole[0], pal.hole[1], pal.hole[2],
                           selected ? 0.55f : 0.42f, 24);
        ov.addCircle(cx, cy, 0.27f, 0.17f, pal.pad[0], pal.pad[1], pal.pad[2],
                     selected ? 0.98f : 0.90f, 24);
        ov.addCircleFilled(cx, cy, 0.12f, pal.hole[0], pal.hole[1],
                           pal.hole[2], 0.98f, 20);
    }
    (void)zoom;
}

} // namespace

void renderComponentBodies(OverlayRenderer& overlay, const Board& board,
                           const ComponentRenderStyle& style) {
    const BoardPalette pal = boardPalette(style.skin, style.darkTheme);
    const bool pcb = (style.skin == BoardSkin::Pcb);
    const float baseW = std::clamp(1.5f / std::max(style.zoom, 0.5f),
                                   0.04f, 0.16f);

    for (int i = 0; i < (int)board.components.size(); ++i) {
        const Component& c = board.components[i];
        const ComponentSpec& spec = componentSpec(c.kind);
        int x0, y0, x1, y1;
        componentBodyRect(c, x0, y0, x1, y1);
        const bool sel = (i == style.selected);
        const bool hov = (i == style.hovered);

        float r = pal.silk[0], g = pal.silk[1], b = pal.silk[2];
        float a = pcb ? 0.92f : 0.78f;
        float fillR = pal.componentFill[0], fillG = pal.componentFill[1],
              fillB = pal.componentFill[2], fillA = pcb ? 0.42f : 0.50f;
        float width = baseW * (sel ? 1.5f : (hov ? 1.2f : 1.0f));
        if (sel) {
            r = pal.accent[0]; g = pal.accent[1]; b = pal.accent[2]; a = 1.0f;
            fillR = pal.accent[0]; fillG = pal.accent[1]; fillB = pal.accent[2];
            fillA = 0.12f;
        } else if (hov) {
            r = pal.silk[0]; g = pal.silk[1]; b = pal.silk[2]; a = 0.98f;
            fillA = pcb ? 0.55f : 0.62f;
        }

        // Fill badan + outline luar.
        overlay.addRectFilled((float)x0 + 0.10f, (float)y0 + 0.10f,
                              (float)x1 - 0.10f, (float)y1 - 0.10f,
                              fillR, fillG, fillB, fillA);
        overlay.addRect((float)x0 + 0.04f, (float)y0 + 0.04f,
                        (float)x1 - 0.04f, (float)y1 - 0.04f,
                        width, r, g, b, a);

        Pen pen{overlay, c, width, pal.silkDim[0], pal.silkDim[1], pal.silkDim[2],
                std::min(1.0f, a)};

        switch (c.kind) {
            case ComponentKind::Resistor: {
                // Zigzag resistor di sepanjang badan.
                const float cy = (float)spec.bodyH * 0.5f;
                const float xa = 0.55f, xb = (float)spec.bodyW - 0.55f;
                const float step = (xb - xa) / 6.0f;
                for (int k = 0; k < 6; ++k) {
                    const float xa2 = xa + step * (float)k;
                    const float xb2 = xa + step * (float)(k + 1);
                    const float ya = (k % 2 == 0) ? cy - 0.17f : cy + 0.17f;
                    const float yb = (k % 2 == 0) ? cy + 0.17f : cy - 0.17f;
                    pen.line(xa2, ya, xb2, yb, 1.0f);
                }
                break;
            }
            case ComponentKind::Capacitor: {
                const float xa = (float)spec.bodyW * 0.5f - 0.22f;
                const float xb = (float)spec.bodyW * 0.5f + 0.22f;
                pen.line(xa, 0.18f, xa, (float)spec.bodyH - 0.18f, 1.6f);
                pen.line(xb, 0.18f, xb, (float)spec.bodyH - 0.18f, 1.6f);
                break;
            }
            case ComponentKind::Led: {
                const float cx = (float)spec.bodyW * 0.5f;
                const float cy = (float)spec.bodyH * 0.5f;
                const float rad = std::min((float)spec.bodyW, (float)spec.bodyH) * 0.27f;
                pen.ring(cx, cy, rad, 1.3f);
                // Bar katoda.
                pen.line(cx + 0.26f, 0.18f, cx + 0.26f, (float)spec.bodyH - 0.18f, 1.6f);
                // Arah cahaya.
                pen.line(cx - 0.30f, 0.16f, cx - 0.62f, -0.12f, 0.9f);
                pen.line(cx - 0.02f, 0.16f, cx - 0.34f, -0.12f, 0.9f);
                break;
            }
            case ComponentKind::Lcd: {
                pen.rectOutline(0.70f, 0.70f, (float)spec.bodyW - 0.70f,
                                (float)spec.bodyH - 0.70f, 1.2f);
                pen.line(0.35f, 0.30f, 0.85f, 0.30f, 1.4f);
                pen.line(0.85f, 0.30f, 0.85f, 0.55f, 1.4f);
                break;
            }
            case ComponentKind::Header: {
                for (int k = 0; k < (int)spec.pins.size(); ++k) {
                    const float px = (float)spec.pins[k].dx + 0.5f;
                    const float py = (float)spec.pins[k].dy + 0.5f;
                    pen.ring(px, py, 0.20f, 1.1f);
                }
                pen.line(0.18f, 0.18f, 0.40f, 0.18f, 1.4f);
                pen.line(0.18f, 0.18f, 0.18f, 0.40f, 1.4f);
                break;
            }
            case ComponentKind::TestPoint: {
                const float cx = (float)spec.bodyW * 0.5f;
                const float cy = (float)spec.bodyH * 0.5f;
                pen.ring(cx, cy, 0.27f, 1.3f);
                pen.line(cx - 0.34f, cy, cx + 0.34f, cy, 1.0f);
                pen.line(cx, cy - 0.34f, cx, cy + 0.34f, 1.0f);
                break;
            }
            case ComponentKind::Inductor: {
                const float cy = (float)spec.bodyH * 0.5f;
                for (int k = 0; k < 3; ++k)
                    pen.ring(0.75f + (float)k * 0.75f, cy, 0.22f, 1.1f);
                break;
            }
            case ComponentKind::Crystal: {
                const float cy = (float)spec.bodyH * 0.5f;
                pen.line(1.10f, cy - 0.34f, 1.10f, cy + 0.34f, 1.5f);
                pen.line(1.90f, cy - 0.34f, 1.90f, cy + 0.34f, 1.5f);
                pen.rectOutline(0.70f, cy - 0.22f, 2.30f, cy + 0.22f, 0.9f);
                break;
            }
            case ComponentKind::Switch: {
                pen.ring(0.70f, 1.40f, 0.16f, 1.1f);
                pen.ring(2.30f, 1.40f, 0.16f, 1.1f);
                pen.line(0.80f, 1.30f, 2.15f, 0.55f, 1.3f);
                break;
            }
            case ComponentKind::Diode: {
                const float cy = (float)spec.bodyH * 0.5f;
                const float xa = 1.05f, xb = 1.65f;
                pen.line(xa, cy - 0.28f, xa, cy + 0.28f, 1.2f);
                pen.line(xa, cy - 0.28f, xb, cy, 1.2f);
                pen.line(xa, cy + 0.28f, xb, cy, 1.2f);
                pen.line(xb, cy - 0.28f, xb, cy + 0.28f, 1.5f);
                break;
            }
            case ComponentKind::Transistor: {
                pen.ring(1.0f, 1.0f, 0.55f, 1.0f);
                pen.line(1.0f, 0.45f, 1.0f, 1.55f, 1.6f);
                pen.line(1.0f, 1.0f, 0.45f, 1.50f, 1.3f);
                pen.line(1.0f, 1.0f, 1.55f, 0.50f, 1.3f);
                pen.line(0.58f, 1.40f, 0.45f, 1.50f, 1.2f);
                break;
            }
            case ComponentKind::Dip8: {
                // Notch orientasi di tengah sisi atas + pin 1 ditandai terpisah.
                pen.ring((float)spec.bodyW * 0.5f, 0.22f, 0.22f, 1.2f);
                break;
            }
            case ComponentKind::Regulator: {
                pen.rectOutline(0.80f, 0.15f, 2.20f, 0.45f, 1.0f);
                pen.line(1.50f, 0.45f, 1.50f, 0.90f, 0.9f);
                break;
            }
            case ComponentKind::Count:
                break;
        }

        // Pin 1 / polaritas.
        if (!spec.pins.empty()) {
            const float px = (float)spec.pins[0].dx + 0.5f;
            const float py = (float)spec.pins[0].dy + 0.5f;
            pen.disc(px, py, 0.09f, 0.9f);
        }
        drawPins(overlay, board, c, pal, style.zoom, sel);
    }
}

} // namespace sr
