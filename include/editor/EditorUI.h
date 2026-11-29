#pragma once
#include <string>
#include <glm/vec2.hpp>
struct GLFWwindow;
namespace morph {
class Texture;
class FeatureLineSet;
class EditorUI {
public:
    void initialize(GLFWwindow* window);
    void shutdown();
    void beginFrame();
    void draw(const Texture& imageA, const Texture& imageB, unsigned int morphTexture,
              float& morphTime, bool& showFeatureLines, bool& exportRequested,
              bool& playbackActive, float& playbackSpeed, int& exportFrameCount,
              bool& exportFeatureOverlay, FeatureLineSet& featurePairs,
              std::string& importJsonPath, bool& importRequested,
              std::string& exportJsonPath, bool& exportLinesRequested, const std::string& status,
              std::string& imageAPath,std::string& imageBPath,
              bool& loadARequested,bool& loadBRequested,bool& swapRequested,
              bool& initializeFacesRequested, bool& exportMediaRequested,
              int& exportFps, std::string& exportFormat, int& faceDensityIndex,
              int canvasWidth, int canvasHeight, const glm::vec2& imageAOffset,
              const glm::vec2& imageBOffset);
    void render();
private:
    bool initialized_ = false;
};
}
