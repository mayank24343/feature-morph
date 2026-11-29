#include "morph/WarpMath.h"

#include <stdexcept>
#include <cmath>
#include <glm/geometric.hpp>

namespace morph {

glm::vec2 WarpMath::mapOutputToInput(
    const glm::vec2& outputPoint,
    const FeatureLine& referenceLine,
    const FeatureLine& targetLine
) {
    const glm::vec2 referenceDirection = referenceLine.q - referenceLine.p;
    const glm::vec2 targetDirection = targetLine.q - targetLine.p;

    const float referenceLengthSquared =
        glm::dot(referenceDirection, referenceDirection);
    const float targetLengthSquared =
        glm::dot(targetDirection, targetDirection);

    constexpr float epsilon = 1e-12f;

    if (referenceLengthSquared <= epsilon || targetLengthSquared <= epsilon) {
        throw std::invalid_argument(
            "WarpMath: reference and target lines must have nonzero length"
        );
    }

    const float referenceLength = std::sqrt(referenceLengthSquared);
    const float targetLength = std::sqrt(targetLengthSquared);

    // Unit-independent coordinate along the reference line.
    const glm::vec2 relative = outputPoint - referenceLine.p;
    const float u = glm::dot(relative, referenceDirection)
                 / referenceLengthSquared;

    // Signed perpendicular distance from the reference line.
    const glm::vec2 referencePerpendicular(
        -referenceDirection.y,
         referenceDirection.x
    );
    const float v = glm::dot(relative, referencePerpendicular)
                  / referenceLength;

    // Reconstruct the corresponding location relative to targetLine.
    const glm::vec2 targetPerpendicular(
        -targetDirection.y,
         targetDirection.x
    );

    return targetLine.p
         + u * targetDirection
         + (v / targetLength) * targetPerpendicular;
}

} // namespace morph
