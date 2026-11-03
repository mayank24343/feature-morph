#pragma once
#include <glm/glm.hpp>
#include <vector>

namespace morph {

// Directed line segment PQ in pixel coordinates.
struct Line {
    glm::vec2 p{0.f};
    glm::vec2 q{0.f};
};

enum class InterpMode {
    Endpoints,          // lerp P and Q (a rotating line shrinks mid-way)
    CenterAngleLength   // lerp center, orientation, length (paper's 2nd method)
};

class LineInterpolator {
public:
    // Interpolate one line pair at time t in [0,1].
    static Line interpolate(const Line& l0, const Line& l1, float t,
                            InterpMode mode = InterpMode::Endpoints);

    // Interpolate corresponding line sets. Requires l0.size() == l1.size().
    static std::vector<Line> interpolate(const std::vector<Line>& l0,
                                         const std::vector<Line>& l1, float t,
                                         InterpMode mode = InterpMode::Endpoints);
};

}  // namespace morph