#include "morph/FeatureMorphRenderer.h"

#include <stdexcept>
#include <algorithm>
#include <vector>

#include <glad/gl.h>

namespace morph {

void FeatureMorphRenderer::initialize() {
    shader_.loadFromFiles(
        "shaders/common/fullscreen.vert",
        "shaders/warp/feature_morph.frag"
    );
}

void FeatureMorphRenderer::render(
    const Texture& imageA,
    const Texture& imageB,
    const std::vector<FeatureLinePair>& endpointPairs,
    const std::vector<FeatureLine>& intermediateLines,
    float t,
    const FullscreenQuad& quad,
    float a,
    float b,
    float p,
    int canvasWidth,
    int canvasHeight,
    const glm::vec2& offsetA,
    const glm::vec2& offsetB
) const {
    if (canvasWidth <= 0) canvasWidth = std::max(imageA.width(), imageB.width());
    if (canvasHeight <= 0) canvasHeight = std::max(imageA.height(), imageB.height());
    if (endpointPairs.size() != intermediateLines.size()) {
        throw std::invalid_argument(
            "FeatureMorphRenderer requires one intermediate line per endpoint pair"
        );
    }
    if (endpointPairs.size() > static_cast<std::size_t>(MaxLines)) {
        throw std::invalid_argument("FeatureMorphRenderer: exceeds MaxLines");
    }
    if (t < 0.0f || t > 1.0f) {
        throw std::invalid_argument("Morph time t must be in [0, 1]");
    }
    if (a < 0.0f || b < 0.0f) {
        throw std::invalid_argument("Weight parameters a and b must be nonnegative");
    }

    std::vector<float> referenceP, referenceQ;
    std::vector<float> imageAP, imageAQ, imageBP, imageBQ;
    const std::size_t count = endpointPairs.size();
    referenceP.reserve(count * 2);
    referenceQ.reserve(count * 2);
    imageAP.reserve(count * 2);
    imageAQ.reserve(count * 2);
    imageBP.reserve(count * 2);
    imageBQ.reserve(count * 2);

    for (std::size_t i = 0; i < count; ++i) {
        const FeatureLine& ref = intermediateLines[i];
        const FeatureLine& lineA = endpointPairs[i].source;
        const FeatureLine& lineB = endpointPairs[i].destination;

        const glm::vec2 ap = lineA.p + offsetA, aq = lineA.q + offsetA;
        const glm::vec2 bp = lineB.p + offsetB, bq = lineB.q + offsetB;
        referenceP.insert(referenceP.end(), {ref.p.x, ref.p.y});
        referenceQ.insert(referenceQ.end(), {ref.q.x, ref.q.y});
        imageAP.insert(imageAP.end(), {ap.x, ap.y});
        imageAQ.insert(imageAQ.end(), {aq.x, aq.y});
        imageBP.insert(imageBP.end(), {bp.x, bp.y});
        imageBQ.insert(imageBQ.end(), {bq.x, bq.y});
    }

    shader_.use();
    glUniform1i(glGetUniformLocation(shader_.id(), "uImageA"), 0);
    glUniform1i(glGetUniformLocation(shader_.id(), "uImageB"), 1);
    glUniform2f(
        glGetUniformLocation(shader_.id(), "uImageSize"),
        static_cast<float>(canvasWidth),
        static_cast<float>(canvasHeight)
    );
    glUniform2f(glGetUniformLocation(shader_.id(), "uImageASize"),
                static_cast<float>(imageA.width()), static_cast<float>(imageA.height()));
    glUniform2f(glGetUniformLocation(shader_.id(), "uImageBSize"),
                static_cast<float>(imageB.width()), static_cast<float>(imageB.height()));
    glUniform2f(glGetUniformLocation(shader_.id(), "uOffsetA"), offsetA.x, offsetA.y);
    glUniform2f(glGetUniformLocation(shader_.id(), "uOffsetB"), offsetB.x, offsetB.y);
    glUniform1i(
        glGetUniformLocation(shader_.id(), "uLineCount"),
        static_cast<GLint>(count)
    );
    glUniform1f(glGetUniformLocation(shader_.id(), "uMorphTime"), t);
    glUniform1f(glGetUniformLocation(shader_.id(), "uA"), a);
    glUniform1f(glGetUniformLocation(shader_.id(), "uB"), b);
    glUniform1f(glGetUniformLocation(shader_.id(), "uP"), p);

    if (count > 0) {
        glUniform2fv(glGetUniformLocation(shader_.id(), "uReferenceP[0]"),
                     static_cast<GLsizei>(count), referenceP.data());
        glUniform2fv(glGetUniformLocation(shader_.id(), "uReferenceQ[0]"),
                     static_cast<GLsizei>(count), referenceQ.data());
        glUniform2fv(glGetUniformLocation(shader_.id(), "uImageAP[0]"),
                     static_cast<GLsizei>(count), imageAP.data());
        glUniform2fv(glGetUniformLocation(shader_.id(), "uImageAQ[0]"),
                     static_cast<GLsizei>(count), imageAQ.data());
        glUniform2fv(glGetUniformLocation(shader_.id(), "uImageBP[0]"),
                     static_cast<GLsizei>(count), imageBP.data());
        glUniform2fv(glGetUniformLocation(shader_.id(), "uImageBQ[0]"),
                     static_cast<GLsizei>(count), imageBQ.data());
    }

    imageA.bind(0);
    imageB.bind(1);
    quad.draw();
}

} // namespace morph
