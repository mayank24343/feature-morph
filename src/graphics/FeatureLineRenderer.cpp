#include "graphics/FeatureLineRenderer.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace morph {

FeatureLineRenderer::~FeatureLineRenderer() {
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
    }
}

FeatureLineRenderer::FeatureLineRenderer(
    FeatureLineRenderer&& other
) noexcept
    : vao_(std::exchange(other.vao_, 0)),
      vbo_(std::exchange(other.vbo_, 0)),
      shader_(std::move(other.shader_)) {}

FeatureLineRenderer& FeatureLineRenderer::operator=(
    FeatureLineRenderer&& other
) noexcept {
    if (this == &other) {
        return *this;
    }

    if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
    if (vao_ != 0) glDeleteVertexArrays(1, &vao_);

    vao_ = std::exchange(other.vao_, 0);
    vbo_ = std::exchange(other.vbo_, 0);
    shader_ = std::move(other.shader_);

    return *this;
}

void FeatureLineRenderer::initialize() {
    shader_.loadFromFiles(
        "shaders/features/feature_lines.vert",
        "shaders/features/feature_lines.frag"
    );

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glBufferData(
        GL_ARRAY_BUFFER,
        0,
        nullptr,
        GL_DYNAMIC_DRAW
    );

    // Attribute 0: image-space pixel position.
    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, position))
    );
    glEnableVertexAttribArray(0);

    // Attribute 1: RGB color.
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, color))
    );
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void FeatureLineRenderer::draw(
    const std::vector<FeatureLine>& lines,
    int imageWidth,
    int imageHeight,
    const glm::vec3& color
) const {
    if (lines.empty() || imageWidth <= 0 || imageHeight <= 0) {
        return;
    }

    std::vector<Vertex> vertices;
    vertices.reserve(lines.size() * 2);

    for (const FeatureLine& line : lines) {
        vertices.push_back({line.p, color});
        vertices.push_back({line.q, color});
    }

    shader_.use();
    glUniform2f(
        glGetUniformLocation(shader_.id(), "uImageSize"),
        static_cast<float>(imageWidth),
        static_cast<float>(imageHeight)
    );

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
        vertices.data(),
        GL_DYNAMIC_DRAW
    );

    const GLint pointModeLocation = glGetUniformLocation(
        shader_.id(), "uIsPoint"
    );

    // Draw line segments. gl_PointCoord is not used for line fragments.
    glUniform1i(pointModeLocation, GL_FALSE);
    glLineWidth(3.0f);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices.size()));

    // Draw circular endpoint markers using the same vertices.
    glUniform1i(pointModeLocation, GL_TRUE);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glUniform1f(
        glGetUniformLocation(shader_.id(), "uPointSize"),
        10.0f
    );
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

} // namespace morph
