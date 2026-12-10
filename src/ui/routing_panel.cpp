#include "ui/routing_panel.hpp"

#include <cstdio>

#include <imgui.h>

#include "ui/icons.hpp"

namespace sr {
namespace {

const char* statusText(RouteStatus s) {
    switch (s) {
        case RouteStatus::Idle:      return "idle";
        case RouteStatus::Running:   return "berjalan";
        case RouteStatus::Done:      return "selesai";
        case RouteStatus::Cancelled: return "dibatalkan";
        case RouteStatus::Failed:    return "gagal verify";
    }
    return "?";
}

} // namespace

void drawRoutingPanel(UiState& st, const std::string& version) {
    if (!st.showRouting) return;
    ImGui::Begin("Routing", &st.showRouting);

    ImGui::TextDisabled("Silkroute %s", version.c_str());
    ImGui::Text("%d net · %d pin · %d net multi-pin", st.netCount, st.pinCount,
                st.multiPinNets);
    if (!st.capacityWarn.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.78f, 0.25f, 1.0f));
        ImGui::TextWrapped("%s %s", icons::Warning, st.capacityWarn.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::Separator();

    if (st.running) ImGui::BeginDisabled();
    char label[96];
    std::snprintf(label, sizeof(label), "%s  Route (R)", icons::Route);
    if (ImGui::Button(label, ImVec2(-1, 0))) st.requestRoute = true;
    ImGui::SetItemTooltip("Route board dengan mode terpilih (R)");
    if (st.running) ImGui::EndDisabled();

    std::snprintf(label, sizeof(label), "%s  Undo", icons::Undo);
    ImGui::BeginDisabled(st.running || !st.canUndo);
    if (ImGui::Button(label)) st.requestUndo = true;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Undo pemindahan pin (Ctrl+Z)");
    ImGui::SameLine();
    std::snprintf(label, sizeof(label), "%s  Redo", icons::Redo);
    ImGui::BeginDisabled(st.running || !st.canRedo);
    if (ImGui::Button(label)) st.requestRedo = true;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Redo pemindahan pin (Ctrl+Y)");

    std::snprintf(label, sizeof(label), "%s  Batal (Esc)", icons::Stop);
    if (st.running) {
        if (ImGui::Button(label, ImVec2(-1, 0))) st.requestCancel = true;
        ImGui::SetItemTooltip("Hentikan routing yang berjalan (Esc)");
    } else {
        ImGui::BeginDisabled();
        ImGui::Button(label, ImVec2(-1, 0));
        ImGui::EndDisabled();
    }

    ImGui::Separator();
    const char* modes[] = {"Cepat", "Seimbang", "Optimal"};
    ImGui::BeginDisabled(st.running);
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##Mode", &st.modeIndex, modes, 3);
    ImGui::EndDisabled();
    ImGui::TextDisabled("Mode routing");

    ImGui::Separator();
    ImGui::Text("Status: %s", statusText(st.status));
    float frac = (st.maxIter > 0) ? (st.dispIter / (float)st.maxIter) : 0.0f;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    char overlay[48];
    std::snprintf(overlay, sizeof(overlay), "%d / %d", (int)(st.dispIter + 0.5f),
                  st.maxIter);
    ImGui::ProgressBar(frac, ImVec2(-1, 0), overlay);
    ImGui::Text("Iterasi: %d", st.iteration);
    ImGui::Text("Overuse: %d", st.progressOverused);
    ImGui::Text("Routed: %d/%d", st.progressRouted, st.netCount);
    if (st.running)
        ImGui::Text("Berjalan: %.1f s", st.routeElapsed);
    else
        ImGui::Text("Waktu routing: %.1f ms", st.routeMs);
    const bool slow = (st.running && st.routeElapsed > 3.0) ||
                      (!st.running && st.routeMs > 3000.0);
    if (slow) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.78f, 0.25f, 1.0f));
        ImGui::TextWrapped("Board besar, gunakan mode Cepat atau Batal");
        ImGui::PopStyleColor();
    }
    if (!st.verifyMsg.empty())
        ImGui::TextWrapped("verify(): %s (%s)", st.verifyOk ? "OK" : "GAGAL",
                           st.verifyMsg.c_str());

    ImGui::End();
}

} // namespace sr
