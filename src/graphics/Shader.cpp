#include "graphics/Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace morph {

Shader::~Shader() {
    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

Shader::Shader(Shader&& other) noexcept
    : program_(std::exchange(other.program_, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (program_ != 0) {
        glDeleteProgram(program_);
    }

    program_ = std::exchange(other.program_, 0);
    return *this;
}

std::string Shader::readFile(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("Could not open shader file: " + path);
    }

    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

GLuint Shader::compile(GLenum type, const std::string& source) {
    const GLuint shader = glCreateShader(type);
    const char* sourcePointer = source.c_str();

    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success != GL_TRUE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());

        glDeleteShader(shader);

        throw std::runtime_error(
            "Shader compilation failed:\n" + log
        );
    }

    return shader;
}

void Shader::checkProgramLink(GLuint program) {
    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (success != GL_TRUE) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);

        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());

        throw std::runtime_error(
            "Shader program linking failed:\n" + log
        );
    }
}

void Shader::loadFromFiles(
    const std::string& vertexPath,
    const std::string& fragmentPath
) {
    const std::string vertexSource = readFile(vertexPath);
    const std::string fragmentSource = readFile(fragmentPath);

    const GLuint vertex = compile(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = 0;

    try {
        fragment = compile(GL_FRAGMENT_SHADER, fragmentSource);
    } catch (...) {
        glDeleteShader(vertex);
        throw;
    }

    const GLuint candidateProgram = glCreateProgram();
    glAttachShader(candidateProgram, vertex);
    glAttachShader(candidateProgram, fragment);
    glLinkProgram(candidateProgram);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    try {
        checkProgramLink(candidateProgram);
    } catch (...) {
        glDeleteProgram(candidateProgram);
        throw;
    }

    if (program_ != 0) {
        glDeleteProgram(program_);
    }

    program_ = candidateProgram;
}

void Shader::use() const {
    glUseProgram(program_);
}

} // namespace morph
