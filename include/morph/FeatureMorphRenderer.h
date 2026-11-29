#pragma once

#include <vector>
#include <glm/vec2.hpp>

#include "features/FeatureLinePair.h"
#include "graphics/FullscreenQuad.h"
#include "graphics/Shader.h"
#include "graphics/Texture.h"

namespace morph {

// Renders one Beier-Neely morph frame. For every output pixel, the shader
// inverse-warps both images toward the same interpolated feature geometry,
// then cross-dissolves the two sampled colors.
class FeatureMorphRenderer {
public:
    static constexpr int MaxLines = 64;

    void initialize();

    void render(
        const Texture& imageA,
        const Texture& imageB,
        const std::vector<FeatureLinePair>& endpointPairs,
        const std::vector<FeatureLine>& intermediateLines,
        float t,
        const FullscreenQuad& quad,
        float a = 0.001f,
        float b = 2.0f,
        float p = 0.5f,
        int canvasWidth = 0,
        int canvasHeight = 0,
        const glm::vec2& offsetA = glm::vec2(0.0f),
        const glm::vec2& offsetB = glm::vec2(0.0f)
    ) const;

private:
    Shader shader_;
};

} // namespace morph
