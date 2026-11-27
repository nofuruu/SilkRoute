#include "ui/panel.hpp"

#include <imgui.h>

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

Panel::Panel() {}

void Panel::render(const std::string& version, PanelState& st) {
    lastFrameMs_ = st.lastFrameMs;
    ImGui::Begin("Silkroute");
    ImGui::Text("Versi: %s", version.c_str());
    ImGui::Text("Waktu frame terakhir: %.3f ms", lastFrameMs_);
    ImGui::Text("FPS: %.1f", (lastFrameMs_ > 0.0f) ? (1000.0f / lastFrameMs_) : 0.0f);
    ImGui::Text("Rata-rata frame: %.3f ms", st.avgFrameMs);

    ImGui::Separator();
    if (st.running) ImGui::BeginDisabled();
    if (ImGui::Button("Route")) st.requestRoute = true;
    if (st.running) ImGui::EndDisabled();
    ImGui::SameLine();
    if (!st.running) ImGui::BeginDisabled();
    if (ImGui::Button("Batal")) st.requestCancel = true;
    if (!st.running) ImGui::EndDisabled();

    const char* modes[] = {"Cepat", "Seimbang", "Optimal"};
    if (st.running) ImGui::BeginDisabled();
    ImGui::SetNextItemWidth(140);
    ImGui::Combo("Mode", &st.modeIndex, modes, 3);
    if (st.running) ImGui::EndDisabled();

    ImGui::Text("Status: %s", statusText(st.status));
    ImGui::Text("Iterasi: %d | overuse: %d | routed: %d/%d",
                st.iteration, st.progressOverused, st.progressRouted, st.netCount);
    ImGui::Text("Waktu routing: %.1f ms", st.routeMs);
    if (!st.verifyMsg.empty())
        ImGui::TextWrapped("verify(): %s (%s)", st.verifyOk ? "OK" : "GAGAL", st.verifyMsg.c_str());

    ImGui::Separator();
    ImGui::Text("Layer:");
    ImGui::Checkbox("Top (merah)", &st.showTop);
    ImGui::SameLine();
    ImGui::Checkbox("Bottom (biru)", &st.showBottom);

    ImGui::Separator();
    ImGui::Text("Board: %d x %d, %d net", st.boardW, st.boardH, st.netCount);
    ImGui::Text("Via: %d | Panjang: %d sel | Overuse: %d", st.vias, st.length, st.overused);
    ImGui::Text("Status routing: %s", st.routed ? "OK" : "GAGAL");
    ImGui::Text("Zoom: %.2f px/grid", st.zoom);

    ImGui::Separator();
    ImGui::Text("Debug:");
    ImGui::Text("Frame ke-: %d", st.frameCount);
    ImGui::Text("Rebuild buffer: %d", st.rebuildCount);
    ImGui::TextWrapped("Geser: drag tombol tengah/kanan. Zoom: scroll (berpusat di kursor).");
    ImGui::End();
}

} // namespace sr
