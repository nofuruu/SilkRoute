#include "ui/app_ui.hpp"

#include <algorithm>
#include <cstdio>

#include <imgui.h>
#include <imgui_internal.h>

#include "ui/icons.hpp"
#include "ui/layout.hpp"

namespace sr {
namespace {

constexpr const char* kDockHost = "##DockHost";
constexpr const char* kCanvasWindow = "Canvas";
constexpr const char* kProjectWindow = "Project";
constexpr const char* kRoutingWindow = "Routing";
constexpr const char* kInspectorWindow = "Inspector";

void buildDefaultLayout(ImGuiID dockId, const ImVec2& size) {
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockId, size);

    ImGuiID center = dockId;
    ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.205f, nullptr, &center);
    ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.235f, nullptr, &center);

    ImGui::DockBuilderDockWindow(kCanvasWindow, center);
    ImGui::DockBuilderDockWindow(kProjectWindow, left);
    ImGui::DockBuilderDockWindow(kRoutingWindow, left);
    ImGui::DockBuilderDockWindow(kInspectorWindow, right);

    if (ImGuiDockNode* canvasNode = ImGui::DockBuilderGetNode(center))
        canvasNode->LocalFlags |= ImGuiDockNodeFlags_NoTabBar;

    ImGui::DockBuilderFinish(dockId);
}

void verticalRule() {
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, 8.0f);
}

bool iconButton(const char* icon, const char* tip, bool enabled = true) {
    if (!enabled) ImGui::BeginDisabled();
    const bool clicked = ImGui::Button(icon, ImVec2(28.0f, 24.0f));
    if (!enabled) ImGui::EndDisabled();
    ImGui::SetItemTooltip("%s", tip);
    return clicked && enabled;
}

