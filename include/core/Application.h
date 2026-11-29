#pragma once

#include <memory>
#include <glm/vec2.hpp>
#include <string>

#include "core/Window.h"
#include "graphics/Texture.h"
#include "graphics/Framebuffer.h"
#include "graphics/FullscreenQuad.h"
#include "graphics/FeatureLineRenderer.h"
#include "features/FeatureLineSet.h"
#include "features/LineInterpolator.h"
#include "morph/FeatureMorphRenderer.h"
#include "editor/EditorUI.h"

namespace morph {

class Application {
public:
    Application(std::string imageAPath, std::string imageBPath);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run();
    void exportSequence(const std::string& outputDirectory, int frameCount);
    void exportMedia(const std::string& outputDirectory, int frameCount, int fps, const std::string& format);

private:
    std::string imageAPath_;
    std::string imageBPath_;
    std::unique_ptr<Window> window_;

    Texture imageA_;
    Texture imageB_;
    FullscreenQuad quad_;
    FeatureLineRenderer featureLineRenderer_;
    FeatureMorphRenderer morphRenderer_;
    Framebuffer morphFramebuffer_;
    EditorUI editorUI_;
    int canvasWidth_ = 0;
    int canvasHeight_ = 0;
    glm::vec2 imageAOffset_{0.0f};
    glm::vec2 imageBOffset_{0.0f};

    FeatureLineSet featureLinePairs_;
    float morphTime_ = 0.5f;
    bool playbackActive_ = false;
    float playbackSpeed_ = 1.0f;
    bool showFeatureLines_ = true;
    bool exportRequested_ = false;
    int exportFrameCount_ = 31;
    bool exportFeatureOverlay_ = false;
    bool importRequested_ = false;
    bool exportLinesRequested_ = false;
    bool loadARequested_ = false;
    bool loadBRequested_ = false;
    bool swapRequested_ = false;
    bool initializeFacesRequested_ = false;
    bool exportMediaRequested_ = false;
    int exportFps_ = 30;
    int faceDensityIndex_ = 0;
    std::string exportFormat_ = "mp4";
    std::string faceRegions_ = "all";
    std::string importJsonPath_ = "outputs/feature_line_pairs.json";
    std::string exportJsonPath_ = "outputs/feature_line_pairs.json";
    std::string editorStatus_ = "Ready";

    void initialize();
    void importFeatureLines(const std::string& path);
    void initializeFaceLines();
    void refreshCanvas();
    void replaceImage(bool imageA, const std::string& path);
    void swapImages();
    void processInput(float deltaTime);
    void render(bool swapBuffers = true, bool renderEditor = true);
};

} // namespace morph
