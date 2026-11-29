#pragma once

#include <vector>

#include "features/FeatureLinePair.h"

namespace morph {

class LineInterpolator {
public:
    // t must be in [0, 1]. Throws std::out_of_range otherwise.
    static FeatureLine interpolate(
        const FeatureLinePair& pair,
        float t
    );

    static std::vector<FeatureLine> interpolateAll(
        const std::vector<FeatureLinePair>& pairs,
        float t
    );
};

} // namespace morph
