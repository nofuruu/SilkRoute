#include "ui/nav_panel.hpp"

#include <cstdio>

#include <imgui.h>

#include "core/components/component.hpp"
#include "ui/i18n.hpp"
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

void drawPlaceContext(UiState& st) {
    ImGui::Spacing();
    if (ImGui::Button(tr("Rotate 90°"))) st.placeRotation = (st.placeRotation + 90) % 360;
    ImGui::SameLine();
    if (ImGui::Button("Esc")) st.tool = ToolMode::Select;
}

void drawManualContext(UiState& st, const Board& board) {
    ImGui::Spacing();
    if (st.manualActive && st.manualNet >= 0 &&
        st.manualNet < (int)board.nets.size()) {
        const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        ImGui::TextColored(accent, "%s", board.nets[st.manualNet].name.c_str());
        ImGui::TextDisabled("%s · %d",
                            st.manualLayer == 0 ? "Top" : "Bottom",
                            (int)st.manualPoints.size());
        if (ImGui::Button("Layer (V)", ImVec2(0.0f, 22.0f)))
            st.manualLayer = 1 - st.manualLayer;
        ImGui::SameLine();
        if (ImGui::Button(tr("Cancel"), ImVec2(0.0f, 22.0f)))
            st.requestManualCancel = true;
    } else {
        ImGui::TextDisabled("%s", tr("Click a pin to start"));
    }
}

void drawTextContext(UiState& st) {
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputText("##textValue", st.textValue, sizeof(st.textValue));
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##textSize", &st.textSize, 0.5f, 6.0f, "Size %.1f");
}

void drawShapeContext(UiState& st) {
    ImGui::Spacing();
    static const char* kinds[] = {"Rectangle", "Circle", "Line"};
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::Combo("##shapeKind", &st.shapeKind, kinds, 3);
    ImGui::Checkbox("Filled", &st.shapeFilled);
}

} // namespace

void drawNavPanel(UiState& st, const Board& board, const std::string& version) {
    (void)version;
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

    section("Tools");
    toolRow(st, ToolMode::Select, icons::Cursor, tr("Select"), "Esc", "Select");
    toolRow(st, ToolMode::Place, icons::Chip, tr("Place"), "P", "Place component");
    toolRow(st, ToolMode::ManualRoute, icons::Route, tr("Track"), "M", "Manual route");
    toolRow(st, ToolMode::Text, icons::Text, tr("Text"), "T", "Text");
    toolRow(st, ToolMode::Shape, icons::Shape, tr("Shape"), "G", "Shape");

    if (st.tool == ToolMode::Place) drawPlaceContext(st);
    if (st.tool == ToolMode::ManualRoute) drawManualContext(st, board);
    if (st.tool == ToolMode::Text) drawTextContext(st);
    if (st.tool == ToolMode::Shape) drawShapeContext(st);

    ImGui::Spacing();
    ImGui::Separator();

    if (st.selectedAnnotation != -1) {
        section("Annotation");
        const int a = st.selectedAnnotation;
        if (a >= 0 && a < (int)board.texts.size()) {
            ImGui::TextDisabled("%s", board.texts[a].text.c_str());
            ImGui::TextDisabled("%d, %d", board.texts[a].x, board.texts[a].y);
        } else if (a <= -2) {
            const int si = -2 - a;
            if (si >= 0 && si < (int)board.shapes.size()) {
                static const char* names[] = {"Rectangle", "Circle", "Line"};
                const BoardShape& s = board.shapes[si];
                ImGui::TextDisabled("%s", names[(int)s.kind]);
                ImGui::TextDisabled("%d,%d - %d,%d", s.x0, s.y0, s.x1, s.y1);
            }
        }
        if (ImGui::Button(tr("Delete"))) st.requestDeleteAnnotation = true;
        ImGui::Separator();
    }

    if (ImGui::BeginTabBar("##objectTabs", ImGuiTabBarFlags_None)) {
        char tab[64];
        std::snprintf(tab, sizeof(tab), "%s (%d)", tr("Placed"), (int)board.components.size());
        if (ImGui::BeginTabItem(tab)) {
            if (board.components.empty()) {
                ImGui::TextDisabled("%s", tr("No components."));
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
                    ImGui::TableSetupColumn(tr("Type"), ImGuiTableColumnFlags_WidthStretch);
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

        std::snprintf(tab, sizeof(tab), "%s (%d)", tr("Nets"), (int)board.nets.size());
        if (ImGui::BeginTabItem(tab)) {
            if (board.nets.empty()) {
                ImGui::TextDisabled("%s", tr("No nets."));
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
                            ImGui::SetItemTooltip("Manual route locked");
                        } else if (net.routed) {
                            ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "%s",
                                               icons::Check);
                        } else {
                            ImGui::TextDisabled("-");
                        }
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
                    ImGui::TextDisabled("%d pin · %d cells", (int)net.pins.size(),
                                        (int)net.route.size());
                    ImGui::BeginDisabled(st.running || net.route.empty());
                    if (ImGui::Button(tr("Delete route"), ImVec2(-1.0f, 0.0f)))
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

                    }
                    ImGui::SameLine();
                    ImGui::BeginDisabled(st.running || net.pins.empty());
                    if (ImGui::Button(tr("Manual route"))) {
                        st.tool = ToolMode::ManualRoute;
                        st.manualActive = true;
                        st.manualNet = si;
                        st.manualLayer = 0;
                        st.manualPoints.assign(1, GridPt{net.pins[0].x, net.pins[0].y, 0});
                        st.toastMsg = "Manual " + net.name + ": click target pin";
                        st.toastKind = 0;
                        st.toastUntil = st.now + 3.0;
                    }
                    ImGui::EndDisabled();
                    ImGui::Spacing();
                    {
                        static int lastColorNet = -2;
                        if (lastColorNet != si) {
                            lastColorNet = si;
                            st.netColorIsAuto = !net.hasColor;
                            if (net.hasColor)
                                for (int i = 0; i < 3; ++i)
                                    st.netColorEdit[i] = net.color[i];
                        }
                        ImGui::TextDisabled("%s", tr("Route color"));
                        ImGui::SameLine();
                        ImGui::SetNextItemWidth(120.0f);
                        const bool changed = ImGui::ColorEdit3(
                            "##netColor", st.netColorEdit,
                            ImGuiColorEditFlags_NoInputs);
                        if (changed && ImGui::IsItemDeactivatedAfterEdit()) {
                            st.netColorIsAuto = false;
                            st.requestSetNetColor = true;
                        }
                        if (!st.netColorIsAuto) {
                            ImGui::SameLine();
                            if (ImGui::SmallButton(tr("Auto"))) {
                                st.netColorIsAuto = true;
                                st.requestSetNetColor = true;
                            }
                            ImGui::SetItemTooltip("%s", tr("Use layer default color"));
                        }
                    }
                }
                if (!st.failures.empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(0.94f, 0.50f, 0.42f, 1.0f),
                                       "%s (%d)", tr("Failed nets"),
                                       (int)st.failures.size());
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
