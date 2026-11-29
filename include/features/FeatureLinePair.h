#pragma once

#include "features/FeatureLine.h"

namespace morph {

// source belongs to image A; destination belongs to image B.
// Endpoint correspondence is positional: source.p <-> destination.p,
// and source.q <-> destination.q.
struct FeatureLinePair {
    FeatureLine source;
    FeatureLine destination;
};

} // namespace morph
