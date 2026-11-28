#include "ui/theme.hpp"

#include <cstdio>
#include <fstream>
#include <string>

#include <imgui.h>

#ifndef SILKROUTE_ASSET_DIR
#define SILKROUTE_ASSET_DIR "assets"
#endif

namespace sr {
namespace {

bool fileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

std::string assetPath(const char* rel) {
    return std::string(SILKROUTE_ASSET_DIR) + "/" + rel;
}

} // namespace

void loadFonts() {
    ImGuiIO& io = ImGui::GetIO();
    const std::string textPath = assetPath("fonts/DejaVuSans.ttf");
    const std::string iconPath = assetPath("fonts/fa-solid-900.ttf");

    ImFont* base = nullptr;
    if (fileExists(textPath))
        base = io.Fonts->AddFontFromFileTTF(textPath.c_str(), 15.0f);
    if (!base) base = io.Fonts->AddFontDefault(); // fallback

    if (fileExists(iconPath)) {
        static const ImWchar iconRanges[] = {0xF000, 0xF8FF, 0};
        ImFontConfig cfg;
        cfg.MergeMode = true;
        cfg.PixelSnapH = true;
        cfg.GlyphMinAdvanceX = 15.0f;
        io.Fonts->AddFontFromFileTTF(iconPath.c_str(), 15.0f, &cfg, iconRanges);
    }
}

void applyTheme(bool dark) {
    ImGuiStyle& s = ImGui::GetStyle();
    if (dark)
        ImGui::StyleColorsDark();
    else
        ImGui::StyleColorsLight();

    // Geometri ringkas: sudut kecil, jarak rapat, tanpa dekorasi berlebih.
    s.WindowRounding = 4.0f;
    s.ChildRounding = 3.0f;
    s.FrameRounding = 3.0f;
    s.PopupRounding = 4.0f;
    s.ScrollbarRounding = 6.0f;
    s.GrabRounding = 3.0f;
    s.TabRounding = 3.0f;

    s.WindowPadding = ImVec2(10.0f, 8.0f);
    s.FramePadding = ImVec2(8.0f, 4.0f);
    s.ItemSpacing = ImVec2(7.0f, 5.0f);
    s.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize = 0.0f;
    s.PopupBorderSize = 1.0f;
    s.ScrollbarSize = 11.0f;
    s.GrabMinSize = 9.0f;

    ImVec4* c = s.Colors;
    // Aksen: biru baja. Dipakai hemat (aktif/terpilih), bukan untuk semua tombol.
    const ImVec4 accent = dark ? ImVec4(0.42f, 0.61f, 0.93f, 1.00f)
                               : ImVec4(0.18f, 0.43f, 0.82f, 1.00f);
    const ImVec4 accentDim = dark ? ImVec4(0.24f, 0.33f, 0.45f, 1.00f)
                                  : ImVec4(0.74f, 0.81f, 0.91f, 1.00f);

    if (dark) {
        c[ImGuiCol_Text] = ImVec4(0.84f, 0.86f, 0.89f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.49f, 0.52f, 0.56f, 1.00f);
        c[ImGuiCol_WindowBg] = ImVec4(0.102f, 0.110f, 0.122f, 1.00f);
        c[ImGuiCol_ChildBg] = ImVec4(0.118f, 0.127f, 0.141f, 1.00f);
        c[ImGuiCol_PopupBg] = ImVec4(0.137f, 0.149f, 0.165f, 0.99f);
        c[ImGuiCol_MenuBarBg] = ImVec4(0.078f, 0.086f, 0.098f, 1.00f);
        c[ImGuiCol_FrameBg] = ImVec4(0.141f, 0.153f, 0.169f, 1.00f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.173f, 0.188f, 0.208f, 1.00f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.204f, 0.224f, 0.251f, 1.00f);
        c[ImGuiCol_TitleBg] = ImVec4(0.090f, 0.098f, 0.110f, 1.00f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.125f, 0.137f, 0.153f, 1.00f);
        c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.090f, 0.098f, 0.110f, 1.00f);
        c[ImGuiCol_Tab] = ImVec4(0.118f, 0.127f, 0.141f, 1.00f);
        c[ImGuiCol_TabHovered] = accentDim;
        c[ImGuiCol_TabActive] = ImVec4(0.157f, 0.173f, 0.196f, 1.00f);
        c[ImGuiCol_TabUnfocused] = ImVec4(0.102f, 0.110f, 0.122f, 1.00f);
        c[ImGuiCol_TabUnfocusedActive] = ImVec4(0.129f, 0.141f, 0.157f, 1.00f);
        c[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.70f);
        c[ImGuiCol_DockingEmptyBg] = ImVec4(0.078f, 0.086f, 0.098f, 1.00f);
        c[ImGuiCol_Border] = ImVec4(0.180f, 0.196f, 0.216f, 0.80f);
        c[ImGuiCol_Separator] = ImVec4(0.180f, 0.196f, 0.216f, 0.70f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0.102f, 0.110f, 0.122f, 1.00f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.235f, 0.251f, 0.275f, 1.00f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.290f, 0.310f, 0.337f, 1.00f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.345f, 0.369f, 0.400f, 1.00f);
        c[ImGuiCol_Button] = ImVec4(0.165f, 0.180f, 0.200f, 1.00f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.212f, 0.231f, 0.259f, 1.00f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.259f, 0.298f, 0.365f, 1.00f);
        c[ImGuiCol_Header] = ImVec4(0.169f, 0.204f, 0.259f, 1.00f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.204f, 0.247f, 0.318f, 1.00f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.235f, 0.290f, 0.376f, 1.00f);
        c[ImGuiCol_ResizeGrip] = ImVec4(0.28f, 0.30f, 0.34f, 0.40f);
        c[ImGuiCol_ResizeGripHovered] = accentDim;
        c[ImGuiCol_ResizeGripActive] = accent;
    } else {
        c[ImGuiCol_Text] = ImVec4(0.137f, 0.149f, 0.169f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.475f, 0.498f, 0.529f, 1.00f);
        c[ImGuiCol_WindowBg] = ImVec4(0.949f, 0.957f, 0.969f, 1.00f);
        c[ImGuiCol_ChildBg] = ImVec4(0.976f, 0.980f, 0.984f, 1.00f);
        c[ImGuiCol_PopupBg] = ImVec4(1.000f, 1.000f, 1.000f, 0.99f);
        c[ImGuiCol_MenuBarBg] = ImVec4(0.910f, 0.922f, 0.937f, 1.00f);
        c[ImGuiCol_FrameBg] = ImVec4(0.882f, 0.894f, 0.910f, 1.00f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.835f, 0.851f, 0.871f, 1.00f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.784f, 0.804f, 0.831f, 1.00f);
        c[ImGuiCol_TitleBg] = ImVec4(0.902f, 0.914f, 0.929f, 1.00f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.855f, 0.871f, 0.890f, 1.00f);
        c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.902f, 0.914f, 0.929f, 1.00f);
        c[ImGuiCol_Tab] = ImVec4(0.902f, 0.914f, 0.929f, 1.00f);
        c[ImGuiCol_TabHovered] = accentDim;
        c[ImGuiCol_TabActive] = ImVec4(0.820f, 0.847f, 0.882f, 1.00f);
        c[ImGuiCol_TabUnfocused] = ImVec4(0.925f, 0.933f, 0.945f, 1.00f);
        c[ImGuiCol_TabUnfocusedActive] = ImVec4(0.890f, 0.902f, 0.918f, 1.00f);
        c[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.60f);
        c[ImGuiCol_DockingEmptyBg] = ImVec4(0.882f, 0.894f, 0.910f, 1.00f);
        c[ImGuiCol_Border] = ImVec4(0.729f, 0.749f, 0.776f, 0.80f);
        c[ImGuiCol_Separator] = ImVec4(0.769f, 0.788f, 0.812f, 0.80f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0.925f, 0.933f, 0.945f, 1.00f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.749f, 0.769f, 0.796f, 1.00f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.678f, 0.702f, 0.733f, 1.00f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.608f, 0.635f, 0.671f, 1.00f);
        c[ImGuiCol_Button] = ImVec4(0.867f, 0.882f, 0.898f, 1.00f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.812f, 0.831f, 0.855f, 1.00f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.745f, 0.788f, 0.851f, 1.00f);
        c[ImGuiCol_Header] = ImVec4(0.804f, 0.847f, 0.910f, 1.00f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.745f, 0.800f, 0.878f, 1.00f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.686f, 0.753f, 0.855f, 1.00f);
        c[ImGuiCol_ResizeGrip] = ImVec4(0.55f, 0.58f, 0.62f, 0.40f);
        c[ImGuiCol_ResizeGripHovered] = accentDim;
        c[ImGuiCol_ResizeGripActive] = accent;
    }

    c[ImGuiCol_CheckMark] = accent;
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = accent;
    c[ImGuiCol_TextSelectedBg] = ImVec4(accent.x, accent.y, accent.z, 0.30f);
    c[ImGuiCol_NavHighlight] = accent;
}

} // namespace sr
