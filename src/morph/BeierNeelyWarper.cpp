#include "morph/BeierNeelyWarper.h"

#include <stdexcept>

#include <glm/geometric.hpp>

namespace morph {

void BeierNeelyWarper::initialize() {
    shader_.loadFromFiles(
        "shaders/common/fullscreen.vert",
        "shaders/warp/single_line_warp.frag"
    );

    shader_.use();
    glUniform1i(
        glGetUniformLocation(shader_.id(), "uInputImage"),
        0
    );
}

void BeierNeelyWarper::warpSingleLine(
    const Texture& input,
    const FeatureLine& referenceLine,
    const FeatureLine& targetLine,
    const FullscreenQuad& quad
) const {
    if (referenceLine.isDegenerate() || targetLine.isDegenerate()) {
        throw std::invalid_argument(
            "BeierNeelyWarper: feature lines must have nonzero length"
        );
    }

    shader_.use();

    glUniform2f(
        glGetUniformLocation(shader_.id(), "uImageSize"),
        static_cast<float>(input.width()),
        static_cast<float>(input.height())
    );

    glUniform2f(
        glGetUniformLocation(shader_.id(), "uReferenceP"),
        referenceLine.p.x, referenceLine.p.y
    );
    glUniform2f(
        glGetUniformLocation(shader_.id(), "uReferenceQ"),
        referenceLine.q.x, referenceLine.q.y
    );
    glUniform2f(
        glGetUniformLocation(shader_.id(), "uTargetP"),
        targetLine.p.x, targetLine.p.y
    );
    glUniform2f(
        glGetUniformLocation(shader_.id(), "uTargetQ"),
        targetLine.q.x, targetLine.q.y
    );

    input.bind(0);
    quad.draw();
}

} // namespace morph
