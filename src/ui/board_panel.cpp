#include "ui/board_panel.hpp"

#include <cstdio>

#include <imgui.h>

#include "ui/icons.hpp"

namespace sr {

void drawBoardPanel(UiState& st, const Board& board) {
    if (!st.showBoard) return;
    ImGui::Begin("Board", &st.showBoard);

    ImGui::Text("Board: %d x %d, %d net", st.boardW, st.boardH, st.netCount);
    ImGui::Text("Via: %d | Panjang: %d sel", st.vias, st.length);
    ImGui::Text("Overuse: %d | Status: %s", st.overused,
                st.routed ? "OK" : "GAGAL");
    ImGui::Text("Zoom: %.2f px/grid", st.zoom);
    char fitLabel[96];
    std::snprintf(fitLabel, sizeof(fitLabel), "%s  Zoom to fit (F)", icons::Fit);
    if (ImGui::Button(fitLabel)) st.requestFit = true;
    ImGui::SetItemTooltip("Muat seluruh board ke kanvas (F)");

    ImGui::Separator();
    ImGui::TextDisabled("%s Layer", icons::Layers);
    ImGui::Checkbox("Top (merah)", &st.showTop);
    ImGui::SetItemTooltip("Tampilkan layer top (1)");
    ImGui::SameLine();
    ImGui::Checkbox("Bottom (biru)", &st.showBottom);
    ImGui::SetItemTooltip("Tampilkan layer bottom (2)");
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat("##topOpacity", &st.topOpacity, 0.0f, 1.0f, "Top %.2f");
    ImGui::SetItemTooltip("Opasitas layer top");
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat("##botOpacity", &st.bottomOpacity, 0.0f, 1.0f, "Bottom %.2f");
    ImGui::SetItemTooltip("Opasitas layer bottom");

    ImGui::Separator();
    ImGui::TextDisabled("Net (%d)", (int)board.nets.size());
    if (ImGui::BeginChild("##nets", ImVec2(0.0f, 170.0f), true)) {
        for (int i = 0; i < (int)board.nets.size(); ++i) {
            const Net& net = board.nets[i];
            ImGui::PushID(i);
            char label[160];
            std::snprintf(label, sizeof(label), "%s  (%d pin)%s", net.name.c_str(),
                          (int)net.pins.size(), net.routed ? "  *" : "");
            if (ImGui::Selectable(label, st.selectedNet == i)) {
                st.selectedNet = (st.selectedNet == i) ? -1 : i;
            }
            if (ImGui::IsItemHovered()) st.hoverNet = i;
            ImGui::PopID();
        }
    }
    ImGui::EndChild();

    if (ImGui::CollapsingHeader("Debug")) {
        ImGui::Text("Frame ke-: %d", st.frameCount);
        ImGui::Text("Rebuild buffer: %d", st.rebuildCount);
        ImGui::Text("Frame terakhir: %.3f ms", st.lastFrameMs);
        ImGui::Text("Rata-rata frame: %.3f ms", st.avgFrameMs);
    }

    ImGui::End();
}

} // namespace sr
