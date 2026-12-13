#include "ui/native_dialog.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#endif

namespace sr {
namespace {

#if defined(_WIN32)

// Ubah filter format pipe menjadi format OPENFILENAME (pemisah NUL).
std::string toWinFilter(const char* filter) {
    std::string s;
    for (const char* p = filter; p && *p; ++p) {
        if (*p == '|')
            s.push_back('\0');
        else
            s.push_back(*p);
    }
    s.push_back('\0');
    s.push_back('\0');
    return s;
}

std::string runWinDialog(bool save, const char* title, const char* filter,
                         const char* defaultExt, const char* initialPath) {
    const std::string f = toWinFilter(filter);
    char buf[MAX_PATH] = {};
    if (initialPath && *initialPath)
        std::snprintf(buf, sizeof(buf), "%s", initialPath);

    OPENFILENAMEA ofn;
    std::memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = f.c_str();
    ofn.lpstrTitle = title;
    ofn.lpstrDefExt = defaultExt;
    ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (save)
        ofn.Flags |= OFN_OVERWRITEPROMPT;
    else
        ofn.Flags |= OFN_FILEMUSTEXIST;

    const BOOL ok = save ? GetSaveFileNameA(&ofn) : GetOpenFileNameA(&ofn);
    if (!ok) return {};
    return std::string(buf);
}

#else // POSIX (Linux/macOS)

std::string shellQuote(const std::string& in) {
    std::string out = "'";
    for (char c : in) {
        if (c == '\'')
            out += "'\\''";
        else
            out.push_back(c);
    }
    out.push_back('\'');
    return out;
}

std::string runCapture(const std::string& cmd) {
    FILE* p = popen(cmd.c_str(), "r");
    if (!p) return {};
    std::string out;
    char buf[4096];
    while (std::fgets(buf, sizeof(buf), p)) out += buf;
    const int status = pclose(p);
    if (status != 0) return {};
    while (!out.empty()) {
        const char c = out.back();
        if (c == '\n' || c == '\r' || c == ' ' || c == '\t')
            out.pop_back();
        else
            break;
    }
    return out;
}

#if !defined(__APPLE__)
std::vector<std::string> splitPipe(const char* filter) {
    std::vector<std::string> parts;
    std::string cur;
    for (const char* p = filter; p && *p; ++p) {
        if (*p == '|') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(*p);
        }
    }
    if (!cur.empty()) parts.push_back(cur);
    return parts;
}

std::string zenityFilters(const char* filter) {
    const std::vector<std::string> parts = splitPipe(filter);
    std::string out;
    for (size_t i = 0; i + 1 < parts.size(); i += 2)
        out += " --file-filter=" + shellQuote(parts[i] + " | " + parts[i + 1]);
    return out;
}

std::string homeDir() {
    const char* home = std::getenv("HOME");
    return (home && *home) ? std::string(home) : std::string(".");
}

std::string absoluteIfRelative(const std::string& p) {
    if (p.empty() || p[0] == '/') return p;
    std::error_code ec;
    const std::filesystem::path abs = std::filesystem::absolute(p, ec);
    return ec ? p : abs.string();
}

// KDialog memakai format "pola|label" (kebalikan filter pipe kita).
std::string kdialogFilter(const char* filter) {
    const std::vector<std::string> parts = splitPipe(filter);
    if (parts.size() < 2) return "*.srboard|Silkroute Board";
    return parts[1] + "|" + parts[0];
}
#endif // !__APPLE__

#if defined(__APPLE__)
std::string baseName(const std::string& path) {
    const size_t pos = path.find_last_of("/\\");
    return pos == std::string::npos ? path : path.substr(pos + 1);
}
#endif // __APPLE__

#endif // _WIN32

} // namespace

std::string nativeOpenFileDialog(const char* title, const char* filter,
                                 const char* defaultExt, const char* initialPath) {
#if defined(_WIN32)
    return runWinDialog(false, title, filter, defaultExt, initialPath);
#elif defined(__APPLE__)
    (void)filter;
    (void)defaultExt;
    (void)initialPath;
    std::string script = "POSIX path of (choose file with prompt \"";
    script += title ? title : "Open";
    script += "\")";
    return runCapture("osascript -e " + shellQuote(script) + " 2>/dev/null");
#else
    (void)defaultExt;
    std::string start = homeDir() + "/";
    if (initialPath && *initialPath) {
        std::error_code ec;
        start = absoluteIfRelative(initialPath);
        if (!std::filesystem::is_directory(start, ec)) {
            const std::filesystem::path parent = std::filesystem::path(start).parent_path();
            if (!parent.empty()) start = parent.string();
        }
    }
    std::string cmd =
        "if command -v zenity >/dev/null 2>&1; then zenity --file-selection "
        "--title=" + shellQuote(title ? title : "Open") + zenityFilters(filter) +
        " --filename=" + shellQuote(start) +
        " 2>/dev/null; elif command -v kdialog >/dev/null 2>&1; then "
        "kdialog --getopenfilename " + shellQuote(start) + " " +
        shellQuote(kdialogFilter(filter)) + " --title " +
        shellQuote(title ? title : "Open") + " 2>/dev/null; fi";
    return runCapture(cmd);
#endif
}

std::string nativeSaveFileDialog(const char* title, const char* filter,
                                 const char* defaultExt, const char* initialPath) {
#if defined(_WIN32)
    return runWinDialog(true, title, filter, defaultExt, initialPath);
#elif defined(__APPLE__)
    (void)filter;
    (void)defaultExt;
    std::string defName =
        (initialPath && *initialPath) ? baseName(initialPath) : std::string("board.srboard");
    std::string script = "POSIX path of (choose file name with prompt \"";
    script += title ? title : "Save";
    script += "\" default name \"";
    script += defName;
    script += "\")";
    return runCapture("osascript -e " + shellQuote(script) + " 2>/dev/null");
#else
    (void)defaultExt;
    const std::string start = absoluteIfRelative(
        (initialPath && *initialPath) ? std::string(initialPath)
                                      : homeDir() + "/board.srboard");
    std::string cmd =
        "if command -v zenity >/dev/null 2>&1; then zenity --file-selection "
        "--save --confirm-overwrite --title=" +
        shellQuote(title ? title : "Save") + zenityFilters(filter) +
        " --filename=" + shellQuote(start) +
        " 2>/dev/null; elif command -v kdialog >/dev/null 2>&1; then "
        "kdialog --getsavefilename " + shellQuote(start) + " " +
        shellQuote(kdialogFilter(filter)) + " --title " +
        shellQuote(title ? title : "Save") + " 2>/dev/null; fi";
    return runCapture(cmd);
#endif
}

} // namespace sr
