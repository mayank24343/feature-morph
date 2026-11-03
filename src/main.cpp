#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cstdio>
#include "morph/ImageWarper.h"
#include "morph/LineInterpolator.h"
#include "morph/CrossDissolver.h"

static void glfwError(int code, const char* msg) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, msg);
}

int main() {
    glfwSetErrorCallback(glfwError);
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1280, 800, "Feature-Based Image Morphing", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "Failed to initialize GLAD\n");
        return -1;
    }
    std::printf("OpenGL %s\n", glGetString(GL_VERSION));

    // ---- ImGui ----
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    // ---- Morph core ----
    morph::ImageWarper warper;
    if (!warper.init(MORPH_SHADER_DIR)) return -1;
    // TODO: load images (morph::loadImage), upload via warper.uploadTexture,
    //       hold line sets for both images, and show warper.resultTexture()
    //       via ImGui::Image in the editor.

    float t = 0.5f;
    morph::WeightParams wp;
    int numFrames = 30;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Morph Controls");
        ImGui::SliderFloat("t", &t, 0.f, 1.f);
        ImGui::SliderFloat("a", &wp.a, 0.001f, 2.f);
        ImGui::SliderFloat("b", &wp.b, 0.f, 3.f);
        ImGui::SliderFloat("p", &wp.p, 0.f, 1.f);
        ImGui::InputInt("Frames", &numFrames);
        if (ImGui::Button("Render sequence")) {
            // TODO: for i in [0, numFrames): interpolate lines, warp both images,
            //       dissolve, savePNG to output/frames/frame_XXXX.png
        }
        ImGui::End();

        // TODO: editor panel: image canvases, draw/delete/drag lines, load/save JSON.

        ImGui::Render();
        int fbW, fbH; glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClearColor(0.1f, 0.1f, 0.12f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}