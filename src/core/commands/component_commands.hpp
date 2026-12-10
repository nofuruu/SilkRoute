#pragma once
// Perintah undo/redo untuk komponen dan manual route. Snapshot board agar undo
// persis (pin, net, route, komponen). Tanpa dependensi GUI.
#include <string>
#include <utility>
#include <vector>

#include "core/board.hpp"
#include "core/commands/command.hpp"
#include "core/components/component.hpp"

namespace sr {

class SnapshotCommand : public Command {
public:
    bool valid() const override { return valid_; }
    void apply() override {
        if (applied_ || !valid_) return;
        mutate(board_);
        applied_ = true;
    }
    void undo() override {
        if (!applied_) return;
        board_ = before_;
        applied_ = false;
    }

protected:
    explicit SnapshotCommand(Board& b) : board_(b), before_(b) {}
    virtual void mutate(Board& b) = 0;

    Board& board_;
    Board before_;
    bool valid_ = true;
    bool applied_ = false;
};

inline bool placementOkNew(const Board& b, const Component& c) {
    if (!componentFitsBoard(b, c)) return false;
    if (componentOverlaps(b, c)) return false;
    for (int i = 0; i < componentPinCount(c); ++i) {
        const GridPt p = componentPinWorld(c, i);
        if (pointBlockedByPin(b, p.x, p.y)) return false;
    }
    return true;
}

inline bool placementOkExceptSelf(const Board& b, const Component& c, int selfIdx) {
    if (!componentFitsBoard(b, c)) return false;
    if (selfIdx < 0 || selfIdx >= (int)b.components.size()) return false;
    if (componentOverlaps(b, c, selfIdx)) return false;
    const Component& self = b.components[selfIdx];
    std::vector<std::pair<int, int>> oldPins;
    for (int i = 0; i < componentPinCount(self); ++i) {
        const GridPt p = componentPinWorld(self, i);
        oldPins.push_back({p.x, p.y});
    }
    for (int i = 0; i < componentPinCount(c); ++i) {
        const GridPt p = componentPinWorld(c, i);
        for (const Net& n : b.nets) {
            for (const Pin& q : n.pins) {
                if (q.x != p.x || q.y != p.y) continue;
                bool isOwnOld = false;
                for (const auto& o : oldPins)
                    if (o.first == q.x && o.second == q.y) { isOwnOld = true; break; }
                if (!isOwnOld) return false;
            }
        }
    }
    return true;
}

class AddComponentCommand : public SnapshotCommand {
public:
    AddComponentCommand(Board& b, ComponentKind kind, int x, int y, int rotation,
                        std::string ref = "")
        : SnapshotCommand(b), kind_(kind), x_(x), y_(y), rotation_(rotation) {
        if (ref.empty()) ref = nextComponentRef(b, kind);
        ref_ = std::move(ref);
        valid_ = placementOkNew(b, makeComponent(kind_, x_, y_, rotation_, ref_));
    }

    void mutate(Board& b) override {
        addComponentToBoard(b, makeComponent(kind_, x_, y_, rotation_, ref_));
    }

private:
    ComponentKind kind_;
    int x_, y_, rotation_;
    std::string ref_;
};

class DeleteComponentCommand : public SnapshotCommand {
public:
    DeleteComponentCommand(Board& b, int componentIndex)
        : SnapshotCommand(b), index_(componentIndex) {
        valid_ = componentIndex >= 0 && componentIndex < (int)b.components.size();
    }

    void mutate(Board& b) override { removeComponentFromBoard(b, index_); }

private:
    int index_;
};

class MoveComponentCommand : public SnapshotCommand {
public:
    MoveComponentCommand(Board& b, int componentIndex, int newX, int newY)
        : SnapshotCommand(b), index_(componentIndex), newX_(newX), newY_(newY) {
        valid_ = componentIndex >= 0 && componentIndex < (int)b.components.size();
        if (valid_) {
            Component c = b.components[componentIndex];
            c.x = newX_;
            c.y = newY_;
            valid_ = placementOkExceptSelf(b, c, componentIndex);
        }
    }

    void mutate(Board& b) override {
        Component& c = b.components[index_];
        std::vector<std::pair<int, int>> oldPins;
        for (int i = 0; i < componentPinCount(c); ++i) {
            const GridPt p = componentPinWorld(c, i);
            oldPins.push_back({p.x, p.y});
        }
        c.x = newX_;
        c.y = newY_;
        for (int i = 0; i < componentPinCount(c); ++i) {
            const GridPt p = componentPinWorld(c, i);
            movePinInNet(b, c.netNames[i], oldPins[i].first, oldPins[i].second, p.x, p.y);
        }
    }

private:
    int index_, newX_, newY_;
};

class RotateComponentCommand : public SnapshotCommand {
public:
    RotateComponentCommand(Board& b, int componentIndex, int newRotation)
        : SnapshotCommand(b), index_(componentIndex), rotation_(newRotation) {
        valid_ = componentIndex >= 0 && componentIndex < (int)b.components.size();
        if (valid_) {
            Component c = b.components[componentIndex];
            c.rotation = ((rotation_ % 360) + 360) % 360;
            valid_ = placementOkExceptSelf(b, c, componentIndex);
            rotation_ = c.rotation;
        }
    }

