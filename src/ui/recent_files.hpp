#pragma once
// Daftar file terakhir dibuka/disimpan. Disimpan di config user, bukan repo.
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace sr {

class RecentFiles {
public:
    void load() {
        items_.clear();
        std::ifstream f(filePath());
        std::string line;
        while (std::getline(f, line) && items_.size() < 8) {
            if (!line.empty()) items_.push_back(line);
        }
    }

    void add(const std::string& path) {
        if (path.empty()) return;
        const std::string p = std::filesystem::path(path).lexically_normal().string();
        items_.erase(std::remove(items_.begin(), items_.end(), p), items_.end());
        items_.insert(items_.begin(), p);
        if (items_.size() > 8) items_.resize(8);
        save();
    }

    void clear() {
        items_.clear();
        save();
    }

    const std::vector<std::string>& items() const { return items_; }

private:
    static std::filesystem::path filePath() {
        std::filesystem::path base;
        if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg)
            base = xdg;
        else if (const char* appdata = std::getenv("APPDATA"); appdata && *appdata)
            base = appdata;
        else if (const char* home = std::getenv("HOME"); home && *home)
            base = std::filesystem::path(home) / ".config";
        else
            base = ".";
        return base / "silkroute" / "recent.txt";
    }

    void save() const {
        const std::filesystem::path p = filePath();
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
        std::ofstream f(p);
        for (const std::string& s : items_) f << s << '\n';
    }

    std::vector<std::string> items_;
};

} // namespace sr
