#include "ui/board_panel.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include <imgui.h>

#include "core/components/component.hpp"
#include "core/drc.hpp"
#include "render/board_renderer.hpp"
#include "ui/i18n.hpp"

namespace sr {
namespace {

void section(const char* label) {
    ImGui::Spacing();
    ImGui::TextDisabled("%s", label);
    ImGui::Separator();
}

void boardSummary(const UiState& st) {
    if (!ImGui::BeginTable("##boardStats", 2,
                           ImGuiTableFlags_SizingFixedFit)) {
        return;
    }
    ImGui::TableSetupColumn("k", ImGuiTableColumnFlags_WidthFixed, 86.0f);
    ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);

    auto row = [](const char* k, const char* v) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", k);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(v);
    };

    char buf[64];
    std::snprintf(buf, sizeof(buf), "%d x %d", st.boardW, st.boardH);
    row("Size", buf);
    std::snprintf(buf, sizeof(buf), "%d", st.netCount);
    row("Net", buf);
    std::snprintf(buf, sizeof(buf), "%d", st.singlePinNets);
    row("1-pin", buf);
    std::snprintf(buf, sizeof(buf), "%d", st.vias);
    row("Via", buf);
    std::snprintf(buf, sizeof(buf), "%d", st.length);
    row("Length", buf);

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextDisabled("Overuse");
    ImGui::TableNextColumn();
    if (st.overused == 0)
        ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "0");
    else
        ImGui::TextColored(ImVec4(0.86f, 0.47f, 0.40f, 1.0f), "%d", st.overused);

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextDisabled("Verify");
    ImGui::TableNextColumn();
    if (st.verifyMsg.empty())
        ImGui::TextDisabled("-");
    else if (st.verifyOk)
        ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "PASS");
    else
        ImGui::TextColored(ImVec4(0.86f, 0.47f, 0.40f, 1.0f), "FAIL");

    ImGui::EndTable();
}

void layerRow(const char* id, const ImVec4& color, const char* name,
              bool* visible, float* opacity, const char* tip,
              float* editColor, bool* hasOverride) {
    ImGui::PushID(id);
    if (editColor) {
        ImGui::SetNextItemWidth(34.0f);
        if (ImGui::ColorEdit3("##swatch", editColor,
                              ImGuiColorEditFlags_NoInputs |
                                  ImGuiColorEditFlags_NoLabel)) {
            if (hasOverride) *hasOverride = true;
        }
        ImGui::SetItemTooltip("%s", tip);
    } else {
        ImGui::ColorButton("##swatch", color,
                           ImGuiColorEditFlags_NoTooltip |
                               ImGuiColorEditFlags_NoDragDrop,
                           ImVec2(11.0f, 11.0f));
    }
    if (hasOverride && *hasOverride) {
        ImGui::SameLine(0.0f, 4.0f);
        if (ImGui::SmallButton("x")) *hasOverride = false;
        ImGui::SetItemTooltip("%s", tr("Use default layer color"));
    }
    ImGui::SameLine(0.0f, 6.0f);
    ImGui::Checkbox(name, visible);
    ImGui::SetItemTooltip("%s", tip);
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##opacity", opacity, 0.0f, 1.0f, "%.2f");
    ImGui::SetItemTooltip("Opacity");
    ImGui::PopID();
}

} // namespace