    void mutate(Board& b) override {
        Component& c = b.components[index_];
        std::vector<std::pair<int, int>> oldPins;
        for (int i = 0; i < componentPinCount(c); ++i) {
            const GridPt p = componentPinWorld(c, i);
            oldPins.push_back({p.x, p.y});
        }
        c.rotation = rotation_;
        for (int i = 0; i < componentPinCount(c); ++i) {
            const GridPt p = componentPinWorld(c, i);
            movePinInNet(b, c.netNames[i], oldPins[i].first, oldPins[i].second, p.x, p.y);
        }
    }

private:
    int index_, rotation_;
};

class SetComponentPinNetCommand : public SnapshotCommand {
public:
    SetComponentPinNetCommand(Board& b, int componentIndex, int pinIndex,
                              std::string netName)
        : SnapshotCommand(b), index_(componentIndex), pin_(pinIndex),
          netName_(std::move(netName)) {
        valid_ = componentIndex >= 0 && componentIndex < (int)b.components.size() &&
                 pinIndex >= 0 &&
                 pinIndex < componentPinCount(b.components[componentIndex]) &&
                 !netName_.empty() &&
                 b.components[componentIndex].netNames[pinIndex] != netName_;
    }

    void mutate(Board& b) override {
        Component& c = b.components[index_];
        const GridPt p = componentPinWorld(c, pin_);
        const std::string oldName = c.netNames[pin_];
        const int oldNet = findNetIndex(b, oldName);
        if (oldNet >= 0) {
            std::vector<Pin>& pins = b.nets[oldNet].pins;
            for (size_t k = 0; k < pins.size(); ++k) {
                if (pins[k].x == p.x && pins[k].y == p.y) {
                    pins.erase(pins.begin() + (long)k);
                    break;
                }
            }
            if (pins.empty()) b.nets.erase(b.nets.begin() + oldNet);
        }
        const int newNet = getOrCreateNet(b, netName_);
        b.nets[newNet].pins.push_back(Pin{p.x, p.y});
        c.netNames[pin_] = netName_;
    }

private:
    int index_, pin_;
    std::string netName_;
};

class ManualRouteCommand : public SnapshotCommand {
public:
    ManualRouteCommand(Board& b, int netIndex, const std::vector<GridPt>& cells,
                       bool replace = false)
        : SnapshotCommand(b), net_(netIndex), replace_(replace) {
        valid_ = netIndex >= 0 && netIndex < (int)b.nets.size();
        if (!valid_) return;
        for (const GridPt& c : cells) {
            if (c.x < 0 || c.y < 0 || c.x >= b.w || c.y >= b.h || c.l < 0 ||
                c.l >= b.layers) {
                valid_ = false;
                return;
            }
        }
        if (!replace_) route_ = b.nets[netIndex].route;
        for (const GridPt& c : cells) {
            bool seen = false;
            for (const GridPt& r : route_)
                if (r.x == c.x && r.y == c.y && r.l == c.l) { seen = true; break; }
            if (!seen) route_.push_back(c);
        }
    }

    void mutate(Board& b) override {
        b.nets[net_].route = route_;
        b.nets[net_].routed = false;
        // Rute manual yang tersisa dikunci agar auto-route tidak menimpanya.
        // Menghapus rute (route kosong) sekaligus membuka kunci.
        b.nets[net_].locked = !route_.empty();
    }

private:
    int net_;
    bool replace_;
    std::vector<GridPt> route_;
};

class SetNetLockCommand : public SnapshotCommand {
public:
    SetNetLockCommand(Board& b, int netIndex, bool locked)
        : SnapshotCommand(b), net_(netIndex), locked_(locked) {
        valid_ = netIndex >= 0 && netIndex < (int)b.nets.size() &&
                 b.nets[netIndex].locked != locked;
    }

    void mutate(Board& b) override { b.nets[net_].locked = locked_; }

private:
    int net_;
    bool locked_;
};

class ReplaceBoardCommand : public SnapshotCommand {
public:
    ReplaceBoardCommand(Board& b, Board after)
        : SnapshotCommand(b), after_(std::move(after)) {}

    void mutate(Board& b) override { b = after_; }

private:
    Board after_;
};

} // namespace sr
