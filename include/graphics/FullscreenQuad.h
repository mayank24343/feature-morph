#pragma once

#include <glad/gl.h>

namespace morph {

class FullscreenQuad {
public:
    FullscreenQuad() = default;
    ~FullscreenQuad();

    FullscreenQuad(const FullscreenQuad&) = delete;
    FullscreenQuad& operator=(const FullscreenQuad&) = delete;

    FullscreenQuad(FullscreenQuad&& other) noexcept;
    FullscreenQuad& operator=(FullscreenQuad&& other) noexcept;

    void initialize();
    void draw() const;

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
};

} // namespace morph
