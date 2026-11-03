#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace morph {

// RGBA8 image. Rows are stored BOTTOM-UP (OpenGL convention).
struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;  // size = width * height * 4

    bool empty() const { return width == 0 || height == 0; }
};

bool loadImage(const std::string& path, Image& out);
bool savePNG(const std::string& path, const Image& img);

}  // namespace morph