#include "ui/status_bar.hpp"

#include <cstdio>

#include <imgui.h>

#include "ui/icons.hpp"

namespace sr {
namespace {

const char* statusShort(RouteStatus s) {
    switch (s) {
        case RouteStatus::Idle:      return "idle";
        case RouteStatus::Running:   return "routing";
        case RouteStatus::Done:      return "selesai";
        case RouteStatus::Cancelled: return "dibatalkan";
        case RouteStatus::Failed:    return "gagal";
    }
    return "?";
}

} // namespace

void drawStatusBar(UiState& st, const char* selectedNetName) {
    if (!st.showStatus) return;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
    ImGui::Begin("Status", &st.showStatus,
                 ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    char coord[48];
    if (st.hoverCellX > -1000000)
        std::snprintf(coord, sizeof(coord), "(%d, %d)", st.hoverCellX, st.hoverCellY);
    else
        std::snprintf(coord, sizeof(coord), "-");

    ImGui::Text("Koordinat: %s", coord);
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::Text("Zoom: %.2f", st.zoom);
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::Text("Net: %s", selectedNetName ? selectedNetName : "-");
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::Text("Status: %s", statusShort(st.status));
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::Text("FPS: %.1f", (st.lastFrameMs > 0.0f) ? (1000.0f / st.lastFrameMs) : 0.0f);
    ImGui::SameLine(0.0f, 24.0f);
    if (ImGui::SmallButton(st.darkTheme ? icons::Sun : icons::Moon)) {
        st.darkTheme = !st.darkTheme;
        st.themeDirty = true;
    }
    ImGui::SetItemTooltip(st.darkTheme ? "Ganti ke tema terang" : "Ganti ke tema gelap");

    ImGui::End();
}

} // namespace sr
