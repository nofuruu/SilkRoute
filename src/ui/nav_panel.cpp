#include "ui/nav_panel.hpp"

#include <cstdio>

#include <imgui.h>

#include "core/components/component.hpp"
#include "ui/icons.hpp"

namespace sr {
namespace {

void section(const char* label) {
    ImGui::Spacing();
    ImGui::TextDisabled("%s", label);
    ImGui::Separator();
}

void shortcut(const char* text) {
    const float w = ImGui::CalcTextSize(text).x;
    ImGui::SameLine(ImGui::GetWindowWidth() - w - 14.0f);
    ImGui::TextDisabled("%s", text);
}

bool toolRow(UiState& st, ToolMode mode, const char* icon, const char* name,
             const char* key, const char* tip) {
    char label[128];
    std::snprintf(label, sizeof(label), "%s  %s##tool%d", icon, name, (int)mode);
    const bool active = (st.tool == mode);
    const bool clicked = ImGui::Selectable(label, active, ImGuiSelectableFlags_None,
                                           ImVec2(0.0f, 24.0f));
    shortcut(key);
    ImGui::SetItemTooltip("%s", tip);
    if (clicked) st.tool = mode;
    return clicked;
}

bool paletteButton(const char* name, bool active, float width, const char* tip) {
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    if (active) {
        ImGui::PushStyleColor(ImGuiCol_Button, accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.09f, 0.09f, 1.0f));
    }
    const bool clicked = ImGui::Button(name, ImVec2(width, 24.0f));
    if (active) ImGui::PopStyleColor(4);
    ImGui::SetItemTooltip("%s", tip);
    return clicked;
}

void drawPlaceContext(UiState& st) {
    ImGui::Spacing();
    ImGui::TextDisabled("Klik kanvas untuk menempatkan.");
    ImGui::TextDisabled("Rotasi %d deg", st.placeRotation);
    ImGui::SameLine();
    if (ImGui::SmallButton("Putar 90")) st.placeRotation = (st.placeRotation + 90) % 360;
    ImGui::SameLine();
    if (ImGui::SmallButton("Esc")) st.tool = ToolMode::Select;
}

void drawManualContext(UiState& st, const Board& board) {
    ImGui::Spacing();
    if (st.manualActive && st.manualNet >= 0 &&
        st.manualNet < (int)board.nets.size()) {
        const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        ImGui::TextColored(accent, "%s", board.nets[st.manualNet].name.c_str());
        ImGui::TextDisabled("Layer %s, %d titik",
                            st.manualLayer == 0 ? "Top" : "Bottom",
                            (int)st.manualPoints.size());
        if (ImGui::Button("Ganti layer (V)", ImVec2(0.0f, 22.0f)))
            st.manualLayer = 1 - st.manualLayer;
        ImGui::SameLine();
        if (ImGui::Button("Batal", ImVec2(0.0f, 22.0f)))
            st.requestManualCancel = true;
    } else {
        ImGui::TextDisabled("Klik pin awal, lalu waypoint, lalu pin akhir.");
    }
}

} // namespace

