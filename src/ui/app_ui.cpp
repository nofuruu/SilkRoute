#include "ui/app_ui.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include "ui/i18n.hpp"
#include "ui/icons.hpp"
#include "ui/layout.hpp"

#include "core/components/component.hpp"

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
    const char* modes[] = {tr("Fast"), tr("Balanced"), tr("Optimal")};
    ImGui::BeginDisabled(st.running);
    ImGui::SetNextItemWidth(104.0f);
    ImGui::Combo("##RouteMode", &st.modeIndex, modes, 3);
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("%s", tr("Routing mode"));

    ImGui::SameLine(0.0f, 8.0f);
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const ImVec4 textDark(0.09f, 0.09f, 0.09f, 1.0f);
    char label[64];
    if (st.running) {
        std::snprintf(label, sizeof(label), "%s  %s", icons::Stop, tr("Cancel"));
        if (ImGui::Button(label, ImVec2(96.0f, 24.0f))) st.requestCancel = true;
        ImGui::SetItemTooltip("Stop (Esc)");
        return;
    }
    ImGui::PushStyleColor(ImGuiCol_Button, accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
    ImGui::PushStyleColor(ImGuiCol_Text, st.darkTheme ? textDark : ImVec4(1, 1, 1, 1));
    std::snprintf(label, sizeof(label), "%s  %s", icons::Play, tr("Route"));
    const bool go = ImGui::Button(label, ImVec2(96.0f, 24.0f));
    ImGui::PopStyleColor(4);
    ImGui::SetItemTooltip("Route (R)");
    if (go) st.requestRoute = true;
    ImGui::SameLine(0.0f, 6.0f);
    if (iconButton(icons::Undo, tr("Undo all routes & retry"),
                   st.multiPinNets > 0))
        st.requestRetryRoute = true;
}