void drawBoardPanel(UiState& st, Board& board) {
    if (!st.showBoard) return;
    ImGui::SetNextWindowSizeConstraints(ImVec2(248.0f, 320.0f), ImVec2(560.0f, 2000.0f));
    ImGui::Begin("Inspector", &st.showBoard);

    section("Board");
    boardSummary(st);

    section(tr("Selection"));
    if (st.selectedComponent >= 0 &&
        st.selectedComponent < (int)board.components.size()) {
        Component& c = board.components[st.selectedComponent];
        ImGui::Text("%s", c.ref.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%s", componentKindDisplayName(c.kind));

        if (ImGui::BeginTable("##componentProps", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("k", ImGuiTableColumnFlags_WidthFixed, 62.0f);
            ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Pos");
            ImGui::TableNextColumn();
            ImGui::Text("%d, %d", c.x, c.y);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Rot");
            ImGui::TableNextColumn();
            ImGui::Text("%d°", c.rotation);
            ImGui::EndTable();
        }
        const float bw = (ImGui::GetContentRegionAvail().x -
                          ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (ImGui::Button(tr("Rotate 90°"), ImVec2(bw, 0.0f)))
            st.requestRotateComponent = true;
        ImGui::SameLine();
        if (ImGui::Button(tr("Delete component"), ImVec2(bw, 0.0f)))
            st.requestDeleteComponent = true;

        ImGui::Spacing();
        static int lastComp = -1;
        static char bufs[32][128] = {};
        const int pinCount = componentPinCount(c);
        if (lastComp != st.selectedComponent) {
            lastComp = st.selectedComponent;
            for (int i = 0; i < pinCount && i < 32; ++i)
                std::snprintf(bufs[i], sizeof(bufs[i]), "%s", c.netNames[i].c_str());
        }
        const ComponentSpec& spec = componentSpec(c.kind);
        if (ImGui::BeginTable("##pins", 2,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Pin", ImGuiTableColumnFlags_WidthFixed, 72.0f);
            ImGui::TableSetupColumn("Net", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();
            for (int i = 0; i < pinCount && i < 32; ++i) {
                const GridPt p = componentPinWorld(c, i);
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", spec.pins[i].name);
                ImGui::SetItemTooltip("(%d, %d)", p.x, p.y);
                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(-1.0f);
                bool commit = ImGui::InputText("##net", bufs[i], sizeof(bufs[i]),
                                               ImGuiInputTextFlags_EnterReturnsTrue);
                if (ImGui::IsItemDeactivatedAfterEdit()) commit = true;
                if (commit && bufs[i][0] != '\0') {
                    st.setPinNetComp = st.selectedComponent;
                    st.setPinNetPin = i;
                    std::strncpy(st.setPinNetName, bufs[i], sizeof(st.setPinNetName) - 1);
                    st.setPinNetName[sizeof(st.setPinNetName) - 1] = '\0';
                    st.requestSetPinNet = true;
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    } else if (st.selectedAnnotation != -1) {
        const int a = st.selectedAnnotation;
        if (a >= 0 && a < (int)board.texts.size()) {
            BoardText& t = board.texts[a];
            ImGui::TextDisabled("%s", tr("Text"));
            ImGui::SameLine();
            ImGui::TextDisabled("%d, %d", t.x, t.y);
            static int lastTextIdx = -1;
            static char textBuf[256] = {};
            if (lastTextIdx != a) {
                lastTextIdx = a;
                std::snprintf(textBuf, sizeof(textBuf), "%s", t.text.c_str());
            }
            ImGui::SetNextItemWidth(-1.0f);
            bool commit = ImGui::InputText("##annContent", textBuf, sizeof(textBuf),
                                           ImGuiInputTextFlags_EnterReturnsTrue);
            if (ImGui::IsItemDeactivatedAfterEdit()) commit = true;
            if (commit) {
                t.text = textBuf;
                st.requestBoardChanged = true;
            }

            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::SliderFloat("##annSize", &t.size, 0.3f, 8.0f, "Size %.1f"))
                st.requestBoardChanged = true;
            ImGui::Spacing();
            if (ImGui::Button(tr("Delete"), ImVec2(-1.0f, 0.0f))) st.requestDeleteAnnotation = true;
        } else if (a <= -2) {
            const int si = -2 - a;
            if (si >= 0 && si < (int)board.shapes.size()) {
                BoardShape& s = board.shapes[si];
                static const char* names[] = {"Rectangle", "Circle", "Line"};
                ImGui::TextDisabled("%s", names[std::clamp((int)s.kind, 0, 2)]);
                ImGui::TextDisabled("%d,%d - %d,%d", s.x0, s.y0, s.x1, s.y1);
                if (ImGui::Checkbox("Filled", &s.filled)) st.requestBoardChanged = true;
                int box[4] = {s.x0, s.y0, s.x1, s.y1};
                ImGui::SetNextItemWidth(-1.0f);
                if (ImGui::DragInt4("##annBox", box, 0.2f, 0, 1000000, "%d")) {
                    s.x0 = std::clamp(std::min(box[0], box[2]), 0, std::max(0, board.w - 1));
                    s.x1 = std::clamp(std::max(box[0], box[2]), 0, std::max(0, board.w - 1));
                    s.y0 = std::clamp(std::min(box[1], box[3]), 0, std::max(0, board.h - 1));
                    s.y1 = std::clamp(std::max(box[1], box[3]), 0, std::max(0, board.h - 1));
                    st.requestBoardChanged = true;
                }
                ImGui::Spacing();
                if (ImGui::Button(tr("Delete"), ImVec2(-1.0f, 0.0f))) st.requestDeleteAnnotation = true;
            }
        }
    } else {
        ImGui::TextDisabled("%s", tr("Nothing selected."));
    }

    section(tr("Display"));
    {
        const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        const ImVec4 darkText(0.09f, 0.09f, 0.09f, 1.0f);
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float bw = (ImGui::GetContentRegionAvail().x - gap) * 0.5f;
        auto viewButton = [&](BoardSkin skin, const char* label, const char* tip) {
            const bool active = (st.skin == skin);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, accent);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
                ImGui::PushStyleColor(ImGuiCol_Text, st.darkTheme ? darkText
                                                                  : ImVec4(1, 1, 1, 1));
            }
            const bool clicked = ImGui::Button(label, ImVec2(bw, 24.0f));
            if (active) ImGui::PopStyleColor(4);
            ImGui::SetItemTooltip("%s", tip);
            if (clicked) st.skin = skin;
            return clicked;
        };
        viewButton(BoardSkin::Protoboard, "Protoboard", "Protoboard view");
        ImGui::SameLine();
        viewButton(BoardSkin::Pcb, "PCB", "PCB view");
    }
    ImGui::Checkbox("Grid", &st.showGrid);

    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("Layers"));
    const BoardPalette pal = boardPalette(st.skin, st.darkTheme);
    const int shownLayers = std::min(board.layers, BoardRenderer::kMaxLayers);
    for (int l = 0; l < shownLayers; ++l) {
        char id[16], name[16], tip[32];
        if (l == 0) std::snprintf(name, sizeof(name), "Top");
        else if (l == board.layers - 1) std::snprintf(name, sizeof(name), "Bottom");
        else std::snprintf(name, sizeof(name), "In%d", l);
        float c[3];
        layerCopperColor(pal, l, board.layers, c);
        if (!st.hasLayerColor[l])
            for (int i = 0; i < 3; ++i) st.layerColor[l][i] = c[i];
        std::snprintf(id, sizeof(id), "layer%d", l);
        std::snprintf(tip, sizeof(tip), "%s (%d)", name, l + 1);
        layerRow(id, ImVec4(c[0], c[1], c[2], 1.0f), name, &st.showLayer[l],
                 &st.layerOpacity[l], tip, st.layerColor[l],
                 &st.hasLayerColor[l]);
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("Visual width"));
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##trackWidth", &st.trackWidth, 0.08f, 0.50f, "%.2f");
    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("Design rules"));
    int ruleW = board.rules.trackWidth;
    int ruleC = board.rules.clearance;
    st.ruleTrackWidth = ruleW;
    st.ruleClearance = ruleC;
    ImGui::SetNextItemWidth(-1.0f);
    char widthFmt[64], clearFmt[64];
    std::snprintf(widthFmt, sizeof(widthFmt), "%s %%d", tr("Copper width"));
    std::snprintf(clearFmt, sizeof(clearFmt), "%s %%d", tr("Clearance"));
    if (ImGui::SliderInt("##ruleWidth", &ruleW, 1, 3, widthFmt)) {
        st.ruleTrackWidth = ruleW;
        board.rules.trackWidth = ruleW;
        st.boardDirty = true;
        st.drcRan = false;
    }
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::SliderInt("##ruleClear", &ruleC, 0, 3, clearFmt)) {
        st.ruleClearance = ruleC;
        board.rules.clearance = ruleC;
        st.boardDirty = true;
        st.drcRan = false;
    }
    if (ImGui::Button(tr("Run DRC"), ImVec2(-1.0f, 0.0f))) {
        const DrcResult r = runDrc(board);
        st.drcRan = true;
        st.drcOk = r.ok;
        st.drcViolations = r.violationCount;
        st.drcMsg = r.message;
        st.drcDetail.clear();
        const size_t shown = std::min<size_t>(r.violations.size(), 5);
        for (size_t i = 0; i < shown; ++i) {
            const DrcViolation& v = r.violations[i];
            auto nameOf = [&](int idx) -> const char* {
                return (idx >= 0 && idx < (int)board.nets.size())
                           ? board.nets[idx].name.c_str()
                           : "?";
            };
            char line[160];
            if (v.reason == "overlap")
                std::snprintf(line, sizeof(line), "%s / %s @ (%d,%d) L%d overlap",
                              nameOf(v.netA), nameOf(v.netB), v.x, v.y, v.l);
            else
                std::snprintf(line, sizeof(line), "%s / %s @ (%d,%d) L%d clearance",
                              nameOf(v.netA), nameOf(v.netB), v.x, v.y, v.l);
            if (!st.drcDetail.empty()) st.drcDetail += "\n";
            st.drcDetail += line;
        }
    }
    if (st.drcRan) {
        ImGui::TextColored(st.drcOk ? ImVec4(0.42f, 0.75f, 0.55f, 1.0f)
                                    : ImVec4(0.86f, 0.47f, 0.40f, 1.0f),
                           "%s", st.drcMsg.c_str());
        if (!st.drcDetail.empty()) ImGui::TextDisabled("%s", st.drcDetail.c_str());
    }

    ImGui::Checkbox(tr("Net labels"), &st.showNetLabels);
    ImGui::Checkbox(tr("Ref labels"), &st.showComponentLabels);
    ImGui::Checkbox(tr("Ratlines"), &st.showRatlines);

    ImGui::End();
}

} // namespace sr
