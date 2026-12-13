#include "ui/file_dialogs.hpp"

#include <cstdio>
#include <cstring>

#include <imgui.h>

#include "ui/native_dialog.hpp"

namespace sr {
namespace {

void defaultPathIfEmpty(UiState& st, const char* fallback) {
    if (st.ioPath[0] == '\0') {
        std::snprintf(st.ioPath, sizeof(st.ioPath), "%s", fallback);
    }
}

void setIoPath(UiState& st, const std::string& path) {
    if (path.empty()) return;
    std::snprintf(st.ioPath, sizeof(st.ioPath), "%s", path.c_str());
}

} // namespace

void drawFileDialogs(UiState& st, FileDialogAction& act) {
    // Terjemahkan request menu/shortcut menjadi pembukaan modal.
    if (st.requestNew) {
        st.requestNew = false;
        st.ioError.clear();
        st.showNewBoard = true;
    }
    if (st.requestOpen) {
        st.requestOpen = false;
        st.ioError.clear();
        if (!st.boardFile.empty())
            std::snprintf(st.ioPath, sizeof(st.ioPath), "%s", st.boardFile.c_str());
        else
            defaultPathIfEmpty(st, "board.srboard");
        st.showOpenBoard = true;
    }
    if (st.requestSaveAs) {
        st.requestSaveAs = false;
        st.ioError.clear();
        if (!st.boardFile.empty())
            std::snprintf(st.ioPath, sizeof(st.ioPath), "%s", st.boardFile.c_str());
        else
            defaultPathIfEmpty(st, "board.srboard");
        st.showSaveAs = true;
    }
    if (st.requestExportSvg) {
        st.requestExportSvg = false;
        st.ioError.clear();
        defaultPathIfEmpty(st, "board.svg");
        st.showExportSvg = true;
    }

    // --- New board ---
    if (st.showNewBoard) ImGui::OpenPopup("New board");
    if (ImGui::BeginPopupModal("New board", &st.showNewBoard,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Buat board acak baru");
        ImGui::Separator();
        ImGui::SetNextItemWidth(160);
        ImGui::InputInt("Width", &st.newW);
        ImGui::SetNextItemWidth(160);
        ImGui::InputInt("Height", &st.newH);
        ImGui::SetNextItemWidth(160);
        ImGui::InputInt("Nets", &st.newNets);
        ImGui::SetNextItemWidth(160);
        ImGui::InputInt("Seed", &st.newSeed);
        const bool valid = st.newW > 0 && st.newH > 0 && st.newNets > 0 && st.newSeed >= 0;
        if (!valid) ImGui::BeginDisabled();
        if (ImGui::Button("Buat")) {
            act.doNew = true;
            act.w = st.newW;
            act.h = st.newH;
            act.nets = st.newNets;
            act.seed = (unsigned)st.newSeed;
            st.showNewBoard = false;
            ImGui::CloseCurrentPopup();
        }
        if (!valid) ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Batal")) {
            st.showNewBoard = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // --- Open ---
    if (st.showOpenBoard) ImGui::OpenPopup("Open board");
    if (ImGui::BeginPopupModal("Open board", &st.showOpenBoard,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Muat file .srboard");
        ImGui::SetNextItemWidth(360);
        const bool enter = ImGui::InputText("Path##open", st.ioPath, sizeof(st.ioPath),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Browse...##open")) {
            setIoPath(st, nativeOpenFileDialog(
                              "Buka board",
                              "Silkroute Board (*.srboard)|*.srboard|All files (*.*)|*.*",
                              "srboard", st.ioPath[0] ? st.ioPath : nullptr));
        }
        if (!st.ioError.empty()) ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.3f, 1.0f), "%s",
                                                    st.ioError.c_str());
        const bool nonEmpty = st.ioPath[0] != '\0';
        if (!nonEmpty) ImGui::BeginDisabled();
        if (ImGui::Button("Open") || (enter && nonEmpty)) {
            act.doOpen = true;
            act.openPath = st.ioPath;
            st.showOpenBoard = false;
            ImGui::CloseCurrentPopup();
        }
        if (!nonEmpty) ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Batal")) {
            st.showOpenBoard = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // --- Save As ---
    if (st.showSaveAs) ImGui::OpenPopup("Save board as");
    if (ImGui::BeginPopupModal("Save board as", &st.showSaveAs,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Simpan file .srboard");
        ImGui::SetNextItemWidth(360);
        const bool enter = ImGui::InputText("Path##save", st.ioPath, sizeof(st.ioPath),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Browse...##save")) {
            setIoPath(st, nativeSaveFileDialog(
                              "Simpan board",
                              "Silkroute Board (*.srboard)|*.srboard|All files (*.*)|*.*",
                              "srboard", st.ioPath));
        }
        if (!st.ioError.empty()) ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.3f, 1.0f), "%s",
                                                    st.ioError.c_str());
        const bool nonEmpty = st.ioPath[0] != '\0';
        if (!nonEmpty) ImGui::BeginDisabled();
        if (ImGui::Button("Save") || (enter && nonEmpty)) {
            act.doSaveAs = true;
            act.savePath = st.ioPath;
            st.showSaveAs = false;
            ImGui::CloseCurrentPopup();
        }
        if (!nonEmpty) ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Batal")) {
            st.showSaveAs = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // --- Export SVG ---
    if (st.showExportSvg) ImGui::OpenPopup("Export SVG");
    if (ImGui::BeginPopupModal("Export SVG", &st.showExportSvg,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Ekspor board ke SVG");
        ImGui::SetNextItemWidth(360);
        const bool enter = ImGui::InputText("Path##svg", st.ioPath, sizeof(st.ioPath),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Browse...##svg")) {
            setIoPath(st, nativeSaveFileDialog(
                              "Ekspor SVG",
                              "SVG (*.svg)|*.svg|All files (*.*)|*.*", "svg",
                              st.ioPath));
        }
        if (!st.ioError.empty()) ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.3f, 1.0f), "%s",
                                                    st.ioError.c_str());
        const bool nonEmpty = st.ioPath[0] != '\0';
        if (!nonEmpty) ImGui::BeginDisabled();
        if (ImGui::Button("Export") || (enter && nonEmpty)) {
            act.doExportSvg = true;
            act.exportPath = st.ioPath;
            st.showExportSvg = false;
            ImGui::CloseCurrentPopup();
        }
        if (!nonEmpty) ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Batal")) {
            st.showExportSvg = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

} // namespace sr