void drawNavPanel(UiState& st, const Board& board, const std::string& version) {
    if (!st.showNav) return;
    ImGui::SetNextWindowSizeConstraints(ImVec2(212.0f, 300.0f), ImVec2(520.0f, 2000.0f));
    ImGui::Begin("Project", &st.showNav);

    // Identitas dokumen, bukan judul aplikasi.
    ImGui::TextUnformatted("Board");
    ImGui::SameLine();
    ImGui::TextDisabled("%d x %d", st.boardW, st.boardH);
    if (!st.boardFile.empty()) {
        ImGui::TextDisabled("%s%s", st.boardFile.c_str(), st.boardDirty ? " *" : "");
    } else {
        ImGui::TextDisabled("untitled%s", st.boardDirty ? " *" : "");
    }
    ImGui::TextDisabled("Silkroute %s", version.c_str());

    section("Tools");
    toolRow(st, ToolMode::Select, icons::Cursor, "Select", "Esc",
            "Pilih dan geser komponen");
    toolRow(st, ToolMode::Place, icons::Chip, "Place component", "P",
            "Tempatkan komponen baru");
    toolRow(st, ToolMode::ManualRoute, icons::Route, "Track", "M",
            "Rute manual: klik pin awal, waypoint, lalu pin akhir");

    if (st.tool == ToolMode::Place) drawPlaceContext(st);
    if (st.tool == ToolMode::ManualRoute) drawManualContext(st, board);

    section("Library");
    static const char* kinds[] = {"Resistor", "Kapasitor", "LED", "LCD", "Header", "TestPoint"};
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float w = (ImGui::GetContentRegionAvail().x - gap) * 0.5f;
    for (int i = 0; i < 6; ++i) {
        if (i % 2 == 1) ImGui::SameLine();
        const bool active = (st.tool == ToolMode::Place && st.placeKind == i);
        if (paletteButton(kinds[i], active, w, "Pilih jenis lalu klik kanvas")) {
            st.tool = ToolMode::Place;
            st.placeKind = i;
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::BeginTabBar("##objectTabs", ImGuiTabBarFlags_None)) {
        char tab[64];
        std::snprintf(tab, sizeof(tab), "Placed (%d)", (int)board.components.size());
        if (ImGui::BeginTabItem(tab)) {
            if (board.components.empty()) {
                ImGui::TextDisabled("Belum ada komponen.");
                ImGui::TextWrapped("Pilih jenis di Library, lalu klik kanvas.");
            } else {
                const ImGuiTableFlags tf = ImGuiTableFlags_RowBg |
                                           ImGuiTableFlags_BordersInnerH |
                                           ImGuiTableFlags_ScrollY |
                                           ImGuiTableFlags_SizingFixedFit;
                const float h = ImGui::GetContentRegionAvail().y - 2.0f;
                if (ImGui::BeginTable("##placed", 2, tf,
                                      ImVec2(0.0f, h > 48.0f ? h : 48.0f))) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Ref", ImGuiTableColumnFlags_WidthFixed, 50.0f);
                    ImGui::TableSetupColumn("Jenis", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableHeadersRow();
                    for (int i = 0; i < (int)board.components.size(); ++i) {
                        const Component& c = board.components[i];
                        ImGui::PushID(i);
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        const bool selected = (st.selectedComponent == i);
                        if (ImGui::Selectable(c.ref.c_str(), selected,
                                              ImGuiSelectableFlags_SpanAllColumns |
                                                  ImGuiSelectableFlags_AllowOverlap,
                                              ImVec2(0.0f, 20.0f))) {
                            st.selectedComponent = i;
                            st.tool = ToolMode::Select;
                        }
                        ImGui::TableNextColumn();
                        ImGui::TextDisabled("%s", componentKindName(c.kind));
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                }
            }
            ImGui::EndTabItem();
        }

        std::snprintf(tab, sizeof(tab), "Nets (%d)", (int)board.nets.size());
        if (ImGui::BeginTabItem(tab)) {
            if (board.nets.empty()) {
                ImGui::TextDisabled("Belum ada net.");
            } else {
                const ImGuiTableFlags tf = ImGuiTableFlags_RowBg |
                                           ImGuiTableFlags_BordersInnerH |
                                           ImGuiTableFlags_ScrollY |
                                           ImGuiTableFlags_SizingFixedFit;
                const float h = ImGui::GetContentRegionAvail().y - 2.0f;
                if (ImGui::BeginTable("##nets", 3, tf,
                                      ImVec2(0.0f, h > 48.0f ? h : 48.0f))) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Net", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Pin", ImGuiTableColumnFlags_WidthFixed, 28.0f);
                    ImGui::TableSetupColumn("OK", ImGuiTableColumnFlags_WidthFixed, 24.0f);
                    ImGui::TableHeadersRow();
                    for (int i = 0; i < (int)board.nets.size(); ++i) {
                        const Net& net = board.nets[i];
                        ImGui::PushID(i);
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        if (ImGui::Selectable(net.name.c_str(), st.selectedNet == i,
                                              ImGuiSelectableFlags_SpanAllColumns |
                                                  ImGuiSelectableFlags_AllowOverlap,
                                              ImVec2(0.0f, 20.0f))) {
                            st.selectedNet = (st.selectedNet == i) ? -1 : i;
                        }
                        if (ImGui::IsItemHovered()) st.hoverNet = i;
                        ImGui::TableNextColumn();
                        ImGui::TextDisabled("%d", (int)net.pins.size());
                        ImGui::TableNextColumn();
                        if (net.routed)
                            ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "%s",
                                               icons::Check);
                        else
                            ImGui::TextDisabled("-");
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                }
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

} // namespace sr
