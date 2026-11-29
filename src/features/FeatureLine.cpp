#include "features/FeatureLine.h"

#include <cmath>
#include <glm/geometric.hpp>

namespace morph {

FeatureLine::FeatureLine(
    const glm::vec2& start,
    const glm::vec2& end
) : p(start), q(end) {}

float FeatureLine::length() const {
    return glm::length(q - p);
}

glm::vec2 FeatureLine::direction() const {
    return q - p;
}

glm::vec2 FeatureLine::midpoint() const {
    return 0.5f * (p + q);
}

bool FeatureLine::isDegenerate(float epsilon) const {
    return length() <= epsilon;
}

} // namespace morph
