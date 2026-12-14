#include "core/io/board_io.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

#include "core/components/component.hpp"

namespace sr {
namespace {

void setErr(std::string* err, const std::string& msg) {
    if (err) *err = msg;
}

} // namespace

bool saveBoard(const Board& b, const std::string& path, std::string* err) {
    std::ofstream f(path);
    if (!f) {
        setErr(err, "cannot open file for writing: " + path);
        return false;
    }
    f << "srboard 4\n";
    f << "size " << b.w << ' ' << b.h << ' ' << b.layers << '\n';
    f << "rules " << b.rules.trackWidth << ' ' << b.rules.clearance << '\n';
    f << "nets " << b.nets.size() << '\n';
    for (const Net& n : b.nets) {
        f << "net " << n.name << '\n';
        for (const Pin& p : n.pins) f << "pin " << p.x << ' ' << p.y << '\n';
        f << "routed " << (n.routed ? 1 : 0) << '\n';
        f << "locked " << (n.locked ? 1 : 0) << '\n';
        if (n.hasColor) {
            char cbuf[64];
            std::snprintf(cbuf, sizeof(cbuf), "color %.3f %.3f %.3f",
                          n.color[0], n.color[1], n.color[2]);
            f << cbuf << '\n';
        }
        for (const GridPt& c : n.route) f << "route " << c.l << ' ' << c.x << ' ' << c.y << '\n';
        f << "endnet\n";
    }
    f << "components " << b.components.size() << '\n';
    for (const Component& c : b.components) {
        f << "component " << componentKindName(c.kind) << ' ' << c.ref << ' '
          << c.x << ' ' << c.y << ' ' << c.rotation << '\n';
        for (const std::string& net : c.netNames) f << "cpin " << net << '\n';
        f << "endcomponent\n";
    }
    f << "texts " << b.texts.size() << '\n';
    for (const BoardText& t : b.texts)
        f << "text " << t.x << ' ' << t.y << ' ' << t.size << ' ' << t.text << '\n';
    f << "shapes " << b.shapes.size() << '\n';
    for (const BoardShape& s : b.shapes)
        f << "shape " << (int)s.kind << ' ' << (s.filled ? 1 : 0) << ' '
          << s.x0 << ' ' << s.y0 << ' ' << s.x1 << ' ' << s.y1 << '\n';
    if (!f.good()) {
        setErr(err, "failed to write file: " + path);
        return false;
    }
    return true;
}

bool loadBoard(const std::string& path, Board& out, std::string* err) {
    std::ifstream f(path);
    if (!f) {
        setErr(err, "cannot open file: " + path);
        return false;
    }

    std::string line;
    if (!std::getline(f, line) || line.rfind("srboard", 0) != 0) {
        setErr(err, "not a .srboard file");
        return false;
    }
    int fileVersion = 1;
    {
        std::istringstream hs(line);
        std::string magic;
        hs >> magic >> fileVersion;
        if (!hs) fileVersion = 1;
    }

    Board b;
    size_t declaredNets = 0;
    size_t declaredComponents = 0;
    size_t declaredTexts = 0;
    size_t declaredShapes = 0;
    bool haveSize = false, haveNets = false, haveComponents = false;

    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;
        if (tag == "size") {
            ss >> b.w >> b.h >> b.layers;
            if (!ss || b.w <= 0 || b.h <= 0 || b.layers <= 0) {
                setErr(err, "invalid board size");
                return false;
            }
            haveSize = true;
        } else if (tag == "rules") {
            int tw = 1, cl = 0;
            ss >> tw >> cl;
            if (!ss || tw < 1 || tw > 8 || cl < 0 || cl > 16) {
                setErr(err, "invalid design rules");
                return false;
            }
            b.rules.trackWidth = tw;
            b.rules.clearance = cl;
        } else if (tag == "nets") {
            ss >> declaredNets;
            if (!ss) {
                setErr(err, "invalid net count");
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
                    if (!ns) { setErr(err, "invalid pin line"); return false; }
                    n.pins.push_back(p);
                } else if (t == "route") {
                    GridPt c;
                    ns >> c.l >> c.x >> c.y;
                    if (!ns) { setErr(err, "invalid route line"); return false; }
                    n.route.push_back(c);
                } else if (t == "routed") {
                    int r = 0;
                    ns >> r;
                    n.routed = (r != 0);
                } else if (t == "locked") {
                    // Opsional: file .srboard lama tanpa baris ini = tidak terkunci.
                    int v = 0;
                    ns >> v;
                    n.locked = (v != 0);
                } else if (t == "color") {
                    float r = 0.0f, g = 0.0f, bl = 0.0f;
                    ns >> r >> g >> bl;
                    if (!ns) { setErr(err, "invalid color line"); return false; }
                    n.hasColor = true;
                    n.color[0] = std::clamp(r, 0.0f, 1.0f);
                    n.color[1] = std::clamp(g, 0.0f, 1.0f);
                    n.color[2] = std::clamp(bl, 0.0f, 1.0f);
                } else {
                    setErr(err, "unknowntag in net: " + t);
                    return false;
                }
            }
            if (!endNet) {
                setErr(err, "net not closed by endnet");
                return false;
            }
            b.nets.push_back(std::move(n));
        } else if (tag == "components") {
            ss >> declaredComponents;
            if (!ss) {
                setErr(err, "invalid component count");
                return false;
            }
            haveComponents = true;
        } else if (tag == "component") {
            std::string kindName, ref;
            int cx = 0, cy = 0, rot = 0;
            ss >> kindName >> ref >> cx >> cy >> rot;
            if (!ss) {
                setErr(err, "invalid component line");
                return false;
            }
            ComponentKind kind;
            if (!componentKindFromName(kindName, kind)) {
                setErr(err, "unknowncomponent kind: " + kindName);
                return false;
            }
            if (rot != 0 && rot != 90 && rot != 180 && rot != 270) {
                setErr(err, "invalid component rotation");
                return false;
            }
            Component comp = makeComponent(kind, cx, cy, rot, ref);
            comp.netNames.clear();
            bool endComp = false;
            while (std::getline(f, line)) {
                std::istringstream cs(line);
                std::string t;
                cs >> t;
                if (t.empty()) continue;
                if (t == "endcomponent") { endComp = true; break; }
                if (t != "cpin") {
                    setErr(err, "unknowntag in component: " + t);
                    return false;
                }
                std::string netName;
                std::getline(cs, netName);
                if (!netName.empty() && netName.front() == ' ') netName.erase(0, 1);
                if (netName.empty()) {
                    setErr(err, "cpin without net name");
                    return false;
                }
                comp.netNames.push_back(netName);
            }
            if (!endComp) {
                setErr(err, "component not closed by endcomponent");
                return false;
            }
            if ((int)comp.netNames.size() != componentPinCount(comp)) {
                setErr(err, "component pin count does not match spec");
                return false;
            }
            for (int i = 0; i < componentPinCount(comp); ++i) {
                const GridPt p = componentPinWorld(comp, i);
                if (p.x < 0 || p.y < 0 || p.x >= b.w || p.y >= b.h) {
                    setErr(err, "component pin outside board");
                    return false;
                }
                const int ni = findNetIndex(b, comp.netNames[i]);
                if (ni < 0) {
                    setErr(err, "component pinreferences missing net: " + comp.netNames[i]);
                    return false;
                }
                bool found = false;
                for (const Pin& pin : b.nets[ni].pins)
                    if (pin.x == p.x && pin.y == p.y) { found = true; break; }
                if (!found) {
                    setErr(err, "component pindoes not match net: " + comp.netNames[i]);
                    return false;
                }
            }
            b.components.push_back(std::move(comp));
        } else if (tag == "texts") {
            ss >> declaredTexts;
            if (!ss) {
                setErr(err, "invalid text count");
                return false;
            }
        } else if (tag == "text") {
            BoardText t;
            ss >> t.x >> t.y;
            if (!ss) {
                setErr(err, "invalid text line");
                return false;
            }
            if (fileVersion >= 2) {
                ss >> t.size;
                if (!ss || t.size <= 0.0f) {
                    setErr(err, "invalid text size");
                    return false;
                }
            }
            std::string rest;
            std::getline(ss, rest);
            if (!rest.empty() && rest.front() == ' ') rest.erase(0, 1);
            t.text = rest;
            if (t.x < 0 || t.y < 0 || t.x >= b.w || t.y >= b.h) {
                setErr(err, "text outside board");
                return false;
            }
            b.texts.push_back(std::move(t));
        } else if (tag == "shapes") {
            ss >> declaredShapes;
            if (!ss) {
                setErr(err, "invalid shape count");
                return false;
            }
        } else if (tag == "shape") {
            int kind = 0, filled = 0;
            BoardShape s;
            ss >> kind >> filled >> s.x0 >> s.y0 >> s.x1 >> s.y1;
            if (!ss || kind < 0 || kind > 2) {
                setErr(err, "invalid shape line");
                return false;
            }
            s.kind = (ShapeKind)kind;
            s.filled = (filled != 0);
            if (s.x0 < 0 || s.y0 < 0 || s.x1 < 0 || s.y1 < 0 ||
                s.x0 >= b.w || s.x1 >= b.w || s.y0 >= b.h || s.y1 >= b.h) {
                setErr(err, "shape outside board");
                return false;
            }
            b.shapes.push_back(s);
        } else {
            setErr(err, "unknowntag: " + tag);
            return false;
        }
    }

    if (!haveSize || !haveNets) {
        setErr(err, "incomplete size/nets header");
        return false;
    }
    if (b.nets.size() != declaredNets) {
        setErr(err, "net count does not match header");
        return false;
    }
    if (haveComponents && b.components.size() != declaredComponents) {
        setErr(err, "component count does not match header");
        return false;
    }
    if (b.texts.size() != declaredTexts || b.shapes.size() != declaredShapes) {
        setErr(err, "text/shape count does not match header");
        return false;
    }
    // Validasi koordinat.
    for (const Net& n : b.nets) {
        for (const Pin& p : n.pins)
            if (p.x < 0 || p.y < 0 || p.x >= b.w || p.y >= b.h) {
                setErr(err, "pin outside board");
                return false;
            }
        for (const GridPt& c : n.route)
            if (c.x < 0 || c.y < 0 || c.x >= b.w || c.y >= b.h || c.l < 0 || c.l >= b.layers) {
                setErr(err, "route outside board");
                return false;
            }
    }

    out = std::move(b);
    return true;
}

} // namespace sr
