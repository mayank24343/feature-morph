#pragma once
#include "morph/Image.h"

namespace morph {

class CrossDissolver {
public:
    // out = (1 - t) * a + t * b. Images must have identical dimensions.
    static Image dissolve(const Image& a, const Image& b, float t);
};

}  // namespace morph