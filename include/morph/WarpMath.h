#pragma once

#include "features/FeatureLine.h"

namespace morph {

// Maps a point in the output/reference-line image space to the corresponding
// point to sample in the input/target-line image space.
//
// This is the single-line Beier-Neely coordinate transformation.
// Coordinates are top-left-origin image-space pixels.
class WarpMath {
public:
    static glm::vec2 mapOutputToInput(
        const glm::vec2& outputPoint,
        const FeatureLine& referenceLine,
        const FeatureLine& targetLine
    );
};

} // namespace morph
