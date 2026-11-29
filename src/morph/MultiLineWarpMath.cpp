#include "morph/MultiLineWarpMath.h"

#include <cmath>
#include <stdexcept>

#include <glm/geometric.hpp>

namespace morph {
namespace {

struct LineContribution {
    glm::vec2 displacement{0.0f, 0.0f};
    float weight = 0.0f;
};

LineContribution contributionForLine(
    const glm::vec2& x,
    const FeatureLine& reference,
    const FeatureLine& target,
    float a,
    float b,
    float p
) {
    const glm::vec2 d = reference.q - reference.p;
    const glm::vec2 dTarget = target.q - target.p;

    const float lengthSquared = glm::dot(d, d);
    const float targetLength = glm::length(dTarget);

    constexpr float epsilon = 1e-12f;
    if (lengthSquared <= epsilon || targetLength <= epsilon) {
        // Degenerate correspondences are ignored rather than allowed to
        // inject NaNs into the weighted sum.
        return {};
    }

    const float referenceLength = std::sqrt(lengthSquared);
    const glm::vec2 relative = x - reference.p;

    const float u = glm::dot(relative, d) / lengthSquared;
    const glm::vec2 perpendicular(-d.y, d.x);
    const float v = glm::dot(relative, perpendicular) / referenceLength;

    const glm::vec2 targetPerpendicular(-dTarget.y, dTarget.x);
    const glm::vec2 mapped = target.p
        + u * dTarget
        + (v / targetLength) * targetPerpendicular;

    // Distance from X to the finite reference segment, not its infinite line.
    float distance = 0.0f;
    if (u < 0.0f) {
        distance = glm::length(x - reference.p);
    } else if (u > 1.0f) {
        distance = glm::length(x - reference.q);
    } else {
        distance = std::abs(v);
    }

    const float denominator = a + distance;
    if (denominator <= 0.0f) {
        return {};
    }

    const float weight =
        std::pow(referenceLength, p) / std::pow(denominator, b);

    if (!std::isfinite(weight) || weight <= 0.0f) {
        return {};
    }

    return {mapped - x, weight};
}

} // namespace

glm::vec2 MultiLineWarpMath::mapOutputToInput(
    const glm::vec2& outputPoint,
    const std::vector<FeatureLinePair>& linePairs,
    float a,
    float b,
    float p
) {
    if (a < 0.0f || b < 0.0f || !std::isfinite(a)
        || !std::isfinite(b) || !std::isfinite(p)) {
        throw std::invalid_argument(
            "MultiLineWarpMath: invalid weight parameters"
        );
    }

    if (linePairs.empty()) {
        return outputPoint;
    }

    glm::vec2 weightedDisplacement(0.0f, 0.0f);
    float totalWeight = 0.0f;

    for (const FeatureLinePair& pair : linePairs) {
        const LineContribution contribution = contributionForLine(
            outputPoint, pair.source, pair.destination, a, b, p
        );

        weightedDisplacement +=
            contribution.weight * contribution.displacement;
        totalWeight += contribution.weight;
    }

    if (totalWeight <= 1e-20f || !std::isfinite(totalWeight)) {
        return outputPoint;
    }

    return outputPoint + weightedDisplacement / totalWeight;
}

} // namespace morph
