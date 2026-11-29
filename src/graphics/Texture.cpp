#include "graphics/Texture.h"

#include <iostream>
#include <stdexcept>
#include <utility>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace morph {

Texture::~Texture() {
    if (texture_ != 0) {
        glDeleteTextures(1, &texture_);
    }
}

Texture::Texture(Texture&& other) noexcept
    : texture_(std::exchange(other.texture_, 0)),
      width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)),
      channels_(std::exchange(other.channels_, 0)) {}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (texture_ != 0) {
        glDeleteTextures(1, &texture_);
    }

    texture_ = std::exchange(other.texture_, 0);
    width_ = std::exchange(other.width_, 0);
    height_ = std::exchange(other.height_, 0);
    channels_ = std::exchange(other.channels_, 0);

    return *this;
}

void Texture::loadFromFile(const std::string& path) {
    int loadedWidth = 0;
    int loadedHeight = 0;
    int loadedChannels = 0;

    // Flip rows so image top-left corresponds to the top of our UV mapping.
    stbi_set_flip_vertically_on_load(true);

    // Request RGBA for every input so the GPU upload path is uniform.
    // loadedChannels still reports the original file's channel count.
    unsigned char* pixels = stbi_load(
        path.c_str(),
        &loadedWidth,
        &loadedHeight,
        &loadedChannels,
        STBI_rgb_alpha
    );

    if (!pixels) {
        const std::string reason = stbi_failure_reason()
            ? stbi_failure_reason()
            : "unknown stb_image error";

        throw std::runtime_error(
            "Could not load image '" + path + "': " + reason
        );
    }

    constexpr GLenum externalFormat = GL_RGBA;
    constexpr GLenum internalFormat = GL_SRGB8_ALPHA8;

    GLuint candidateTexture = 0;
    glGenTextures(1, &candidateTexture);
    glBindTexture(GL_TEXTURE_2D, candidateTexture);

    // stb_image rows are tightly packed; align unpacking to one byte.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        static_cast<GLint>(internalFormat),
        loadedWidth,
        loadedHeight,
        0,
        externalFormat,
        GL_UNSIGNED_BYTE,
        pixels
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR
    );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    stbi_image_free(pixels);

    if (texture_ != 0) {
        glDeleteTextures(1, &texture_);
    }

    texture_ = candidateTexture;
    width_ = loadedWidth;
    height_ = loadedHeight;
    channels_ = loadedChannels;
}

void Texture::bind(GLuint textureUnit) const {
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D, texture_);
}

void Texture::unbind() const {
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace morph
