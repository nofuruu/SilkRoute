#include "ui/app_ui.hpp"

#include <cstdio>

#include <imgui.h>
#include <imgui_internal.h>

#include "ui/icons.hpp"

namespace sr {
namespace {

constexpr const char* kDockHost = "##DockHost";
constexpr const char* kCanvasWindow = "Canvas";
constexpr const char* kRoutingWindow = "Routing";
constexpr const char* kBoardWindow = "Board";
constexpr const char* kStatusWindow = "Status";

void buildDefaultLayout(ImGuiID dockId, const ImVec2& size) {
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockId, size);

    ImGuiID center = dockId;
    ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.12f, nullptr, &center);
    ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.24f, nullptr, &center);
    ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.30f, nullptr, &center);

    ImGui::DockBuilderDockWindow(kCanvasWindow, center);
    ImGui::DockBuilderDockWindow(kRoutingWindow, left);
    ImGui::DockBuilderDockWindow(kBoardWindow, right);
    ImGui::DockBuilderDockWindow(kStatusWindow, bottom);

    ImGui::DockBuilderFinish(dockId);
}

} // namespace

void drawMainMenuBar(UiState& st) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        // File I/O penuh ditambahkan pada Fase 5; menu tetap ada agar konsisten.
        char label[96];
        std::snprintf(label, sizeof(label), "%s  New board", icons::NewFile);
        ImGui::MenuItem(label, "Ctrl+N", false, true);
        if (ImGui::IsItemClicked()) st.requestNew = true;
        std::snprintf(label, sizeof(label), "%s  Open...", icons::Open);
        ImGui::MenuItem(label, "Ctrl+O", false, true);
        if (ImGui::IsItemClicked()) st.requestOpen = true;
        std::snprintf(label, sizeof(label), "%s  Save", icons::Save);
        ImGui::MenuItem(label, "Ctrl+S", false, true);
        if (ImGui::IsItemClicked()) st.requestSave = true;
        std::snprintf(label, sizeof(label), "%s  Save As...", icons::Save);
        ImGui::MenuItem(label, nullptr, false, true);
        if (ImGui::IsItemClicked()) st.requestSaveAs = true;
        std::snprintf(label, sizeof(label), "%s  Export SVG...", icons::Export);
        ImGui::MenuItem(label, nullptr, false, true);
        if (ImGui::IsItemClicked()) st.requestExportSvg = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Routing", nullptr, &st.showRouting);
        ImGui::MenuItem("Board", nullptr, &st.showBoard);
        ImGui::MenuItem("Status", nullptr, &st.showStatus);
        ImGui::Separator();
        char label[96];
        std::snprintf(label, sizeof(label), "%s  Zoom to fit", icons::Fit);
        if (ImGui::MenuItem(label, "F")) st.requestFit = true;
        bool light = !st.darkTheme;
        std::snprintf(label, sizeof(label), "%s  Tema terang",
                      light ? icons::Sun : icons::Moon);
        if (ImGui::MenuItem(label, nullptr, &light)) {
            st.darkTheme = !light;
            st.themeDirty = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Reset layout")) {
            st.requestResetLayout = true;
            st.requestFit = true;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        static bool openAbout = false;
        if (ImGui::MenuItem("Tentang Silkroute")) openAbout = true;
        if (openAbout) {
            ImGui::OpenPopup("Tentang Silkroute");
            openAbout = false;
        }
        if (ImGui::BeginPopupModal("Tentang Silkroute", nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Silkroute - CAD PCB auto-router");
            ImGui::Separator();
            ImGui::TextUnformatted("Router A* + PathFinder (headless) dengan GUI ImGui.");
            if (ImGui::Button("Tutup")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void drawDockSpace(UiState& st) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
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

    const ImGuiID dockId = ImGui::GetID("SilkrouteDockSpace");
    const bool needsBuild = (ImGui::DockBuilderGetNode(dockId) == nullptr) || st.requestResetLayout;
    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    if (needsBuild) {
        buildDefaultLayout(dockId, vp->WorkSize);
        st.requestResetLayout = false;
    }

    ImGui::End();
}

} // namespace sr
