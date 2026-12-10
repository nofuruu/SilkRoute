#pragma once
// Pindahkan satu pin ke sel baru. Menolak sel di luar board atau yang sudah
// dipakai pin lain. Pindah pin membatalkan route net terkait; undo memulihkan
// posisi pin DAN route lama persis.
#include "core/board.hpp"
#include "core/commands/command.hpp"

#include <vector>

namespace sr {

class MovePinCommand : public Command {
public:
    MovePinCommand(Board& board, int netIndex, int pinIndex, int newX, int newY)
        : board_(board), netIndex_(netIndex), pinIndex_(pinIndex),
          newX_(newX), newY_(newY) {
        valid_ = netIndex_ >= 0 && netIndex_ < (int)board_.nets.size() &&
                 pinIndex_ >= 0 && pinIndex_ < (int)board_.nets[netIndex_].pins.size() &&
                 newX_ >= 0 && newX_ < board_.w &&
                 newY_ >= 0 && newY_ < board_.h;
        if (valid_) {
            for (int n = 0; n < (int)board_.nets.size() && valid_; ++n) {
                const std::vector<Pin>& pins = board_.nets[n].pins;
                for (int k = 0; k < (int)pins.size(); ++k) {
                    if (n == netIndex_ && k == pinIndex_) continue; // pin itu sendiri
                    if (pins[k].x == newX_ && pins[k].y == newY_) { valid_ = false; break; }
                }
            }
        }
    }

    bool valid() const override { return valid_; }

    void apply() override {
        if (!valid_ || applied_) return;
        Net& net = board_.nets[netIndex_];
        oldX_ = net.pins[pinIndex_].x;
        oldY_ = net.pins[pinIndex_].y;
        oldRoute_ = net.route;
        oldRouted_ = net.routed;
        oldLocked_ = net.locked;
        net.pins[pinIndex_].x = newX_;
        net.pins[pinIndex_].y = newY_;
        net.route.clear();
        net.routed = false;
        net.locked = false;
        applied_ = true;
    }

    void undo() override {
        if (!applied_) return;
        Net& net = board_.nets[netIndex_];
        net.pins[pinIndex_].x = oldX_;
        net.pins[pinIndex_].y = oldY_;
        net.route = oldRoute_;
        net.routed = oldRouted_;
        net.locked = oldLocked_;
        applied_ = false;
    }

private:
    Board& board_;
    int netIndex_;
    int pinIndex_;
    int newX_, newY_;
    int oldX_ = 0, oldY_ = 0;
    bool valid_ = true;
    bool applied_ = false;
    std::vector<GridPt> oldRoute_;
    bool oldRouted_ = false;
    bool oldLocked_ = false;
};

} // namespace sr
