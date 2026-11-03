#include "morph/CrossDissolver.h"
#include <algorithm>
#include <stdexcept>

namespace morph {

Image CrossDissolver::dissolve(const Image& a, const Image& b, float t) {
    if (a.width != b.width || a.height != b.height)
        throw std::invalid_argument("CrossDissolver: image size mismatch");
    t = std::clamp(t, 0.f, 1.f);

    Image out;
    out.width = a.width; out.height = a.height;
    out.rgba.resize(a.rgba.size());
    for (size_t i = 0; i < a.rgba.size(); ++i) {
        float v = (1.f - t) * a.rgba[i] + t * b.rgba[i];
        out.rgba[i] = static_cast<std::uint8_t>(v + 0.5f);
    }
    return out;
}

}  // namespace morph