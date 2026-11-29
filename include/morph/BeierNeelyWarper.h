#pragma once

#include "features/FeatureLine.h"
#include "graphics/Shader.h"
#include "graphics/Texture.h"
#include "graphics/FullscreenQuad.h"

namespace morph {

// First implementation: one reference/target line pair.
// Renders the warped input texture into the currently bound framebuffer.
class BeierNeelyWarper {
public:
    void initialize();

    void warpSingleLine(
        const Texture& input,
        const FeatureLine& referenceLine,
        const FeatureLine& targetLine,
        const FullscreenQuad& quad
    ) const;

private:
    Shader shader_;
};

} // namespace morph
