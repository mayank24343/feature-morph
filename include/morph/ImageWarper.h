#pragma once
#include <glad/glad.h>
#include <string>
#include <vector>
#include "morph/Image.h"
#include "morph/LineInterpolator.h"

namespace morph {

// Weight = ( length^p / (a + dist) )^b   (Beier-Neely eq. 4)
struct WeightParams {
    float a = 0.5f;   // small > 0: exact control; larger: smoother
    float b = 1.25f;  // falloff with distance, useful range [0.5, 2]
    float p = 0.5f;   // length influence, range [0, 1]
};

class ImageWarper {
public:
    static constexpr int kMaxLines = 64;  // must match MAX_LINES in morph.frag

    ImageWarper() = default;
    ~ImageWarper();
    ImageWarper(const ImageWarper&) = delete;
    ImageWarper& operator=(const ImageWarper&) = delete;

    // Requires a current GL 3.3 core context.
    bool init(const std::string& shaderDir);

    GLuint uploadTexture(const Image& img);   // caller owns returned texture

    // Warp `srcTex` (lines srcLines) into the shape defined by dstLines.
    // Result is rendered into an internal FBO of size (w, h).
    void warp(GLuint srcTex, int w, int h,
              const std::vector<Line>& srcLines,
              const std::vector<Line>& dstLines,
              const WeightParams& wp = {});

    GLuint resultTexture() const { return m_colorTex; }
    Image  readback() const;  // glReadPixels from last warp result

private:
    void ensureTarget(int w, int h);
    GLuint buildProgram(const std::string& vsPath, const std::string& fsPath);

    GLuint m_program = 0, m_vao = 0, m_fbo = 0, m_colorTex = 0;
    int m_w = 0, m_h = 0;
};

}  // namespace morph