#pragma once

#include <string>
#include <glad/gl.h>

namespace morph {

class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    void loadFromFile(const std::string& path);
    void bind(GLuint textureUnit = 0) const;
    void unbind() const;

    GLuint id() const { return texture_; }
    int width() const { return width_; }
    int height() const { return height_; }
    int channels() const { return channels_; }

private:
    GLuint texture_ = 0;
    int width_ = 0;
    int height_ = 0;
    int channels_ = 0;
};

} // namespace morph
