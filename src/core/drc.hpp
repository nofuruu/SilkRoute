#pragma once
#include <string>
#include <vector>

#include "core/board.hpp"

namespace sr {

struct DrcViolation {
    int netA = -1;
    int netB = -1;
    int x = 0, y = 0, l = 0;
    std::string reason;
};

struct DrcResult {
    bool ok = true;
    int trackWidth = 1;
    int clearance = 0;
    int checkedCells = 0;
    int violationCount = 0;
    std::vector<DrcViolation> violations;
    std::string message;
};

DrcResult runDrc(const Board& b);

} // namespace sr
