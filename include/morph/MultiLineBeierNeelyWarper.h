#pragma once

#include <vector>

#include "features/FeatureLinePair.h"
#include "graphics/FullscreenQuad.h"
#include "graphics/Shader.h"
#include "graphics/Texture.h"

namespace morph {

class MultiLineBeierNeelyWarper {
public:
    static constexpr int MaxLines = 64;

    void initialize();

    // Each pair stores {reference/intermediate line, target/source line}.
    // Draws into the currently bound framebuffer.
    void warp(
        const Texture& input,
        const std::vector<FeatureLinePair>& linePairs,
        const FullscreenQuad& quad,
        float a = 0.001f,
        float b = 2.0f,
        float p = 0.5f
    ) const;

private:
    Shader shader_;
};

} // namespace morph
