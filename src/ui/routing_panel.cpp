#include "ui/routing_panel.hpp"

#include <cstdio>

#include <imgui.h>

#include "ui/i18n.hpp"
#include "ui/icons.hpp"

namespace sr {
namespace {

const char* statusText(RouteStatus s) {
    switch (s) {
        case RouteStatus::Idle:      return "idle";
        case RouteStatus::Running:   return "berjalan";
        case RouteStatus::Done:      return "done";
        case RouteStatus::Cancelled: return "cancelled";
        case RouteStatus::Failed:    return "failed";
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
    ImGui::SetItemTooltip("Route (R)");
    if (st.running) ImGui::EndDisabled();

    ImGui::BeginDisabled(st.running || st.autoRouted <= 0);
    if (ImGui::Button(tr("Clear all routes"), ImVec2(-1, 0)))
        st.requestClearRoutes = true;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("%s", tr("Remove every auto-routed trace (manual routes kept)"));
    ImGui::BeginDisabled(st.running || st.multiPinNets <= 0);
    if (ImGui::Button(tr("Undo all routes & retry"), ImVec2(-1, 0)))
        st.requestRetryRoute = true;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("%s", tr("Clear routes then route again with the current mode"));

    std::snprintf(label, sizeof(label), "%s  Undo", icons::Undo);
    ImGui::BeginDisabled(st.running || !st.canUndo);
    if (ImGui::Button(label)) st.requestUndo = true;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Undo last change (Ctrl+Z)");
    ImGui::SameLine();
    std::snprintf(label, sizeof(label), "%s  Redo", icons::Redo);
    ImGui::BeginDisabled(st.running || !st.canRedo);
    if (ImGui::Button(label)) st.requestRedo = true;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Redo last change (Ctrl+Y)");

    std::snprintf(label, sizeof(label), "%s  Cancel (Esc)", icons::Stop);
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
        ImGui::TextWrapped("Large board: use Fast mode or Cancel");
        ImGui::PopStyleColor();
    }
    if (!st.verifyMsg.empty())
        ImGui::TextWrapped("verify(): %s (%s)", st.verifyOk ? "OK" : "GAGAL",
                           st.verifyMsg.c_str());

    ImGui::End();
}

} // namespace sr
