#pragma once
// Halaman awal (start page): splash loading nyata sampai renderer siap,
// lalu launcher pemilihan template PCB. Header-only; hanya dipakai GUI.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

#include <imgui.h>

#include "core/templates.hpp"
#include "ui/i18n.hpp"
#include "ui/ui_state.hpp"

namespace sr {

struct WelcomeAction {
    enum class Type { None, Create, Open, Quit };
    Type type = Type::None;
    BoardTemplate tmpl = BoardTemplate::Blank;
    int w = 100, h = 70;
    std::string path; // jalur file recent; kosong = buka dialog
};

inline void drawWelcomeScreen(UiState& st, WelcomeAction& out) {
    if (!st.showWelcome) return;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImVec2 wp0 = vp->Pos;
    const ImVec2 wp1 = ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y);

    ImGui::SetNextWindowPos(wp0);
    ImGui::SetNextWindowSize(vp->Size);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoNav;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##StartPage", nullptr, flags);
    ImGui::PopStyleVar(2);

    // Latar penuh: menutup workspace + menangkap semua klik (tidak bisa tembus).
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(wp0, wp1, IM_COL32(9, 10, 12, 255));
    for (float x = wp0.x; x < wp1.x; x += 40.0f)
        dl->AddLine(ImVec2(x, wp0.y), ImVec2(x, wp1.y), IM_COL32(255, 255, 255, 5));
    for (float y = wp0.y; y < wp1.y; y += 40.0f)
        dl->AddLine(ImVec2(wp0.x, y), ImVec2(wp1.x, y), IM_COL32(255, 255, 255, 5));

    const bool booting = st.booting;
    const float cardW = booting ? 420.0f : 560.0f;
    const int recentShown = std::min<int>((int)st.recent.items().size(), 4);
    const float recentH = recentShown > 0 ? (float)recentShown * 44.0f : 22.0f;
    float cardH = booting ? 180.0f : (300.0f + recentH);
    const float maxCardH = (wp1.y - wp0.y) - 40.0f;
    if (cardH > maxCardH) cardH = maxCardH;
    if (cardH < 240.0f) cardH = 240.0f;
    const ImVec2 card((wp0.x + wp1.x - cardW) * 0.5f, (wp0.y + wp1.y - cardH) * 0.5f);
    const ImVec2 cardEnd(card.x + cardW, card.y + cardH);

    dl->AddRectFilled(card, cardEnd, IM_COL32(19, 21, 25, 255), 12.0f);
    dl->AddRect(card, cardEnd, IM_COL32(62, 68, 78, 255), 12.0f, 0, 1.0f);
    dl->AddRectFilled(card, ImVec2(cardEnd.x, card.y + 3.0f), IM_COL32(212, 160, 76, 255),
                      12.0f, ImDrawFlags_RoundCornersTop);

    const float pad = 28.0f;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, 20.0f));
    ImGui::SetCursorScreenPos(card);
    ImGui::BeginChild("##StartCard", ImVec2(cardW, cardH),
                      ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.93f, 0.72f, 0.40f, 1.0f));
    ImGui::SetWindowFontScale(2.0f);
    ImGui::TextUnformatted("SILKROUTE");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::TextDisabled("PCB studio + auto-router");

    if (booting) {
        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::TextUnformatted(st.bootMsg);
        ImGui::Spacing();
        ImGui::ProgressBar(std::clamp(st.bootProgress, 0.0f, 1.0f), ImVec2(-1.0f, 18.0f));
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::End();
        return;
    }

    const float innerW = ImGui::GetContentRegionAvail().x;
    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("Recent projects"));
    ImGui::Separator();
    const auto& recent = st.recent.items();
    if (recent.empty()) {
        ImGui::TextDisabled("%s", tr("No recent projects yet."));
    } else {
        for (int i = 0; i < recentShown; ++i) {
            const std::string& path = recent[(size_t)i];
            const std::filesystem::path fp(path);
            const std::string name = fp.filename().string();
            std::string dir = fp.parent_path().string();
            if (dir.empty()) dir = ".";
            std::error_code ec;
            const bool exists = std::filesystem::exists(fp, ec);
            std::string label = name + "\n" + dir;
            if (!exists) label += "  " + std::string(tr("(missing)"));
            ImGui::PushID(i);
            if (!exists) ImGui::BeginDisabled();
            if (ImGui::Button(label.c_str(), ImVec2(-1.0f, 40.0f))) {
                out.type = WelcomeAction::Type::Open;
                out.path = path;
            }
            if (!exists) ImGui::EndDisabled();
            ImGui::SetItemTooltip("%s", path.c_str());
            ImGui::PopID();
        }
    }

    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("Templates"));
    ImGui::Separator();

    const auto& infos = boardTemplates();
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float btnW = (innerW - gap) * 0.5f;
    for (int i = 0; i < (int)infos.size(); ++i) {
        if (i % 2 == 1) ImGui::SameLine();
        ImGui::PushID(i);
        const bool sel = (st.templateIndex == i);
        if (sel) ImGui::PushStyleColor(ImGuiCol_Button,
                                       ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
        char label[128];
        std::snprintf(label, sizeof(label), "%s\n%d x %d", infos[i].name, infos[i].w, infos[i].h);
        if (ImGui::Button(label, ImVec2(btnW, 52.0f))) st.templateIndex = i;
        if (sel) ImGui::PopStyleColor();
        ImGui::PopID();
    }

    const TemplateInfo& chosen = infos[std::clamp(st.templateIndex, 0, (int)infos.size() - 1)];
    ImGui::Spacing();
    if (chosen.kind == BoardTemplate::Blank) {
        ImGui::SetNextItemWidth(110.0f);
        ImGui::InputInt(tr("Width"), &st.welcomeW);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(110.0f);
        ImGui::InputInt(tr("Height"), &st.welcomeH);
        st.welcomeW = std::clamp(st.welcomeW, 10, 400);
        st.welcomeH = std::clamp(st.welcomeH, 10, 400);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const ImVec4 textDark(0.09f, 0.09f, 0.09f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);
    ImGui::PushStyleColor(ImGuiCol_Text, textDark);
    if (ImGui::Button(tr("Create PCB"), ImVec2(150.0f, 32.0f))) {
        out.type = WelcomeAction::Type::Create;
        out.tmpl = chosen.kind;
        out.w = (chosen.kind == BoardTemplate::Blank) ? st.welcomeW : chosen.w;
        out.h = (chosen.kind == BoardTemplate::Blank) ? st.welcomeH : chosen.h;
    }
    ImGui::PopStyleColor(4);
    ImGui::SameLine();
    if (ImGui::Button(tr("Open Board..."), ImVec2(140.0f, 32.0f)))
        out.type = WelcomeAction::Type::Open;
    ImGui::SameLine();
    if (ImGui::Button(tr("Quit"), ImVec2(90.0f, 32.0f)))
        out.type = WelcomeAction::Type::Quit;

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::End();
}

} // namespace sr
