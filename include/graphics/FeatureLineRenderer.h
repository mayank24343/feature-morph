#pragma once

#include <vector>
#include <glad/gl.h>
#include <glm/vec3.hpp>

#include "features/FeatureLine.h"
#include "graphics/Shader.h"

namespace morph {

// Draws image-space feature lines over the image currently displayed.
// Coordinates use the same top-left-origin pixel convention as FeatureLine.
class FeatureLineRenderer {
public:
    FeatureLineRenderer() = default;
    ~FeatureLineRenderer();

    FeatureLineRenderer(const FeatureLineRenderer&) = delete;
    FeatureLineRenderer& operator=(const FeatureLineRenderer&) = delete;

    FeatureLineRenderer(FeatureLineRenderer&& other) noexcept;
    FeatureLineRenderer& operator=(FeatureLineRenderer&& other) noexcept;

    void initialize();

    void draw(
        const std::vector<FeatureLine>& lines,
        int imageWidth,
        int imageHeight,
        const glm::vec3& color
    ) const;

private:
    struct Vertex {
        glm::vec2 position;
        glm::vec3 color;
    };

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    Shader shader_;
};

} // namespace morph
