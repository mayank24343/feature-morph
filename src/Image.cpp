#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include "morph/Image.h"
#include <cstdio>

namespace morph {

bool loadImage(const std::string& path, Image& out) {
    stbi_set_flip_vertically_on_load(1);  // -> bottom-up
    int w, h, n;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &n, 4);
    if (!data) {
        std::fprintf(stderr, "Failed to load image: %s\n", path.c_str());
        return false;
    }
    out.width = w;
    out.height = h;
    out.rgba.assign(data, data + static_cast<size_t>(w) * h * 4);
    stbi_image_free(data);
    return true;
}

bool savePNG(const std::string& path, const Image& img) {
    stbi_flip_vertically_on_write(1);
    return stbi_write_png(path.c_str(), img.width, img.height, 4,
                          img.rgba.data(), img.width * 4) != 0;
}

}  // namespace morph