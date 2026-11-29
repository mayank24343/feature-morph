#include "morph/MultiLineBeierNeelyWarper.h"

#include <stdexcept>
#include <vector>

namespace morph {

void MultiLineBeierNeelyWarper::initialize() {
    shader_.loadFromFiles(
        "shaders/common/fullscreen.vert",
        "shaders/warp/multi_line_warp.frag"
    );
}

void MultiLineBeierNeelyWarper::warp(
    const Texture& input,
    const std::vector<FeatureLinePair>& linePairs,
    const FullscreenQuad& quad,
    float a,
    float b,
    float p
) const {
    if (linePairs.size() > static_cast<std::size_t>(MaxLines)) {
        throw std::invalid_argument(
            "MultiLineBeierNeelyWarper: exceeds MaxLines"
        );
    }
    if (a < 0.0f || b < 0.0f) {
        throw std::invalid_argument("Weight parameters a and b must be nonnegative");
    }

    std::vector<float> referenceP;
    std::vector<float> referenceQ;
    std::vector<float> targetP;
    std::vector<float> targetQ;

    referenceP.reserve(linePairs.size() * 2);
    referenceQ.reserve(linePairs.size() * 2);
    targetP.reserve(linePairs.size() * 2);
    targetQ.reserve(linePairs.size() * 2);

    for (const FeatureLinePair& pair : linePairs) {
        referenceP.push_back(pair.source.p.x);
        referenceP.push_back(pair.source.p.y);
        referenceQ.push_back(pair.source.q.x);
        referenceQ.push_back(pair.source.q.y);

        targetP.push_back(pair.destination.p.x);
        targetP.push_back(pair.destination.p.y);
        targetQ.push_back(pair.destination.q.x);
        targetQ.push_back(pair.destination.q.y);
    }

    shader_.use();

    glUniform1i(
        glGetUniformLocation(shader_.id(), "uInputImage"), 0
    );
    glUniform2f(
        glGetUniformLocation(shader_.id(), "uImageSize"),
        static_cast<float>(input.width()),
        static_cast<float>(input.height())
    );
    glUniform1i(
        glGetUniformLocation(shader_.id(), "uLineCount"),
        static_cast<GLint>(linePairs.size())
    );
    glUniform1f(glGetUniformLocation(shader_.id(), "uA"), a);
    glUniform1f(glGetUniformLocation(shader_.id(), "uB"), b);
    glUniform1f(glGetUniformLocation(shader_.id(), "uP"), p);

    if (!linePairs.empty()) {
        glUniform2fv(
            glGetUniformLocation(shader_.id(), "uReferenceP[0]"),
            static_cast<GLsizei>(linePairs.size()),
            referenceP.data()
        );
        glUniform2fv(
            glGetUniformLocation(shader_.id(), "uReferenceQ[0]"),
            static_cast<GLsizei>(linePairs.size()),
            referenceQ.data()
        );
        glUniform2fv(
            glGetUniformLocation(shader_.id(), "uTargetP[0]"),
            static_cast<GLsizei>(linePairs.size()),
            targetP.data()
        );
        glUniform2fv(
            glGetUniformLocation(shader_.id(), "uTargetQ[0]"),
            static_cast<GLsizei>(linePairs.size()),
            targetQ.data()
        );
    }

    input.bind(0);
    quad.draw();
}

} // namespace morph
