#include "morph/ImageWarper.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace morph {

static std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) { std::fprintf(stderr, "Cannot open %s\n", path.c_str()); return {}; }
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

static GLuint compile(GLenum type, const std::string& src, const char* name) {
    GLuint s = glCreateShader(type);
    const char* c = src.c_str();
    glShaderSource(s, 1, &c, nullptr);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]; glGetShaderInfoLog(s, sizeof log, nullptr, log);
        std::fprintf(stderr, "Shader compile error (%s):\n%s\n", name, log);
    }
    return s;
}

GLuint ImageWarper::buildProgram(const std::string& vsPath, const std::string& fsPath) {
    GLuint vs = compile(GL_VERTEX_SHADER,   readFile(vsPath), vsPath.c_str());
    GLuint fs = compile(GL_FRAGMENT_SHADER, readFile(fsPath), fsPath.c_str());
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok = 0; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]; glGetProgramInfoLog(prog, sizeof log, nullptr, log);
        std::fprintf(stderr, "Program link error:\n%s\n", log);
    }
    glDeleteShader(vs); glDeleteShader(fs);
    return prog;
}

bool ImageWarper::init(const std::string& shaderDir) {
    m_program = buildProgram(shaderDir + "/morph.vert", shaderDir + "/morph.frag");
    glGenVertexArrays(1, &m_vao);  // empty VAO; vertex shader uses gl_VertexID
    return m_program != 0;
}

ImageWarper::~ImageWarper() {
    if (m_program) glDeleteProgram(m_program);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    if (m_colorTex) glDeleteTextures(1, &m_colorTex);
}

GLuint ImageWarper::uploadTexture(const Image& img) {
    GLuint tex; glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, img.width, img.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, img.rgba.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return tex;
}

void ImageWarper::ensureTarget(int w, int h) {
    if (m_fbo && w == m_w && h == m_h) return;
    m_w = w; m_h = h;
    if (!m_fbo) glGenFramebuffers(1, &m_fbo);
    if (m_colorTex) glDeleteTextures(1, &m_colorTex);
    glGenTextures(1, &m_colorTex);
    glBindTexture(GL_TEXTURE_2D, m_colorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_colorTex, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::fprintf(stderr, "Warper FBO incomplete\n");
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ImageWarper::warp(GLuint srcTex, int w, int h,
                       const std::vector<Line>& srcLines,
                       const std::vector<Line>& dstLines,
                       const WeightParams& wp) {
    ensureTarget(w, h);
    const int n = static_cast<int>(std::min<size_t>({srcLines.size(), dstLines.size(), kMaxLines}));

    std::vector<glm::vec4> src(kMaxLines), dst(kMaxLines);
    for (int i = 0; i < n; ++i) {
        src[i] = { srcLines[i].p, srcLines[i].q };
        dst[i] = { dstLines[i].p, dstLines[i].q };
    }

    GLint prevFbo; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    GLint vp[4];   glGetIntegerv(GL_VIEWPORT, vp);

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, w, h);
    glUseProgram(m_program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, srcTex);
    glUniform1i (glGetUniformLocation(m_program, "uSource"), 0);
    glUniform2f (glGetUniformLocation(m_program, "uResolution"), float(w), float(h));
    glUniform1i (glGetUniformLocation(m_program, "uNumLines"), n);
    glUniform4fv(glGetUniformLocation(m_program, "uSrcLines"), kMaxLines, &src[0].x);
    glUniform4fv(glGetUniformLocation(m_program, "uDstLines"), kMaxLines, &dst[0].x);
    glUniform1f (glGetUniformLocation(m_program, "uA"), wp.a);
    glUniform1f (glGetUniformLocation(m_program, "uB"), wp.b);
    glUniform1f (glGetUniformLocation(m_program, "uP"), wp.p);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
}

Image ImageWarper::readback() const {
    Image img; img.width = m_w; img.height = m_h;
    img.rgba.resize(static_cast<size_t>(m_w) * m_h * 4);
    GLint prev; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, m_w, m_h, GL_RGBA, GL_UNSIGNED_BYTE, img.rgba.data());
    glBindFramebuffer(GL_FRAMEBUFFER, prev);
    return img;
}

}  // namespace morph