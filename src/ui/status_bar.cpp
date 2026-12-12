#include "ui/status_bar.hpp"

#include <algorithm>
#include <cstdio>

#include <imgui.h>

#include "ui/layout.hpp"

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

const char* toolShort(ToolMode t) {
    switch (t) {
        case ToolMode::Select:      return "select";
        case ToolMode::Place:       return "place";
        case ToolMode::ManualRoute: return "manual route";
        case ToolMode::Text:        return "text";
        case ToolMode::Shape:       return "shape";
    }
    return "?";
}

void item(const char* label, const char* value, bool separator = true) {
    ImGui::TextDisabled("%s", label);
    ImGui::SameLine(0.0f, 4.0f);
    ImGui::TextUnformatted(value);
    if (separator) {
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::TextDisabled("|");
        ImGui::SameLine(0.0f, 12.0f);
    }
}

} // namespace

void drawStatusBar(UiState& st, const char* selectedNetName) {
    if (!st.showStatus) return;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - layout::kStatusBarHeight));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, layout::kStatusBarHeight));
    ImGui::SetNextWindowViewport(vp->ID);

    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoScrollbar |
                                   ImGuiWindowFlags_NoScrollWithMouse |
                                   ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoDocking |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoNavFocus;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 3.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 3.0f));
    ImGui::Begin("##StatusBar", nullptr, flags);
    ImGui::PopStyleVar(4);

    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetWindowPos();
        const ImVec2 a(p.x, p.y + 0.5f);
        const ImVec2 b(p.x + ImGui::GetWindowWidth(), a.y);
        dl->AddLine(a, b, ImGui::GetColorU32(ImGuiCol_Border), 1.0f);
    }

    char coord[48];
    if (st.hoverCellX > -1000000)
        std::snprintf(coord, sizeof(coord), "%d, %d", st.hoverCellX, st.hoverCellY);
    else
        std::snprintf(coord, sizeof(coord), "-");

    char zoom[32];
    std::snprintf(zoom, sizeof(zoom), "%.2f", st.zoom);

    char routed[48];
    std::snprintf(routed, sizeof(routed), "%d/%d", st.progressRouted, st.netCount);

    item("X,Y", coord);
    item("Zoom", zoom);
    item("Net", selectedNetName ? selectedNetName : "-");
    item("Tool", toolShort(st.tool));
    item("View", boardSkinName(st.skin));
    item("Routed", routed);
    item("Status", statusShort(st.status), false);

    const float rightW = 250.0f;
    const float targetX = std::max(ImGui::GetCursorPosX(),
                                   ImGui::GetWindowWidth() - rightW);
    ImGui::SameLine(targetX);
    char over[32];
    std::snprintf(over, sizeof(over), "%d", st.progressOverused);
    ImGui::TextDisabled("over");
    ImGui::SameLine(0.0f, 4.0f);
    if (st.progressOverused == 0)
        ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "0");
    else
        ImGui::TextColored(ImVec4(0.86f, 0.47f, 0.40f, 1.0f), "%s", over);
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("%.1f fps", (st.lastFrameMs > 0.0f) ? (1000.0f / st.lastFrameMs) : 0.0f);
    ImGui::SameLine(0.0f, 12.0f);
    if (ImGui::Button(st.darkTheme ? "Light" : "Dark", ImVec2(0.0f, 18.0f))) {
        st.darkTheme = !st.darkTheme;
        st.themeDirty = true;
    }
    ImGui::SetItemTooltip(st.darkTheme ? "Ganti ke tema terang" : "Ganti ke tema gelap");

    ImGui::End();
}

} // namespace sr
