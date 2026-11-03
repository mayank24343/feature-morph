#include "morph/LineInterpolator.h"
#include <cmath>
#include <stdexcept>

namespace morph {

static float lerpAngle(float a, float b, float t) {
    const float twoPi = 6.28318530718f;
    float d = std::fmod(b - a, twoPi);
    if (d >  3.14159265f) d -= twoPi;
    if (d < -3.14159265f) d += twoPi;
    return a + d * t;  // shortest-arc interpolation
}

Line LineInterpolator::interpolate(const Line& l0, const Line& l1, float t,
                                   InterpMode mode) {
    if (mode == InterpMode::Endpoints) {
        return { glm::mix(l0.p, l1.p, t), glm::mix(l0.q, l1.q, t) };
    }
    // Center / angle / length
    glm::vec2 c0 = 0.5f * (l0.p + l0.q), c1 = 0.5f * (l1.p + l1.q);
    glm::vec2 d0 = l0.q - l0.p,          d1 = l1.q - l1.p;
    float ang = lerpAngle(std::atan2(d0.y, d0.x), std::atan2(d1.y, d1.x), t);
    float len = glm::mix(glm::length(d0), glm::length(d1), t);
    glm::vec2 c = glm::mix(c0, c1, t);
    glm::vec2 half = 0.5f * len * glm::vec2(std::cos(ang), std::sin(ang));
    return { c - half, c + half };
}

std::vector<Line> LineInterpolator::interpolate(const std::vector<Line>& l0,
                                                const std::vector<Line>& l1,
                                                float t, InterpMode mode) {
    if (l0.size() != l1.size())
        throw std::invalid_argument("Line sets must have equal size");
    std::vector<Line> out;
    out.reserve(l0.size());
    for (size_t i = 0; i < l0.size(); ++i)
        out.push_back(interpolate(l0[i], l1[i], t, mode));
    return out;
}

}  // namespace morph