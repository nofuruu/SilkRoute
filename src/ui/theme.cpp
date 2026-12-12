#include "ui/theme.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <imgui.h>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#ifndef SILKROUTE_ASSET_DIR
#define SILKROUTE_ASSET_DIR "assets"
#endif

namespace sr {
namespace {

bool fileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

std::filesystem::path executableDir() {
#if defined(_WIN32)
    char buf[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH)
        return std::filesystem::path(buf).parent_path();
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string buf(size, '\0');
    if (_NSGetExecutablePath(buf.data(), &size) == 0)
        return std::filesystem::path(buf).parent_path();
#else
    std::error_code ec;
    const auto self = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (!ec) return self.parent_path();
#endif
    return {};
}

const std::string& assetRoot() {
    static const std::string root = [] {
        std::vector<std::filesystem::path> candidates;
        const auto exe = executableDir();
        if (!exe.empty()) {
            candidates.push_back(exe / "assets");
            candidates.push_back(exe.parent_path() / "assets");
        }
        candidates.push_back(std::filesystem::path(SILKROUTE_ASSET_DIR));
        std::error_code ec;
        const auto cwd = std::filesystem::current_path(ec);
        if (!ec) candidates.push_back(cwd / "assets");
        for (const auto& c : candidates) {
            if (fileExists((c / "fonts" / "DejaVuSans.ttf").string()))
                return c.string();
        }
        return std::string(SILKROUTE_ASSET_DIR);
    }();
    return root;
}

std::string assetPath(const char* rel) {
    return assetRoot() + "/" + rel;
}

} // namespace

void loadFonts() {
    ImGuiIO& io = ImGui::GetIO();
    const std::string textPath = assetPath("fonts/DejaVuSans.ttf");
    const std::string iconPath = assetPath("fonts/fa-solid-900.ttf");

    ImFont* base = nullptr;
    if (fileExists(textPath))
        base = io.Fonts->AddFontFromFileTTF(textPath.c_str(), 15.0f);
    if (!base) base = io.Fonts->AddFontDefault();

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

    // Alat EDA: sudut nyaris kotak, garis tipis, jarak rapat.
    s.WindowRounding = 0.0f;
    s.ChildRounding = 2.0f;
    s.FrameRounding = 2.0f;
    s.PopupRounding = 3.0f;
    s.ScrollbarRounding = 3.0f;
    s.GrabRounding = 2.0f;
    s.TabRounding = 0.0f;

    s.WindowPadding = ImVec2(10.0f, 8.0f);
    s.FramePadding = ImVec2(7.0f, 4.0f);
    s.ItemSpacing = ImVec2(6.0f, 5.0f);
    s.ItemInnerSpacing = ImVec2(5.0f, 3.0f);
    s.CellPadding = ImVec2(6.0f, 3.0f);
    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize = 1.0f;
    s.PopupBorderSize = 1.0f;
    s.ScrollbarSize = 10.0f;
    s.GrabMinSize = 8.0f;
    s.DisabledAlpha = 0.45f;

    ImVec4* c = s.Colors;

    // Aksen tembaga: satu warna untuk fokus/aktif, bukan untuk semua kontrol.
    const ImVec4 accent = dark ? ImVec4(0.83f, 0.62f, 0.31f, 1.00f)
                               : ImVec4(0.56f, 0.34f, 0.09f, 1.00f);
    const ImVec4 accentDim = dark ? ImVec4(0.34f, 0.28f, 0.19f, 1.00f)
                                  : ImVec4(0.85f, 0.78f, 0.66f, 1.00f);

    if (dark) {
        c[ImGuiCol_Text] = ImVec4(0.86f, 0.87f, 0.88f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.56f, 0.57f, 0.59f, 1.00f);
        c[ImGuiCol_WindowBg] = ImVec4(0.098f, 0.102f, 0.110f, 1.00f);
        c[ImGuiCol_ChildBg] = ImVec4(0.118f, 0.122f, 0.131f, 1.00f);
        c[ImGuiCol_PopupBg] = ImVec4(0.125f, 0.130f, 0.140f, 0.99f);
        c[ImGuiCol_MenuBarBg] = ImVec4(0.082f, 0.086f, 0.094f, 1.00f);
        c[ImGuiCol_FrameBg] = ImVec4(0.145f, 0.151f, 0.162f, 1.00f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.178f, 0.185f, 0.198f, 1.00f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.210f, 0.219f, 0.234f, 1.00f);
        c[ImGuiCol_TitleBg] = ImVec4(0.086f, 0.090f, 0.098f, 1.00f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.118f, 0.123f, 0.133f, 1.00f);
        c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.086f, 0.090f, 0.098f, 1.00f);
        c[ImGuiCol_Tab] = ImVec4(0.105f, 0.110f, 0.118f, 1.00f);
        c[ImGuiCol_TabHovered] = ImVec4(0.180f, 0.168f, 0.145f, 1.00f);
        c[ImGuiCol_TabActive] = ImVec4(0.145f, 0.138f, 0.122f, 1.00f);
        c[ImGuiCol_TabUnfocused] = ImVec4(0.094f, 0.098f, 0.106f, 1.00f);
        c[ImGuiCol_TabUnfocusedActive] = ImVec4(0.118f, 0.122f, 0.130f, 1.00f);
        c[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.55f);
        c[ImGuiCol_DockingEmptyBg] = ImVec4(0.074f, 0.078f, 0.086f, 1.00f);
        c[ImGuiCol_Border] = ImVec4(0.196f, 0.204f, 0.219f, 0.90f);
        c[ImGuiCol_Separator] = ImVec4(0.196f, 0.204f, 0.219f, 0.55f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0.098f, 0.102f, 0.110f, 1.00f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.235f, 0.243f, 0.259f, 1.00f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.294f, 0.304f, 0.322f, 1.00f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.361f, 0.373f, 0.396f, 1.00f);
        c[ImGuiCol_Button] = ImVec4(0.153f, 0.159f, 0.170f, 1.00f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.205f, 0.212f, 0.226f, 1.00f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.270f, 0.242f, 0.188f, 1.00f);
        c[ImGuiCol_Header] = ImVec4(0.222f, 0.196f, 0.151f, 1.00f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.176f, 0.180f, 0.190f, 1.00f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.286f, 0.248f, 0.183f, 1.00f);
        c[ImGuiCol_ResizeGrip] = ImVec4(0.28f, 0.29f, 0.31f, 0.35f);
        c[ImGuiCol_ResizeGripHovered] = accentDim;
        c[ImGuiCol_ResizeGripActive] = accent;
    } else {
        c[ImGuiCol_Text] = ImVec4(0.129f, 0.133f, 0.141f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.404f, 0.412f, 0.424f, 1.00f);
        c[ImGuiCol_WindowBg] = ImVec4(0.933f, 0.933f, 0.925f, 1.00f);
        c[ImGuiCol_ChildBg] = ImVec4(0.961f, 0.961f, 0.953f, 1.00f);
        c[ImGuiCol_PopupBg] = ImVec4(0.984f, 0.984f, 0.976f, 0.99f);
        c[ImGuiCol_MenuBarBg] = ImVec4(0.898f, 0.898f, 0.890f, 1.00f);
        c[ImGuiCol_FrameBg] = ImVec4(0.878f, 0.878f, 0.867f, 1.00f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.831f, 0.831f, 0.820f, 1.00f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.784f, 0.784f, 0.773f, 1.00f);
        c[ImGuiCol_TitleBg] = ImVec4(0.890f, 0.890f, 0.882f, 1.00f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.847f, 0.843f, 0.827f, 1.00f);
        c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.890f, 0.890f, 0.882f, 1.00f);
        c[ImGuiCol_Tab] = ImVec4(0.890f, 0.890f, 0.882f, 1.00f);
        c[ImGuiCol_TabHovered] = accentDim;
        c[ImGuiCol_TabActive] = ImVec4(0.812f, 0.800f, 0.776f, 1.00f);
        c[ImGuiCol_TabUnfocused] = ImVec4(0.914f, 0.914f, 0.906f, 1.00f);
        c[ImGuiCol_TabUnfocusedActive] = ImVec4(0.878f, 0.878f, 0.867f, 1.00f);
        c[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.50f);
        c[ImGuiCol_DockingEmptyBg] = ImVec4(0.878f, 0.878f, 0.867f, 1.00f);
        c[ImGuiCol_Border] = ImVec4(0.718f, 0.718f, 0.706f, 0.90f);
        c[ImGuiCol_Separator] = ImVec4(0.718f, 0.718f, 0.706f, 0.55f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0.914f, 0.914f, 0.906f, 1.00f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.745f, 0.745f, 0.733f, 1.00f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.671f, 0.671f, 0.659f, 1.00f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.596f, 0.596f, 0.584f, 1.00f);
        c[ImGuiCol_Button] = ImVec4(0.863f, 0.863f, 0.851f, 1.00f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.808f, 0.808f, 0.796f, 1.00f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.760f, 0.710f, 0.620f, 1.00f);
        c[ImGuiCol_Header] = ImVec4(0.843f, 0.804f, 0.722f, 1.00f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.800f, 0.800f, 0.788f, 1.00f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.760f, 0.706f, 0.596f, 1.00f);
        c[ImGuiCol_ResizeGrip] = ImVec4(0.55f, 0.55f, 0.54f, 0.35f);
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
