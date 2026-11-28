#pragma once
// Tumpukan undo/redo berbasis Command (LIFO). Tanpa dependensi GUI.
#include "core/commands/command.hpp"

#include <memory>
#include <vector>

namespace sr {

class CommandStack {
public:
    // Jalankan perintah bila valid, dorong ke tumpukan undo, kosongkan redo.
    bool execute(std::unique_ptr<Command> cmd) {
        if (!cmd || !cmd->valid()) return false;
        cmd->apply();
        undo_.push_back(std::move(cmd));
        redo_.clear();
        return true;
    }

    bool undo() {
        if (undo_.empty()) return false;
        std::unique_ptr<Command> cmd = std::move(undo_.back());
        undo_.pop_back();
        cmd->undo();
        redo_.push_back(std::move(cmd));
        return true;
    }

    bool redo() {
        if (redo_.empty()) return false;
        std::unique_ptr<Command> cmd = std::move(redo_.back());
        redo_.pop_back();
        cmd->apply();
        undo_.push_back(std::move(cmd));
        return true;
    }

    bool canUndo() const { return !undo_.empty(); }
    bool canRedo() const { return !redo_.empty(); }
    void clear() { undo_.clear(); redo_.clear(); }

private:
    std::vector<std::unique_ptr<Command>> undo_;
    std::vector<std::unique_ptr<Command>> redo_;
};

} // namespace sr
