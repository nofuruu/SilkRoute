#include "ui/canvas_panel.hpp"

#include <cmath>
#include <cstdio>

#include <imgui.h>

namespace sr {
namespace {

void drawSpinner(ImDrawList* dl, const UiState& st, ImVec2 center) {
    const float t = (float)st.now;
    const int seg = 10;
    const float radius = 9.0f;
    const float base = t * 7.0f;
    for (int i = 0; i < seg; ++i) {
        const float a = base + (float)i * (6.2831853f / seg);
        const float fade = 0.15f + 0.85f * ((float)i / (float)seg);
        const ImU32 col = IM_COL32(107, 155, 240, (int)(fade * 230.0f));
        const ImVec2 p0(center.x + std::cos(a) * (radius - 4.0f),
                        center.y + std::sin(a) * (radius - 4.0f));
        const ImVec2 p1(center.x + std::cos(a) * radius,
                        center.y + std::sin(a) * radius);
        dl->AddLine(p0, p1, col, 2.5f);
    }
}

} // namespace

void drawCanvasPanel(UiState& st) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("Canvas", nullptr,
                 ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoScrollWithMouse);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    st.canvasX = pos.x;
    st.canvasY = pos.y;
    st.canvasW = avail.x;
    st.canvasH = avail.y;
    st.canvasHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);

    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Indikator routing: kecil, netral, di atas kanvas.
    if (st.running) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Routing... %.1f s", st.routeElapsed);
        const ImVec2 ts = ImGui::CalcTextSize(buf);
        const float w = ts.x + 62.0f;
        const float h = 26.0f;
        const ImVec2 center(pos.x + avail.x * 0.5f, pos.y + 32.0f);
        const ImVec2 p0(center.x - w * 0.5f, center.y - h * 0.5f);
        const ImVec2 p1(center.x + w * 0.5f, center.y + h * 0.5f);
        dl->AddRectFilled(p0, p1, IM_COL32(18, 20, 23, 205), 4.0f);
        dl->AddRect(p0, p1, IM_COL32(58, 64, 74, 180), 4.0f);
        drawSpinner(dl, st, ImVec2(p0.x + 16.0f, center.y));
        dl->AddText(ImVec2(p0.x + 34.0f, center.y - ts.y * 0.5f),
                    IM_COL32(205, 212, 222, 255), buf);
    }

    // Toast kecil di bawah kanvas: latar netral + strip warna status.
    if (st.toastUntil > st.now && !st.toastMsg.empty()) {
        const float remain = (float)(st.toastUntil - st.now);
        float a = remain / 0.6f;
        if (a > 1.0f) a = 1.0f;
        if (a < 0.0f) a = 0.0f;
        ImU32 strip;
        switch (st.toastKind) {
            case 1:  strip = IM_COL32(74, 190, 130, 255); break;
            case 2:  strip = IM_COL32(214, 86, 78, 255); break;
            case 3:  strip = IM_COL32(214, 176, 72, 255); break;
            default: strip = IM_COL32(107, 155, 240, 255); break;
        }
        const ImVec2 ts = ImGui::CalcTextSize(st.toastMsg.c_str());
        const float w = ts.x + 28.0f;
        const float h = 26.0f;
        const ImVec2 c(pos.x + avail.x * 0.5f, pos.y + avail.y - 28.0f);
        const ImVec2 p0(c.x - w * 0.5f, c.y - h * 0.5f);
        const ImVec2 p1(c.x + w * 0.5f, c.y + h * 0.5f);
        dl->AddRectFilled(p0, p1, IM_COL32(18, 20, 23, (int)(220.0f * a)), 4.0f);
        dl->AddRectFilled(p0, ImVec2(p0.x + 3.0f, p1.y),
                          (strip & 0x00FFFFFF) | ((int)(a * 255.0f) << 24), 4.0f);
        dl->AddText(ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f),
                    IM_COL32(214, 219, 226, (int)(255.0f * a)), st.toastMsg.c_str());
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

} // namespace sr
