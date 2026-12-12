#include "ui/board_panel.hpp"

#include <cstdio>
#include <cstring>

#include <imgui.h>

#include "core/components/component.hpp"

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
    row("Ukuran", buf);
    std::snprintf(buf, sizeof(buf), "%d", st.netCount);
    row("Net", buf);
    std::snprintf(buf, sizeof(buf), "%d", st.vias);
    row("Via", buf);
    std::snprintf(buf, sizeof(buf), "%d sel", st.length);
    row("Panjang", buf);
    std::snprintf(buf, sizeof(buf), "%.2f px", st.zoom);
    row("Zoom", buf);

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
        ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "LULUS");
    else
        ImGui::TextColored(ImVec4(0.86f, 0.47f, 0.40f, 1.0f), "GAGAL");

    ImGui::EndTable();
}

void layerRow(const char* id, const ImVec4& color, const char* name,
              bool* visible, float* opacity, const char* tip) {
    ImGui::PushID(id);
    ImGui::ColorButton("##swatch", color,
                       ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop,
                       ImVec2(11.0f, 11.0f));
    ImGui::SameLine(0.0f, 6.0f);
    ImGui::Checkbox(name, visible);
    ImGui::SetItemTooltip("%s", tip);
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##opacity", opacity, 0.0f, 1.0f, "%.2f");
    ImGui::SetItemTooltip("Opasitas layer");
    ImGui::PopID();
}

} // namespace

void drawBoardPanel(UiState& st, Board& board) {
    if (!st.showBoard) return;
    ImGui::SetNextWindowSizeConstraints(ImVec2(248.0f, 320.0f), ImVec2(560.0f, 2000.0f));
    ImGui::Begin("Inspector", &st.showBoard);

    section("Board");
    boardSummary(st);

    section("Selection");
    if (st.selectedComponent >= 0 &&
        st.selectedComponent < (int)board.components.size()) {
        Component& c = board.components[st.selectedComponent];
        ImGui::Text("%s", c.ref.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%s", componentKindName(c.kind));

        if (ImGui::BeginTable("##componentProps", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("k", ImGuiTableColumnFlags_WidthFixed, 62.0f);
            ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Posisi");
            ImGui::TableNextColumn();
            ImGui::Text("%d, %d", c.x, c.y);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Rotasi");
            ImGui::TableNextColumn();
            ImGui::Text("%d deg", c.rotation);
            ImGui::EndTable();
        }
        if (ImGui::SmallButton("Putar 90")) st.requestRotateComponent = true;
        ImGui::SameLine();
        if (ImGui::SmallButton("Hapus")) st.requestDeleteComponent = true;

        ImGui::Spacing();
        static int lastComp = -1;
        static char bufs[8][128] = {};
        const int pinCount = componentPinCount(c);
        if (lastComp != st.selectedComponent) {
            lastComp = st.selectedComponent;
            for (int i = 0; i < pinCount && i < 8; ++i)
                std::snprintf(bufs[i], sizeof(bufs[i]), "%s", c.netNames[i].c_str());
        }
        const ComponentSpec& spec = componentSpec(c.kind);
        if (ImGui::BeginTable("##pins", 2,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Pin", ImGuiTableColumnFlags_WidthFixed, 72.0f);
            ImGui::TableSetupColumn("Net", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();
            for (int i = 0; i < pinCount && i < 8; ++i) {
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
    } else {
        ImGui::TextDisabled("Belum ada yang dipilih.");
        ImGui::TextWrapped("Klik komponen di kanvas atau pilih baris di tab Placed.");
    }

    section("Tampilan");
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
        viewButton(BoardSkin::Protoboard, "Protoboard",
                   "Tampilan editor; warna mengikuti tema terang/gelap");
        ImGui::SameLine();
        viewButton(BoardSkin::Pcb, "PCB hijau",
                   "Tampilan papan PCB: solder mask hijau + silkscreen putih");
    }
    ImGui::Checkbox("Grid", &st.showGrid);
    ImGui::SetItemTooltip("Tampilkan grid koordinat di atas board.");
    ImGui::Spacing();
    ImGui::TextDisabled("Layers");
    layerRow("top", ImVec4(0.78f, 0.32f, 0.27f, 1.0f), "Top",
             &st.showTop, &st.topOpacity, "Tampilkan layer top (1)");
    layerRow("bottom", ImVec4(0.32f, 0.55f, 0.82f, 1.0f), "Bottom",
             &st.showBottom, &st.bottomOpacity, "Tampilkan layer bottom (2)");
    ImGui::Spacing();
    ImGui::TextDisabled("Lebar jalur");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##trackWidth", &st.trackWidth, 0.08f, 0.50f, "%.2f sel");
    ImGui::SetItemTooltip("Lebar visual jalur tembaga (fraksi satu sel grid).");
    ImGui::Checkbox("Label net", &st.showNetLabels);
    ImGui::SetItemTooltip("Tampilkan nama net di dekat pin.");
    ImGui::Checkbox("Ratline", &st.showRatlines);
    ImGui::SetItemTooltip("Garis putus-putus antar pin yang belum tersambung.");

    section("Routing");
    const char* modes[] = {"Cepat", "Seimbang", "Optimal"};
    ImGui::TextDisabled("Mode %s", modes[st.modeIndex]);

    float frac = (st.maxIter > 0) ? (st.dispIter / (float)st.maxIter) : 0.0f;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    char overlay[48];
    std::snprintf(overlay, sizeof(overlay), "%d / %d",
                  (int)(st.dispIter + 0.5f), st.maxIter);
    ImGui::ProgressBar(frac, ImVec2(-1.0f, 0.0f), overlay);
    ImGui::TextDisabled("Iter %d   Overuse %d   Routed %d/%d",
                        st.iteration, st.progressOverused, st.progressRouted, st.netCount);
    if (st.running)
        ImGui::TextDisabled("Berjalan %.1f s", st.routeElapsed);
    else
        ImGui::TextDisabled("Waktu %.1f ms", st.routeMs);
    if (!st.verifyMsg.empty()) {
        if (st.verifyOk)
            ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.55f, 1.0f), "verify: %s",
                               st.verifyMsg.c_str());
        else
            ImGui::TextColored(ImVec4(0.86f, 0.47f, 0.40f, 1.0f), "verify: %s",
                               st.verifyMsg.c_str());
    }

    ImGui::End();
}

} // namespace sr