// Ikon bentuk fisik komponen untuk ribbon (koordinat lokal, satuan = `s` piksel).
void drawComponentGlyph(ImDrawList* dl, ImVec2 c, float s, ComponentKind kind,
                        ImU32 col) {
    auto line = [&](float x0, float y0, float x1, float y1, float th = 1.6f) {
        dl->AddLine(ImVec2(c.x + x0 * s, c.y + y0 * s),
                    ImVec2(c.x + x1 * s, c.y + y1 * s), col, th);
    };
    auto rect = [&](float x0, float y0, float x1, float y1, float th = 1.6f) {
        dl->AddRect(ImVec2(c.x + x0 * s, c.y + y0 * s),
                    ImVec2(c.x + x1 * s, c.y + y1 * s), col, 1.5f, 0, th);
    };
    auto dot = [&](float x, float y, float r, bool filled) {
        const ImVec2 p(c.x + x * s, c.y + y * s);
        if (filled) dl->AddCircleFilled(p, r * s, col, 16);
        else dl->AddCircle(p, r * s, col, 16, 1.6f);
    };
    switch (kind) {
        case ComponentKind::Resistor:
            line(-1.0f, 0.0f, -0.62f, 0.0f);
            rect(-0.62f, -0.28f, 0.62f, 0.28f);
            line(-0.46f, 0.0f, -0.32f, -0.16f);
            line(-0.32f, -0.16f, -0.16f, 0.16f);
            line(-0.16f, 0.16f, 0.0f, -0.16f);
            line(0.0f, -0.16f, 0.16f, 0.16f);
            line(0.16f, 0.16f, 0.32f, -0.16f);
            line(0.32f, -0.16f, 0.46f, 0.0f);
            line(0.62f, 0.0f, 1.0f, 0.0f);
            break;
        case ComponentKind::Capacitor:
            line(-1.0f, 0.0f, -0.18f, 0.0f);
            line(0.18f, 0.0f, 1.0f, 0.0f);
            line(-0.18f, -0.44f, -0.18f, 0.44f, 2.2f);
            line(0.18f, -0.44f, 0.18f, 0.44f, 2.2f);
            break;
        case ComponentKind::Led:
            line(-1.0f, 0.0f, -0.44f, 0.0f);
            line(0.32f, 0.0f, 1.0f, 0.0f);
            dot(-0.06f, 0.0f, 0.40f, false);
            line(0.26f, -0.42f, 0.26f, 0.42f, 2.0f);
            break;
        case ComponentKind::Lcd:
            rect(-0.95f, -0.50f, 0.95f, 0.40f);
            rect(-0.78f, -0.32f, 0.78f, 0.14f, 1.2f);
            for (int k = 0; k < 4; ++k) dot(-0.6f + k * 0.4f, 0.52f, 0.11f, true);
            break;
        case ComponentKind::Header:
            rect(-0.95f, -0.34f, 0.95f, 0.34f);
            for (int k = 0; k < 4; ++k) dot(-0.57f + k * 0.38f, 0.0f, 0.15f, true);
            break;
        case ComponentKind::TestPoint:
            dot(0.0f, 0.0f, 0.46f, false);
            line(-1.0f, 0.0f, 1.0f, 0.0f);
            line(0.0f, -1.0f, 0.0f, 1.0f);
            break;
        case ComponentKind::Inductor:
            line(-1.0f, 0.0f, -0.80f, 0.0f);
            for (int k = 0; k < 3; ++k) dot(-0.52f + 0.52f * k, 0.0f, 0.28f, false);
            line(0.80f, 0.0f, 1.0f, 0.0f);
            break;
        case ComponentKind::Crystal:
            line(-1.0f, 0.0f, -0.55f, 0.0f);
            line(0.55f, 0.0f, 1.0f, 0.0f);
            line(-0.20f, -0.58f, -0.20f, 0.58f, 2.0f);
            line(0.20f, -0.58f, 0.20f, 0.58f, 2.0f);
            rect(-0.55f, -0.38f, 0.55f, 0.38f, 1.2f);
            break;
        case ComponentKind::Switch:
            line(-1.0f, 0.30f, -0.55f, 0.30f);
            line(0.55f, 0.30f, 1.0f, 0.30f);
            dot(-0.50f, 0.30f, 0.13f, true);
            dot(0.50f, 0.30f, 0.13f, true);
            line(-0.42f, 0.22f, 0.48f, -0.45f, 1.8f);
            break;
        case ComponentKind::Diode:
            line(-1.0f, 0.0f, -0.30f, 0.0f);
            line(0.25f, 0.0f, 1.0f, 0.0f);
            line(-0.30f, -0.50f, -0.30f, 0.50f, 1.8f);
            line(-0.30f, -0.50f, 0.25f, 0.0f, 1.6f);
            line(-0.30f, 0.50f, 0.25f, 0.0f, 1.6f);
            line(0.25f, -0.50f, 0.25f, 0.50f, 2.0f);
            break;
        case ComponentKind::Transistor:
            line(-1.0f, 0.0f, -0.20f, 0.0f);
            line(0.55f, 0.0f, 1.0f, 0.0f);
            dot(0.0f, 0.0f, 0.55f, false);
            line(-0.18f, -0.42f, -0.18f, 0.42f, 1.8f);
            line(-0.18f, 0.0f, 0.42f, -0.42f, 1.4f);
            line(-0.18f, 0.0f, 0.42f, 0.42f, 1.4f);
            break;
        case ComponentKind::Dip8:
            rect(-0.62f, -0.80f, 0.62f, 0.80f, 1.4f);
            for (int k = 0; k < 4; ++k) {
                const float y = -0.48f + 0.32f * k;
                line(-0.62f, y, -0.88f, y, 1.2f);
                line(0.62f, y, 0.88f, y, 1.2f);
            }
            dot(0.0f, -0.80f, 0.14f, true);
            break;
        case ComponentKind::Regulator:
            rect(-0.70f, -0.45f, 0.70f, 0.45f, 1.4f);
            rect(-0.42f, -0.62f, 0.42f, -0.45f, 1.0f);
            for (int k = 0; k < 3; ++k) line(-0.40f + 0.40f * k, 0.45f, -0.40f + 0.40f * k, 0.85f, 1.2f);
            break;
        case ComponentKind::Count:
            break;
    }
}

} // namespace

