#include "features/LineInterpolator.h"

#include <stdexcept>

namespace morph {

FeatureLine LineInterpolator::interpolate(
    const FeatureLinePair& pair,
    float t
) {
    if (t < 0.0f || t > 1.0f) {
        throw std::out_of_range(
            "LineInterpolator: t must be in the interval [0, 1]"
        );
    }

    const glm::vec2 p = (1.0f - t) * pair.source.p
                      + t * pair.destination.p;

    const glm::vec2 q = (1.0f - t) * pair.source.q
                      + t * pair.destination.q;

    return FeatureLine{p, q};
}

std::vector<FeatureLine> LineInterpolator::interpolateAll(
    const std::vector<FeatureLinePair>& pairs,
    float t
) {
    if (t < 0.0f || t > 1.0f) {
        throw std::out_of_range(
            "LineInterpolator: t must be in the interval [0, 1]"
        );
    }

    std::vector<FeatureLine> result;
    result.reserve(pairs.size());

    for (const FeatureLinePair& pair : pairs) {
        result.push_back(interpolate(pair, t));
    }

    return result;
}

} // namespace morph
