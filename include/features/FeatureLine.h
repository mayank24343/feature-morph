#pragma once

#include <glm/vec2.hpp>

namespace morph {

// A directed 2D line segment in image-space pixel coordinates.
// Origin: top-left. +x points right; +y points down.
struct FeatureLine {
    glm::vec2 p{0.0f, 0.0f};
    glm::vec2 q{0.0f, 0.0f};

    FeatureLine() = default;
    FeatureLine(const glm::vec2& start, const glm::vec2& end);

    float length() const;
    glm::vec2 direction() const;
    glm::vec2 midpoint() const;
    bool isDegenerate(float epsilon = 1e-6f) const;
};

} // namespace morph
