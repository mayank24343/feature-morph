#pragma once
#include <glad/gl.h>

namespace morph {

// Color-only off-screen target used to make the live morph an ImGui image.
class Framebuffer {
public:
    Framebuffer() = default;
    ~Framebuffer();
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;
    void initialize(int width, int height);
    void bind() const;
    static void unbind();
    GLuint colorTexture() const noexcept { return colorTexture_; }
    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
private:
    GLuint framebuffer_ = 0;
    GLuint colorTexture_ = 0;
    int width_ = 0;
    int height_ = 0;
};
}