bool toolButton(UiState& st, ToolMode mode, const char* icon, const char* label,
                const char* tip, bool enabled = true) {
    const bool active = (st.tool == mode);
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const ImVec4 textDark(0.09f, 0.09f, 0.09f, 1.0f);
    if (active) {
        ImGui::PushStyleColor(ImGuiCol_Button, accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
        ImGui::PushStyleColor(ImGuiCol_Text, st.darkTheme ? textDark : ImVec4(1, 1, 1, 1));
    }
    if (!enabled) ImGui::BeginDisabled();
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s  %s", icon, label);
    const bool clicked = ImGui::Button(buf, ImVec2(0.0f, 24.0f));
    if (!enabled) ImGui::EndDisabled();
    if (active) ImGui::PopStyleColor(4);
    ImGui::SetItemTooltip("%s", tip);
    if (clicked && enabled) st.tool = mode;
    return clicked && enabled;
}

void drawRouteControls(UiState& st) {
    const char* modes[] = {"Cepat", "Seimbang", "Optimal"};
    ImGui::BeginDisabled(st.running);
    ImGui::SetNextItemWidth(104.0f);
    ImGui::Combo("##RouteMode", &st.modeIndex, modes, 3);
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Mode routing");

    ImGui::SameLine(0.0f, 8.0f);
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const ImVec4 textDark(0.09f, 0.09f, 0.09f, 1.0f);
    char label[64];
    if (st.running) {
        std::snprintf(label, sizeof(label), "%s  Batal", icons::Stop);
        if (ImGui::Button(label, ImVec2(96.0f, 24.0f))) st.requestCancel = true;
        ImGui::SetItemTooltip("Hentikan routing (Esc)");
        return;
    }
    ImGui::PushStyleColor(ImGuiCol_Button, accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
    ImGui::PushStyleColor(ImGuiCol_Text, st.darkTheme ? textDark : ImVec4(1, 1, 1, 1));
    std::snprintf(label, sizeof(label), "%s  Route", icons::Play);
    const bool go = ImGui::Button(label, ImVec2(96.0f, 24.0f));
    ImGui::PopStyleColor(4);
    ImGui::SetItemTooltip("Route board dengan mode terpilih (R)");
    if (go) st.requestRoute = true;
}

} // namespace

void drawMainMenuBar(UiState& st) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        char label[96];
        std::snprintf(label, sizeof(label), "%s  New board", icons::NewFile);
        if (ImGui::MenuItem(label, "Ctrl+N")) st.requestNew = true;
        std::snprintf(label, sizeof(label), "%s  Open...", icons::Open);
        if (ImGui::MenuItem(label, "Ctrl+O")) st.requestOpen = true;
        std::snprintf(label, sizeof(label), "%s  Save", icons::Save);
        if (ImGui::MenuItem(label, "Ctrl+S")) st.requestSave = true;
        std::snprintf(label, sizeof(label), "%s  Save As...", icons::Save);
        if (ImGui::MenuItem(label, nullptr)) st.requestSaveAs = true;
        ImGui::Separator();
        std::snprintf(label, sizeof(label), "%s  Export SVG...", icons::Export);
        if (ImGui::MenuItem(label, nullptr)) st.requestExportSvg = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit")) {
        char label[96];
        std::snprintf(label, sizeof(label), "%s  Undo", icons::Undo);
        if (ImGui::MenuItem(label, "Ctrl+Z", false, st.canUndo && !st.running))
            st.requestUndo = true;
        std::snprintf(label, sizeof(label), "%s  Redo", icons::Redo);
        if (ImGui::MenuItem(label, "Ctrl+Y", false, st.canRedo && !st.running))
            st.requestRedo = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Panel Project", nullptr, &st.showNav);
        ImGui::MenuItem("Panel Inspector", nullptr, &st.showBoard);
        ImGui::MenuItem("Status bar", nullptr, &st.showStatus);
        ImGui::Separator();
        if (ImGui::MenuItem("PCB hijau", "B", st.skin == BoardSkin::Pcb))
            st.skin = (st.skin == BoardSkin::Pcb) ? BoardSkin::Protoboard
                                                  : BoardSkin::Pcb;
        ImGui::MenuItem("Grid", nullptr, &st.showGrid);
        ImGui::Separator();
        char label[96];
        std::snprintf(label, sizeof(label), "%s  Zoom to fit", icons::Fit);
        if (ImGui::MenuItem(label, "F")) st.requestFit = true;
        std::snprintf(label, sizeof(label), "%s  Tema terang",
                      st.darkTheme ? icons::Moon : icons::Sun);
        if (ImGui::MenuItem(label, nullptr, false)) {
            st.darkTheme = !st.darkTheme;
            st.themeDirty = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Reset layout")) {
            st.requestResetLayout = true;
            st.requestFit = true;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        static bool openAbout = false;
        if (ImGui::MenuItem("Tentang Silkroute")) openAbout = true;
        if (openAbout) {
            ImGui::OpenPopup("Tentang Silkroute");
            openAbout = false;
        }
        if (ImGui::BeginPopupModal("Tentang Silkroute", nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Silkroute - CAD PCB auto-router");
            ImGui::Separator();
            ImGui::TextUnformatted("Router A* + PathFinder (headless) dengan GUI ImGui.");
            if (ImGui::Button("Tutup")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void drawCommandBar(UiState& st) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, layout::kCommandBarHeight));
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
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 3.0f));
    ImGui::Begin("##CommandBar", nullptr, flags);
    ImGui::PopStyleVar(4);

    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetWindowPos();
        const ImVec2 a(p.x, p.y + layout::kCommandBarHeight - 1.0f);
        const ImVec2 b(p.x + ImGui::GetWindowWidth(), a.y);
        dl->AddLine(a, b, ImGui::GetColorU32(ImGuiCol_Border), 1.0f);
    }

    if (iconButton(icons::NewFile, "New board (Ctrl+N)")) st.requestNew = true;
    ImGui::SameLine();
    if (iconButton(icons::Open, "Open board (Ctrl+O)")) st.requestOpen = true;
    ImGui::SameLine();
    if (iconButton(icons::Save, "Save board (Ctrl+S)")) st.requestSave = true;
    verticalRule();
    if (iconButton(icons::Undo, "Undo (Ctrl+Z)", st.canUndo && !st.running))
        st.requestUndo = true;
    ImGui::SameLine();
    if (iconButton(icons::Redo, "Redo (Ctrl+Y)", st.canRedo && !st.running))
        st.requestRedo = true;
    verticalRule();
    toolButton(st, ToolMode::Select, icons::Cursor, "Select",
               "Pilih dan geser komponen (Esc)");
    ImGui::SameLine();
    toolButton(st, ToolMode::Place, icons::Chip, "Place",
               "Tempatkan komponen lalu klik kanvas");
    ImGui::SameLine();
    toolButton(st, ToolMode::ManualRoute, icons::Route, "Track",
               "Rute manual: klik pin awal, waypoint, lalu pin akhir");

    const float rightBlock = 330.0f;
    const float targetX = std::max(ImGui::GetCursorPosX() + 12.0f,
                                   ImGui::GetWindowWidth() - rightBlock);
    ImGui::SameLine(targetX);
    if (st.running) {
        char prog[64];
        std::snprintf(prog, sizeof(prog), "%d/%d  over %d",
                      (int)(st.dispIter + 0.5f), st.maxIter, st.progressOverused);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", prog);
        ImGui::SameLine();
    } else if (!st.verifyMsg.empty()) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("verify %s", st.verifyOk ? "OK" : "GAGAL");
        ImGui::SameLine();
    }
    drawRouteControls(st);

    ImGui::End();
}

void drawDockSpace(UiState& st) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float statusH = st.showStatus ? layout::kStatusBarHeight : 0.0f;
    const ImVec2 pos(vp->WorkPos.x, vp->WorkPos.y + layout::kCommandBarHeight);
    const ImVec2 size(vp->WorkSize.x,
                      std::max(1.0f, vp->WorkSize.y - layout::kCommandBarHeight - statusH));

    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::SetNextWindowViewport(vp->ID);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoBringToFrontOnFocus |
                             ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoDocking |
                             ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin(kDockHost, nullptr, flags);
    ImGui::PopStyleVar(3);

    // V3: layout panel objek kiri, inspector kanan, kanvas dominan.
    const ImGuiID dockId = ImGui::GetID("SilkrouteDockSpaceV4");
    const bool needsBuild = (ImGui::DockBuilderGetNode(dockId) == nullptr) || st.requestResetLayout;
    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    if (needsBuild) {
        buildDefaultLayout(dockId, size);
        st.requestResetLayout = false;
    }

    ImGui::End();
}

} // namespace sr
