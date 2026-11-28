#include "core/io/board_io.hpp"

#include <fstream>
#include <sstream>

namespace sr {
namespace {

void setErr(std::string* err, const std::string& msg) {
    if (err) *err = msg;
}

} // namespace

bool saveBoard(const Board& b, const std::string& path, std::string* err) {
    std::ofstream f(path);
    if (!f) {
        setErr(err, "tidak bisa membuka file untuk ditulis: " + path);
        return false;
    }
    f << "srboard 1\n";
    f << "size " << b.w << ' ' << b.h << ' ' << b.layers << '\n';
    f << "nets " << b.nets.size() << '\n';
    for (const Net& n : b.nets) {
        f << "net " << n.name << '\n';
        for (const Pin& p : n.pins) f << "pin " << p.x << ' ' << p.y << '\n';
        f << "routed " << (n.routed ? 1 : 0) << '\n';
        for (const GridPt& c : n.route) f << "route " << c.l << ' ' << c.x << ' ' << c.y << '\n';
        f << "endnet\n";
    }
    if (!f.good()) {
        setErr(err, "gagal menulis file: " + path);
        return false;
    }
    return true;
}

bool loadBoard(const std::string& path, Board& out, std::string* err) {
    std::ifstream f(path);
    if (!f) {
        setErr(err, "tidak bisa membuka file: " + path);
        return false;
    }

    std::string line;
    if (!std::getline(f, line) || line.rfind("srboard", 0) != 0) {
        setErr(err, "bukan file .srboard");
        return false;
    }

    Board b;
    size_t declaredNets = 0;
    bool haveSize = false, haveNets = false;

    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;
        if (tag == "size") {
            ss >> b.w >> b.h >> b.layers;
            if (!ss || b.w <= 0 || b.h <= 0 || b.layers <= 0) {
                setErr(err, "ukuran board tidak valid");
                return false;
            }
            haveSize = true;
        } else if (tag == "nets") {
            ss >> declaredNets;
            if (!ss) {
                setErr(err, "jumlah net tidak valid");
                return false;
            }
            haveNets = true;
        } else if (tag == "net") {
            std::string name;
            std::getline(ss, name);
            if (!name.empty() && name.front() == ' ') name.erase(0, 1);
            Net n;
            n.name = name;
            bool endNet = false;
            while (std::getline(f, line)) {
                std::istringstream ns(line);
                std::string t;
                ns >> t;
                if (t.empty()) continue;
                if (t == "endnet") { endNet = true; break; }
                if (t == "pin") {
                    Pin p;
                    ns >> p.x >> p.y;
                    if (!ns) { setErr(err, "baris pin tidak valid"); return false; }
                    n.pins.push_back(p);
                } else if (t == "route") {
                    GridPt c;
                    ns >> c.l >> c.x >> c.y;
                    if (!ns) { setErr(err, "baris route tidak valid"); return false; }
                    n.route.push_back(c);
                } else if (t == "routed") {
                    int r = 0;
                    ns >> r;
                    n.routed = (r != 0);
                } else {
                    setErr(err, "tag tidak dikenal di net: " + t);
                    return false;
                }
            }
            if (!endNet) {
                setErr(err, "net tidak ditutup endnet");
                return false;
            }
            b.nets.push_back(std::move(n));
        } else {
            setErr(err, "tag tidak dikenal: " + tag);
            return false;
        }
    }

    if (!haveSize || !haveNets) {
        setErr(err, "header size/nets tidak lengkap");
        return false;
    }
    if (b.nets.size() != declaredNets) {
        setErr(err, "jumlah net tidak cocok dengan header");
        return false;
    }
    // Validasi koordinat.
    for (const Net& n : b.nets) {
        for (const Pin& p : n.pins)
            if (p.x < 0 || p.y < 0 || p.x >= b.w || p.y >= b.h) {
                setErr(err, "pin di luar board");
                return false;
            }
        for (const GridPt& c : n.route)
            if (c.x < 0 || c.y < 0 || c.x >= b.w || c.y >= b.h || c.l < 0 || c.l >= b.layers) {
                setErr(err, "route di luar board");
                return false;
            }
    }

    out = std::move(b);
    return true;
}

} // namespace sr
