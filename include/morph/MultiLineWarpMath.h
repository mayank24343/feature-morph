#pragma once

#include <vector>

#include "features/FeatureLinePair.h"

namespace morph {

// Each pair is {reference/output line, target/input line}.
// Returns the inverse-mapped source coordinate for one output pixel.
class MultiLineWarpMath {
public:
    static glm::vec2 mapOutputToInput(
        const glm::vec2& outputPoint,
        const std::vector<FeatureLinePair>& linePairs,
        float a = 0.001f,
        float b = 2.0f,
        float p = 0.5f
    );
};

} // namespace morph
