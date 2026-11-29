#include "core/Window.h"

#include <iostream>
#include <stdexcept>
#include <utility>

#include <glad/gl.h>

namespace morph {

Window::Window(int width, int height, const std::string& title)
    : width_(width), height_(height) {

    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Failed to initialize GLFW.");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    window_ = glfwCreateWindow(
        width, height, title.c_str(), nullptr, nullptr
    );

    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window.");
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1); // Enable vertical synchronization.

    const int versionLoaded = gladLoadGL(
        reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)
    );

    if (versionLoaded == 0) {
        glfwDestroyWindow(window_);
        window_ = nullptr;
        glfwTerminate();
        throw std::runtime_error("Failed to initialize GLAD.");
    }

    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window_, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    std::cout << "OpenGL version: "
              << reinterpret_cast<const char*>(glGetString(GL_VERSION))
              << '\n';
    std::cout << "Renderer: "
              << reinterpret_cast<const char*>(glGetString(GL_RENDERER))
              << '\n';
}

Window::~Window() {
    if (window_) {
        glfwDestroyWindow(window_);
        window_ = nullptr;
    }
    glfwTerminate();
}

Window::Window(Window&& other) noexcept
    : window_(std::exchange(other.window_, nullptr)),
      width_(other.width_),
      height_(other.height_) {
    if (window_) {
        glfwSetWindowUserPointer(window_, this);
    }
}

Window& Window::operator=(Window&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (window_) {
        glfwDestroyWindow(window_);
        glfwTerminate();
    }

    window_ = std::exchange(other.window_, nullptr);
    width_ = other.width_;
    height_ = other.height_;

    if (window_) {
        glfwSetWindowUserPointer(window_, this);
    }

    return *this;
}

bool Window::shouldClose() const {
    return !window_ || glfwWindowShouldClose(window_) == GLFW_TRUE;
}

void Window::pollEvents() const {
    glfwPollEvents();
}

void Window::swapBuffers() const {
    if (window_) {
        glfwSwapBuffers(window_);
    }
}

void Window::requestClose() const {
    if (window_) {
        glfwSetWindowShouldClose(window_, GLFW_TRUE);
    }
}

void Window::framebufferSizeCallback(
    GLFWwindow* window, int width, int height
) {
    auto* self = static_cast<Window*>(
        glfwGetWindowUserPointer(window)
    );

    if (self) {
        self->width_ = width;
        self->height_ = height;
    }

    glViewport(0, 0, width, height);
}

} // namespace morph
