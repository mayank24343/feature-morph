#pragma once

#include <string>
#include <GLFW/glfw3.h>

namespace morph {

class Window {
public:
    Window(int width, int height, const std::string& title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    Window(Window&& other) noexcept;
    Window& operator=(Window&& other) noexcept;

    bool shouldClose() const;
    void pollEvents() const;
    void swapBuffers() const;
    void requestClose() const;

    GLFWwindow* nativeHandle() const { return window_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    GLFWwindow* window_ = nullptr;
    int width_ = 0;
    int height_ = 0;

    static void framebufferSizeCallback(
        GLFWwindow* window, int width, int height
    );
};

} // namespace morph
