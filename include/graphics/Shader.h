#pragma once

#include <string>
#include <glad/gl.h>

namespace morph {

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void loadFromFiles(
        const std::string& vertexPath,
        const std::string& fragmentPath
    );

    void use() const;
    GLuint id() const { return program_; }

private:
    GLuint program_ = 0;

    static std::string readFile(const std::string& path);
    static GLuint compile(GLenum type, const std::string& source);
    static void checkProgramLink(GLuint program);
};

} // namespace morph
