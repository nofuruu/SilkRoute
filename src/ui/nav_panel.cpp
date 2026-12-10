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

void drawTextContext(UiState& st) {
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputText("##textValue", st.textValue, sizeof(st.textValue));
    ImGui::TextDisabled("Klik kanvas untuk menempel teks.");
    ImGui::TextDisabled("Ctrl+klik kanvas untuk posisi bebas.");
}

void drawShapeContext(UiState& st) {
    ImGui::Spacing();
    static const char* kinds[] = {"Rectangle", "Circle", "Line"};
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::Combo("##shapeKind", &st.shapeKind, kinds, 3);
    ImGui::Checkbox("Filled", &st.shapeFilled);
    ImGui::TextDisabled("Drag di kanvas untuk menggambar.");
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
    toolRow(st, ToolMode::Text, icons::Text, "Text", "T",
            "Tempatkan teks / label");
    toolRow(st, ToolMode::Shape, icons::Shape, "Shape", "G",
            "Gambar kotak, lingkaran, atau garis");

    if (st.tool == ToolMode::Place) drawPlaceContext(st);
    if (st.tool == ToolMode::ManualRoute) drawManualContext(st, board);
    if (st.tool == ToolMode::Text) drawTextContext(st);
    if (st.tool == ToolMode::Shape) drawShapeContext(st);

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

    if (st.selectedAnnotation != -1) {
        section("Annotation");
        const int a = st.selectedAnnotation;
        if (a >= 0 && a < (int)board.texts.size()) {
            ImGui::TextDisabled("Teks: %s", board.texts[a].text.c_str());
            ImGui::TextDisabled("%d, %d", board.texts[a].x, board.texts[a].y);
        } else if (a <= -2) {
            const int si = -2 - a;
            if (si >= 0 && si < (int)board.shapes.size()) {
                static const char* names[] = {"Rectangle", "Circle", "Line"};
                const BoardShape& s = board.shapes[si];
                ImGui::TextDisabled("Bentuk: %s", names[(int)s.kind]);
                ImGui::TextDisabled("%d,%d - %d,%d", s.x0, s.y0, s.x1, s.y1);
            }
        }
        if (ImGui::SmallButton("Hapus anotasi")) st.requestDeleteAnnotation = true;
        ImGui::Separator();
    }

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
                const bool hasSel = st.selectedNet >= 0 &&
                                    st.selectedNet < (int)board.nets.size();
                const float avail = ImGui::GetContentRegionAvail().y;
                const bool hasFails = !st.failures.empty();
                const float h = avail - (hasSel ? 86.0f : 2.0f) -
                                (hasFails ? 64.0f : 0.0f);
                if (ImGui::BeginTable("##nets", 4, tf,
                                      ImVec2(0.0f, h > 48.0f ? h : 48.0f))) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Net", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Pin", ImGuiTableColumnFlags_WidthFixed, 28.0f);
                    ImGui::TableSetupColumn("OK", ImGuiTableColumnFlags_WidthFixed, 24.0f);
                    ImGui::TableSetupColumn("##aksi", ImGuiTableColumnFlags_WidthFixed, 26.0f);
                    ImGui::TableHeadersRow();
                    for (int i = 0; i < (int)board.nets.size(); ++i) {
                        const Net& net = board.nets[i];
                        ImGui::PushID(i);
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        if (ImGui::Selectable(net.name.c_str(), st.selectedNet == i,
                                              ImGuiSelectableFlags_None,
                                              ImVec2(0.0f, 20.0f))) {
                            st.selectedNet = (st.selectedNet == i) ? -1 : i;
                        }
                        if (ImGui::IsItemHovered()) st.hoverNet = i;
                        ImGui::TableNextColumn();
                        ImGui::TextDisabled("%d", (int)net.pins.size());
                        ImGui::TableNextColumn();
                        if (net.locked) {
                            ImGui::TextColored(ImVec4(0.95f, 0.72f, 0.30f, 1.0f), "%s",
                                               icons::Lock);
                            ImGui::SetItemTooltip("Rute manual terkunci");
                        } else if (net.routed) {
                            ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "%s",
                                               icons::Check);
                        } else {
                            ImGui::TextDisabled("-");
                        }
                        ImGui::TableNextColumn();
                        ImGui::BeginDisabled(st.running || net.route.empty());
                        if (ImGui::SmallButton(icons::Trash)) {
                            st.selectedNet = i;
                            st.requestClearNetRoute = true;
                        }
                        ImGui::EndDisabled();
                        ImGui::SetItemTooltip("Hapus jalur %s", net.name.c_str());
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                }
                if (hasSel) {
                    const int si = st.selectedNet;
                    const Net& net = board.nets[si];
                    ImGui::Spacing();
                    ImGui::Text("%s", net.name.c_str());
                    ImGui::SameLine();
                    ImGui::TextDisabled("· %d pin · %d sel", (int)net.pins.size(),
                                        (int)net.route.size());
                    ImGui::BeginDisabled(st.running || net.route.empty());
                    if (ImGui::Button("Hapus jalur"))
                        st.requestClearNetRoute = true;
                    ImGui::EndDisabled();
                    if (net.locked) {
                        ImGui::SameLine();
                        ImGui::BeginDisabled(st.running);
                        if (ImGui::Button(icons::Unlock)) {
                            st.selectedNet = si;
                            st.requestUnlockNet = true;
                        }
                        ImGui::EndDisabled();
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("Buka kunci agar auto-route boleh menimpa");
                    }
                    ImGui::SameLine();
                    ImGui::BeginDisabled(st.running || net.pins.empty());
                    if (ImGui::Button("Rute manual")) {
                        st.tool = ToolMode::ManualRoute;
                        st.manualActive = true;
                        st.manualNet = si;
                        st.manualLayer = 0;
                        st.manualPoints.assign(1, GridPt{net.pins[0].x, net.pins[0].y, 0});
                        st.toastMsg = "Manual " + net.name + ": klik pin tujuan";
                        st.toastKind = 0;
                        st.toastUntil = st.now + 3.0;
                    }
                    ImGui::EndDisabled();
                    ImGui::TextDisabled("Garis putus-putus = koneksi belum dirutekan.");
                }
                if (!st.failures.empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(0.94f, 0.50f, 0.42f, 1.0f),
                                       "Net bermasalah (%d)", (int)st.failures.size());
                    ImGui::BeginChild("##netfails", ImVec2(0.0f, 48.0f), false,
                                      ImGuiWindowFlags_HorizontalScrollbar);
                    for (const NetFailure& f : st.failures) {
                        if (f.net < 0 || f.net >= (int)board.nets.size()) continue;
                        ImGui::PushID(f.net);
                        char label[192];
                        std::snprintf(label, sizeof(label), "%s — %s",
                                      board.nets[f.net].name.c_str(), f.reason.c_str());
                        if (ImGui::Selectable(label, st.selectedNet == f.net)) {
                            st.selectedNet = f.net;
                            st.requestZoomNet = f.net;
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndChild();
                }
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

} // namespace sr