void drawMainMenuBar(UiState& st) {
    if (!ImGui::BeginMainMenuBar()) return;

    char label[96];
    if (ImGui::BeginMenu(tr("File"))) {
        std::snprintf(label, sizeof(label), "%s  %s", icons::NewFile,
                      tr("New board"));
        if (ImGui::MenuItem(label, "Ctrl+N")) st.requestNew = true;
        std::snprintf(label, sizeof(label), "%s  %s", icons::Open, tr("Open..."));
        if (ImGui::MenuItem(label, "Ctrl+O")) st.requestOpen = true;
        if (ImGui::BeginMenu(tr("Recent"))) {
            const auto& rec = st.recent.items();
            if (rec.empty()) {
                ImGui::MenuItem(tr("(empty)"), nullptr, false, false);
            } else {
                for (const std::string& p : rec) {
                    const std::string name =
                        std::filesystem::path(p).filename().string();
                    if (ImGui::MenuItem(name.c_str())) st.recentOpenPath = p;
                    ImGui::SetItemTooltip("%s", p.c_str());
                }
                ImGui::Separator();
                if (ImGui::MenuItem(tr("Clear recent"))) st.recent.clear();
            }
            ImGui::EndMenu();
        }
        std::snprintf(label, sizeof(label), "%s  %s", icons::Save, tr("Save"));
        if (ImGui::MenuItem(label, "Ctrl+S")) st.requestSave = true;
        std::snprintf(label, sizeof(label), "%s  %s", icons::Save,
                      tr("Save As..."));
        if (ImGui::MenuItem(label, nullptr)) st.requestSaveAs = true;
        ImGui::Separator();
        std::snprintf(label, sizeof(label), "%s  %s", icons::Export,
                      tr("Export SVG..."));
        if (ImGui::MenuItem(label, nullptr)) st.requestExportSvg = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(tr("Edit"))) {
        std::snprintf(label, sizeof(label), "%s  %s", icons::Undo, tr("Undo"));
        if (ImGui::MenuItem(label, "Ctrl+Z", false, st.canUndo && !st.running))
            st.requestUndo = true;
        std::snprintf(label, sizeof(label), "%s  %s", icons::Redo, tr("Redo"));
        if (ImGui::MenuItem(label, "Ctrl+Y", false, st.canRedo && !st.running))
            st.requestRedo = true;
        ImGui::Separator();
        const bool hasAutoRoutes = st.autoRouted > 0 && !st.running;
        std::snprintf(label, sizeof(label), "%s  %s", icons::Trash,
                      tr("Clear all routes"));
        if (ImGui::MenuItem(label, nullptr, false, hasAutoRoutes))
            st.requestClearRoutes = true;
        if (ImGui::MenuItem(tr("Undo all routes & retry"), nullptr, false,
                            st.multiPinNets > 0 && !st.running))
            st.requestRetryRoute = true;
        ImGui::Separator();
        const bool hasSel = st.selectedComponent >= 0 ||
                            st.selectedAnnotation != -1 || st.selectedNet >= 0;
        std::snprintf(label, sizeof(label), "%s  %s", icons::Trash,
                      tr("Delete selection"));
        if (ImGui::MenuItem(label, "Del", false, hasSel && !st.running))
            st.requestDeleteSelection = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(tr("View"))) {
        ImGui::MenuItem(tr("Panel Project"), nullptr, &st.showNav);
        ImGui::MenuItem(tr("Panel Inspector"), nullptr, &st.showBoard);
        ImGui::MenuItem(tr("Status bar"), nullptr, &st.showStatus);
        ImGui::Separator();
        if (ImGui::MenuItem("PCB", "B", st.skin == BoardSkin::Pcb))
            st.skin = (st.skin == BoardSkin::Pcb) ? BoardSkin::Protoboard
                                                  : BoardSkin::Pcb;
        ImGui::MenuItem(tr("Grid"), nullptr, &st.showGrid);
        ImGui::Separator();
        std::snprintf(label, sizeof(label), "%s  %s", icons::Fit,
                      tr("Zoom to fit"));
        if (ImGui::MenuItem(label, "F")) st.requestFit = true;
        if (ImGui::MenuItem(tr(st.darkTheme ? "Light theme" : "Dark theme"))) {
            st.darkTheme = !st.darkTheme;
            st.themeDirty = true;
        }
        if (ImGui::MenuItem(tr("Reset layout"))) {
            st.requestResetLayout = true;
            st.requestFit = true;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(tr("Settings"))) {
        if (ImGui::BeginMenu(tr("Language"))) {
            if (ImGui::MenuItem(tr("English"), nullptr, st.langIndex == 1))
                st.langIndex = 1;
            if (ImGui::MenuItem("Bahasa Indonesia", nullptr, st.langIndex == 0))
                st.langIndex = 0;
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem(tr("Dark theme"), nullptr, st.darkTheme)) {
            st.darkTheme = !st.darkTheme;
            st.themeDirty = true;
        }
        if (ImGui::MenuItem(tr("Grid"), nullptr, st.showGrid))
            st.showGrid = !st.showGrid;
        ImGui::Separator();
        if (!st.recent.items().empty() &&
            ImGui::MenuItem(tr("Clear recent files")))
            st.recent.clear();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(tr("Help"))) {
        static bool openAbout = false;
        if (ImGui::MenuItem(tr("About Silkroute"))) openAbout = true;
        if (openAbout) {
            ImGui::OpenPopup("About##Silkroute");
            openAbout = false;
        }
        if (ImGui::BeginPopupModal("About##Silkroute", nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted("Silkroute");
            ImGui::TextDisabled("PCB CAD + auto-router");
            ImGui::Spacing();
            ImGui::TextDisabled("R route - Esc cancel - F fit - Space+wheel pan");
            ImGui::TextDisabled("1-4 layers - Ctrl+Z/Y undo/redo - Del delete");
            if (ImGui::Button(tr("Close"))) ImGui::CloseCurrentPopup();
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
    ImGui::SameLine();
    const bool hasSel = st.selectedComponent >= 0 ||
                        st.selectedAnnotation != -1 || st.selectedNet >= 0;
    if (iconButton(icons::Trash, "Delete selected (Del)", hasSel && !st.running))
        st.requestDeleteSelection = true;
    verticalRule();
    toolButton(st, ToolMode::Select, icons::Cursor, tr("Select"),
               "Select / move (Esc)");
    ImGui::SameLine();
    toolButton(st, ToolMode::Place, icons::Chip, tr("Place"),
               "Place component");
    ImGui::SameLine();
    toolButton(st, ToolMode::ManualRoute, icons::Route, tr("Track"),
               "Manual route");

    const float rightBlock = 366.0f;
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
        ImGui::TextDisabled("verify %s", st.verifyOk ? "OK" : "FAIL");
        ImGui::SameLine();
    }
    drawRouteControls(st);

    ImGui::End();
}

void drawPaletteBar(UiState& st) {
    struct PalEntry {
        ComponentKind kind;
        int cat; // 1 pasif, 2 aktif
    };
    static const PalEntry entries[] = {
        {ComponentKind::Resistor, 1},  {ComponentKind::Capacitor, 1},
        {ComponentKind::Inductor, 1},  {ComponentKind::Crystal, 1},
        {ComponentKind::Switch, 1},    {ComponentKind::Header, 1},
        {ComponentKind::TestPoint, 1}, {ComponentKind::Led, 2},
        {ComponentKind::Lcd, 2},       {ComponentKind::Diode, 2},
        {ComponentKind::Transistor, 2},{ComponentKind::Dip8, 2},
        {ComponentKind::Regulator, 2},
    };
    static const char* cats[] = {tr("All"), tr("Passive"), tr("Active")};

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float padX = 10.0f, padY = 9.0f;
    const float tileW = 104.0f, tileH = 44.0f, gap = 6.0f;
    const float labelW = ImGui::CalcTextSize(tr("Components")).x;
    const float comboW = 122.0f;
    const float sp = 12.0f;
    const int cat = (st.paletteCategory >= 0 && st.paletteCategory <= 2)
                        ? st.paletteCategory
                        : 0;
    st.paletteCategory = cat;
    int visible = 0;
    for (const PalEntry& e : entries)
        if (cat == 0 || e.cat == cat) ++visible;
    const float childW =
        vp->WorkSize.x - padX * 2.0f - labelW - sp - comboW - sp;
    const float rowGap = 6.0f;
    const int perRow =
        std::max(1, (int)((childW + gap) / (tileW + gap)));
    const int rows =
        visible > 0 ? (visible + perRow - 1) / perRow : 1;
    const float childH = rows * tileH + (rows - 1) * rowGap + 1.0f;
    st.paletteBarH = childH + padY * 2.0f;

    ImGui::SetNextWindowPos(
        ImVec2(vp->WorkPos.x, vp->WorkPos.y + layout::kCommandBarHeight));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, st.paletteBarH));
    ImGui::SetNextWindowViewport(vp->ID);

    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoScrollbar |
                                   ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoDocking |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoNavFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padX, padY));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, 4.0f));
    ImGui::Begin("##PaletteBar", nullptr, flags);
    ImGui::PopStyleVar(4);

    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetWindowPos();
        const float h = ImGui::GetWindowHeight();
        dl->AddLine(ImVec2(p.x, p.y + h - 1.0f),
                    ImVec2(p.x + ImGui::GetWindowWidth(), p.y + h - 1.0f),
                    ImGui::GetColorU32(ImGuiCol_Border), 1.0f);
    }

    const float labelY = padY + (childH - ImGui::GetTextLineHeight()) * 0.5f;
    const float frameY = padY + (childH - ImGui::GetFrameHeight()) * 0.5f;
    ImGui::SetCursorPosY(labelY);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", tr("Components"));
    ImGui::SameLine(0.0f, sp);

    ImGui::SetCursorPosY(frameY);
    ImGui::SetNextItemWidth(comboW);
    if (ImGui::BeginCombo("##palcat", cats[cat])) {
        for (int i = 0; i < 3; ++i) {
            const bool sel = (cat == i);
            if (ImGui::Selectable(cats[i], sel)) st.paletteCategory = i;
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Category");

    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const ImVec4 darkText(0.09f, 0.09f, 0.09f, 1.0f);
    ImGui::SameLine(0.0f, sp);
    ImGui::SetCursorPosY(padY);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::BeginChild("##palcards", ImVec2(0.0f, childH), false,
                      ImGuiWindowFlags_NoSavedSettings |
                          ImGuiWindowFlags_NoNavFocus);

    int drawn = 0;
    for (const PalEntry& e : entries) {
        if (cat != 0 && e.cat != cat) continue;
        if (drawn > 0) {
            if (drawn % perRow == 0)
                ImGui::NewLine();
            else
                ImGui::SameLine(0.0f, gap);
        }
        ++drawn;
        const int kindIndex = (int)e.kind;
        const bool active =
            (st.tool == ToolMode::Place && st.placeKind == kindIndex);
        ImGui::PushID(kindIndex);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, accent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
        }
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::Button("##pal", ImVec2(tileW, tileH));
        if (active) ImGui::PopStyleColor(3);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 fg = active ? ImGui::GetColorU32(darkText)
                                : ImGui::GetColorU32(ImGuiCol_Text);
        drawComponentGlyph(dl, ImVec2(p.x + 22.0f, p.y + tileH * 0.5f), 13.0f,
                           e.kind, fg);
        const char* name = componentKindDisplayName(e.kind);
        ImFont* font = ImGui::GetFont();
        const float fs = 12.0f;
        const ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, name);
        dl->AddText(font, fs,
                    ImVec2(p.x + 40.0f, p.y + (tileH - ts.y) * 0.5f), fg, name);

        if (clicked) {
            st.tool = ToolMode::Place;
            st.placeKind = kindIndex;
            st.toastMsg = std::string("Place ") + name + " (Esc)";
            st.toastKind = 0;
            st.toastUntil = st.now + 2.5;
        }
        ImGui::SetItemTooltip("%s (%s)", name,
                              e.cat == 1 ? tr("Passive") : tr("Active"));
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    ImGui::End();
}

void drawDockSpace(UiState& st) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float statusH = st.showStatus ? layout::kStatusBarHeight : 0.0f;
    const float topH = layout::kCommandBarHeight + st.paletteBarH;
    const ImVec2 pos(vp->WorkPos.x, vp->WorkPos.y + topH);
    const ImVec2 size(vp->WorkSize.x,
                      std::max(1.0f, vp->WorkSize.y - topH - statusH));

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
