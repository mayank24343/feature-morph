#include "core/Application.h"
#include "features/FeatureLineJsonImporter.h"
#include "features/FeatureLineJsonExporter.h"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <utility>

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

namespace morph {
namespace {
std::string shellQuote(const std::string& value) {
    std::string out = "'";
    for (char c : value) { if (c == '\'') out += "'\\''"; else out += c; }
    out += "'";
    return out;
}
} // namespace


Application::Application(std::string imageAPath, std::string imageBPath)
    : imageAPath_(std::move(imageAPath)),
      imageBPath_(std::move(imageBPath)) {
    initialize();
}

Application::~Application() { editorUI_.shutdown(); }

void Application::initialize() {
    window_ = std::make_unique<Window>(
        1800, 1200, "Feature Based Image Morphing"
    );

    imageA_.loadFromFile(imageAPath_);
    imageB_.loadFromFile(imageBPath_);

    refreshCanvas();

    quad_.initialize();
    featureLineRenderer_.initialize();
    morphRenderer_.initialize();
    editorUI_.initialize(window_->nativeHandle());

    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Demo correspondences for the two visible structures in the sample pair.
    // source = line in image A; destination = corresponding line in image B.
    featureLinePairs_.add({
        FeatureLine{{0.0f, 35.0f}, {640.0f, 395.0f}},
        FeatureLine{{0.0f, 100.0f}, {640.0f, 455.0f}}
    });
    featureLinePairs_.add({
        FeatureLine{{0.0f, 240.0f}, {640.0f, 240.0f}},
        FeatureLine{{0.0f, 290.0f}, {640.0f, 290.0f}}
    });

    std::cout << "Image A: " << imageAPath_ << '\n'
              << "Image B: " << imageBPath_ << '\n'
              << "Image dimensions — A: " << imageA_.width() << " x " << imageA_.height() << ", Image B: "
              << imageB_.width() << " x " << imageB_.height() << '\n'
              << "Morph canvas: " << canvasWidth_ << " x " << canvasHeight_ << '\n'
              << "Three-panel editor active. Edit feature pairs and use Play/ Pause to preview the morph. ESC exits.\n";
}


void Application::refreshCanvas() {
    canvasWidth_ = std::max(imageA_.width(), imageB_.width());
    canvasHeight_ = std::max(imageA_.height(), imageB_.height());
    imageAOffset_ = glm::vec2((canvasWidth_ - imageA_.width()) * 0.5f,
                              (canvasHeight_ - imageA_.height()) * 0.5f);
    imageBOffset_ = glm::vec2((canvasWidth_ - imageB_.width()) * 0.5f,
                              (canvasHeight_ - imageB_.height()) * 0.5f);
    morphFramebuffer_.initialize(canvasWidth_, canvasHeight_);
}

void Application::replaceImage(bool imageA, const std::string& path) {
    // Load into a temporary first: invalid paths leave the current image intact.
    Texture candidate;
    candidate.loadFromFile(path);
    if (imageA) { imageA_ = std::move(candidate); imageAPath_ = path; }
    else { imageB_ = std::move(candidate); imageBPath_ = path; }
    featureLinePairs_.clear(); // Old coordinates are not trustworthy for a replacement image.
    refreshCanvas();
    playbackActive_ = false;
    morphTime_ = 0.5f;
    editorStatus_ = std::string(imageA ? "Image A replaced" : "Image B replaced") +
                    "; feature pairs cleared — re-import or redraw them";
}

void Application::swapImages() {
    std::swap(imageA_, imageB_);
    std::swap(imageAPath_, imageBPath_);
    FeatureLineSet reversed;
    for (const auto& pair : featureLinePairs_.lines())
        reversed.add(FeatureLinePair{pair.destination, pair.source});
    featureLinePairs_ = std::move(reversed);
    refreshCanvas();
    playbackActive_ = false;
    morphTime_ = 1.0f - morphTime_;
    editorStatus_ = "Images swapped; feature correspondences preserved";
}

void Application::importFeatureLines(const std::string& path) {
    // Parse fully before touching current editor state; a bad file leaves the
    // user's manually edited correspondences intact.
    const auto imported = FeatureLineJsonImporter::load(path);
    if (imported.size() > static_cast<std::size_t>(FeatureMorphRenderer::MaxLines)) {
        throw std::runtime_error("Imported " + std::to_string(imported.size()) +
            " pairs, but the current shader supports at most " +
            std::to_string(FeatureMorphRenderer::MaxLines) + ". Reduce lines-per-region.");
    }
    featureLinePairs_.clear();
    for (const auto& pair : imported) featureLinePairs_.add(pair);
    editorStatus_ = "Imported " + std::to_string(imported.size()) + " facial pairs";
    playbackActive_ = false;
    morphTime_ = 0.5f;
}

void Application::processInput(float /*deltaTime*/) {
    GLFWwindow* native = window_->nativeHandle();
    if (glfwGetKey(native, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        window_->requestClose();
    }

    morphTime_ = std::clamp(morphTime_, 0.0f, 1.0f);
}

void Application::render(bool swapBuffers, bool renderEditor) {
    std::vector<FeatureLinePair> canvasPairs = featureLinePairs_.lines();
    for (auto& pair : canvasPairs) {
        pair.source.p += imageAOffset_; pair.source.q += imageAOffset_;
        pair.destination.p += imageBOffset_; pair.destination.q += imageBOffset_;
    }
    const std::vector<FeatureLine> intermediate = LineInterpolator::interpolateAll(
        canvasPairs, morphTime_
    );

    if (renderEditor) {
        // Render the morph at native image resolution into a texture. ImGui then
        // places that texture beside the two source images.
        morphFramebuffer_.bind();
        glViewport(0, 0, morphFramebuffer_.width(), morphFramebuffer_.height());
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        morphRenderer_.render(imageA_, imageB_, featureLinePairs_.lines(), intermediate,
                              morphTime_, quad_, 0.001f, 2.0f, 0.5f,
                              canvasWidth_, canvasHeight_, imageAOffset_, imageBOffset_);
        Framebuffer::unbind();

        int fw=0, fh=0;
        glfwGetFramebufferSize(window_->nativeHandle(), &fw, &fh);
        glViewport(0, 0, fw, fh);
        glClearColor(0.055f, 0.06f, 0.075f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        editorUI_.render();
    } else {
        // Export path: render directly to the window backbuffer so the existing
        // PNG readback workflow remains unchanged.
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        int fw=0, fh=0;
        glfwGetFramebufferSize(window_->nativeHandle(), &fw, &fh);
        glViewport(0, 0, fw, fh);
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        const float imageAspect=static_cast<float>(canvasWidth_)/canvasHeight_;
        const float windowAspect=fh>0?static_cast<float>(fw)/fh:imageAspect;
        int vw=fw,vh=fh;
        if(fw>0&&fh>0) { if(windowAspect>imageAspect) vw=static_cast<int>(fh*imageAspect); else vh=static_cast<int>(fw/imageAspect); }
        glViewport((fw-vw)/2,(fh-vh)/2,vw,vh);
        morphRenderer_.render(imageA_, imageB_, featureLinePairs_.lines(), intermediate,
                              morphTime_, quad_, 0.001f, 2.0f, 0.5f,
                              canvasWidth_, canvasHeight_, imageAOffset_, imageBOffset_);
        if(showFeatureLines_) featureLineRenderer_.draw(intermediate,canvasWidth_,canvasHeight_,glm::vec3(0.15f,0.95f,0.55f));
    }
    if (swapBuffers) window_->swapBuffers();
}

void Application::exportSequence(const std::string& outputDirectory, int frameCount) {
    if (frameCount < 2) throw std::invalid_argument("Frame count must be at least 2.");
    std::filesystem::create_directories(outputDirectory);
    // Remove frames from an earlier, longer export so FFmpeg cannot append
    // stale images to the newly generated sequence.
    for (const auto& entry : std::filesystem::directory_iterator(outputDirectory)) {
        if (!entry.is_regular_file()) continue;
        const std::string name = entry.path().filename().string();
        if (name.rfind("frame_", 0) == 0 && entry.path().extension() == ".png") {
            std::filesystem::remove(entry.path());
        }
    }

    const float previousTime = morphTime_;
    const bool previousOverlay = showFeatureLines_;
    const bool previousPlayback = playbackActive_;
    playbackActive_ = false;
    std::vector<unsigned char> pixels(
        static_cast<std::size_t>(morphFramebuffer_.width()) * morphFramebuffer_.height() * 4
    );
    std::vector<unsigned char> flipped(pixels.size());
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    const std::size_t rowBytes = static_cast<std::size_t>(morphFramebuffer_.width()) * 4;
    std::vector<FeatureLinePair> canvasPairs = featureLinePairs_.lines();
    for (auto& pair : canvasPairs) {
        pair.source.p += imageAOffset_; pair.source.q += imageAOffset_;
        pair.destination.p += imageBOffset_; pair.destination.q += imageBOffset_;
    }

    std::cout << "Exporting " << frameCount << " native-resolution frames ("
              << morphFramebuffer_.width() << "x" << morphFramebuffer_.height()
              << ") to " << outputDirectory << '\n';

    try {
        for (int i = 0; i < frameCount; ++i) {
            morphTime_ = static_cast<float>(i) / static_cast<float>(frameCount - 1);
            const std::vector<FeatureLine> intermediate = LineInterpolator::interpolateAll(
                canvasPairs, morphTime_
            );

            // Render directly into the same native-resolution FBO used by the
            // live preview. This avoids window-size scaling and letterbox bars.
            morphFramebuffer_.bind();
            glViewport(0, 0, morphFramebuffer_.width(), morphFramebuffer_.height());
            glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            morphRenderer_.render(imageA_, imageB_, featureLinePairs_.lines(), intermediate,
                                  morphTime_, quad_, 0.001f, 2.0f, 0.5f,
                                  canvasWidth_, canvasHeight_, imageAOffset_, imageBOffset_);
            if (exportFeatureOverlay_) {
                featureLineRenderer_.draw(intermediate, canvasWidth_, canvasHeight_,
                                          glm::vec3(0.15f, 0.95f, 0.55f));
            }

            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, morphFramebuffer_.width(), morphFramebuffer_.height(),
                         GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            Framebuffer::unbind();

            for (int y = 0; y < morphFramebuffer_.height(); ++y) {
                std::copy_n(
                    pixels.data() + static_cast<std::size_t>(morphFramebuffer_.height() - 1 - y) * rowBytes,
                    rowBytes,
                    flipped.data() + static_cast<std::size_t>(y) * rowBytes
                );
            }

            std::ostringstream filename;
            filename << outputDirectory << "/frame_" << std::setw(4)
                     << std::setfill('0') << i << ".png";
            if (stbi_write_png(filename.str().c_str(), morphFramebuffer_.width(),
                               morphFramebuffer_.height(), 4, flipped.data(),
                               morphFramebuffer_.width() * 4) == 0) {
                throw std::runtime_error("Failed to write PNG: " + filename.str());
            }
            std::cout << "\rSaved " << (i + 1) << "/" << frameCount << std::flush;
        }
        std::cout << "\nFrame export complete. Correspondence pairs used: "
                  << featureLinePairs_.size() << ".\n";
    } catch (...) {
        Framebuffer::unbind();
        morphTime_ = previousTime;
        showFeatureLines_ = previousOverlay;
        playbackActive_ = previousPlayback;
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        throw;
    }

    morphTime_ = previousTime;
    showFeatureLines_ = previousOverlay;
    playbackActive_ = previousPlayback;
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
}

void Application::exportMedia(const std::string& outputDirectory, int frameCount, int fps,
                              const std::string& format) {
    if (fps < 1 || fps > 60) throw std::invalid_argument("FPS must be between 1 and 60.");
    if (format != "gif" && format != "mp4") throw std::invalid_argument("Format must be gif or mp4.");
    exportSequence(outputDirectory, frameCount);
    const std::filesystem::path outputPath = std::filesystem::absolute(outputDirectory).parent_path() /
        ("morph." + format);
    std::string command = "ffmpeg -y -hide_banner -loglevel error -framerate " + std::to_string(fps) +
        " -i " + shellQuote(outputDirectory + "/frame_%04d.png");
    if (format == "mp4") {
        command += " -c:v libx264 -pix_fmt yuv420p -movflags +faststart ";
    } else {
        command += " -vf " + shellQuote("fps=" + std::to_string(fps) + ",scale=iw:ih:flags=lanczos") + " ";
    }
    if (format == "gif") command += " -loop 0 ";
    command += shellQuote(outputPath.string());
    const int result = std::system(command.c_str());
    if (result != 0) throw std::runtime_error("FFmpeg failed. Check that ffmpeg is installed and available on PATH.");
    editorStatus_ = "Exported " + outputPath.string();
}

void Application::initializeFaceLines() {
    const std::string density = faceDensityIndex_ == 0 ? "sparse" : (faceDensityIndex_ == 2 ? "dense" : "medium");
    const std::string script = "scripts/initialize_face_lines.sh";
    if (!std::filesystem::exists(script)) throw std::runtime_error("Missing scripts/initialize_face_lines.sh");
    const std::string command = "bash " + shellQuote(script) + " " + shellQuote(imageAPath_) + " " +
        shellQuote(imageBPath_) + " " + shellQuote("outputs") + " " + shellQuote(faceRegions_) + " " + shellQuote(density);
    editorStatus_ = "Initializing facial features...";
    const int result = std::system(command.c_str());
    if (result != 0) throw std::runtime_error("Face initialization failed. Check FACE_PYTHON, MediaPipe dependencies, and models/face_landmarker.task.");
    importFeatureLines("outputs/feature_line_pairs.json");
    editorStatus_ = "Face initialization complete — " + std::to_string(featureLinePairs_.size()) + " pairs imported";
}

void Application::run() {
    double previousTime = glfwGetTime();
    while (!window_->shouldClose()) {
        const double currentTime = glfwGetTime();
        const float deltaTime = static_cast<float>(currentTime - previousTime);
        previousTime = currentTime;
        processInput(deltaTime);
        if (playbackActive_) {
            morphTime_ += deltaTime * playbackSpeed_;
            if (morphTime_ >= 1.0f) { morphTime_ = 1.0f; playbackActive_ = false; }
        }
        editorUI_.beginFrame();
        editorUI_.draw(imageA_, imageB_, morphFramebuffer_.colorTexture(), morphTime_,
                       showFeatureLines_, exportRequested_, playbackActive_, playbackSpeed_,
                       exportFrameCount_, exportFeatureOverlay_, featureLinePairs_,
                       importJsonPath_, importRequested_, exportJsonPath_, exportLinesRequested_, editorStatus_, imageAPath_, imageBPath_,
                       loadARequested_, loadBRequested_, swapRequested_,
                       initializeFacesRequested_, exportMediaRequested_, exportFps_, exportFormat_, faceDensityIndex_,
                       canvasWidth_, canvasHeight_, imageAOffset_, imageBOffset_);
        if (importRequested_) {
            importRequested_ = false;
            try { importFeatureLines(importJsonPath_); }
            catch (const std::exception& e) {
                editorStatus_ = std::string("Import failed: ") + e.what();
                std::cerr << editorStatus_ << '\n';
            }
        }
        if (exportLinesRequested_) {
            exportLinesRequested_ = false;
            try {
                const std::filesystem::path outputPath(exportJsonPath_);
                if (!outputPath.parent_path().empty())
                    std::filesystem::create_directories(outputPath.parent_path());
                FeatureLineJsonExporter::save(exportJsonPath_, featureLinePairs_,
                    imageA_.width(), imageA_.height(), imageB_.width(), imageB_.height(),
                    imageAPath_, imageBPath_);
                editorStatus_ = "Exported " + std::to_string(featureLinePairs_.size()) +
                                " feature-line pairs to " + exportJsonPath_;
            } catch (const std::exception& e) {
                editorStatus_ = std::string("Feature-line export failed: ") + e.what();
                std::cerr << editorStatus_ << '\\n';
            }
        }
        if (loadARequested_) {
            loadARequested_ = false;
            try { replaceImage(true, imageAPath_); }
            catch (const std::exception& e) { editorStatus_ = std::string("Load A failed: ") + e.what(); }
        }
        if (loadBRequested_) {
            loadBRequested_ = false;
            try { replaceImage(false, imageBPath_); }
            catch (const std::exception& e) { editorStatus_ = std::string("Load B failed: ") + e.what(); }
        }
        if (swapRequested_) { swapRequested_ = false; swapImages(); }
        if (initializeFacesRequested_) {
            initializeFacesRequested_ = false;
            try { initializeFaceLines(); }
            catch (const std::exception& e) { editorStatus_ = std::string("Face initialization failed: ") + e.what(); std::cerr << editorStatus_ << '\n'; }
        }
        render();
        if (exportRequested_) {
            exportRequested_ = false;
            try { exportSequence("exports/morph_frames", exportFrameCount_); editorStatus_ = "PNG sequence exported"; }
            catch (const std::exception& e) { editorStatus_ = std::string("PNG export failed: ") + e.what(); std::cerr << editorStatus_ << '\n'; }
        }
        if (exportMediaRequested_) {
            exportMediaRequested_ = false;
            try { exportMedia("exports/morph_frames", exportFrameCount_, exportFps_, exportFormat_); }
            catch (const std::exception& e) { editorStatus_ = std::string("Media export failed: ") + e.what(); std::cerr << editorStatus_ << '\n'; }
        }
        window_->pollEvents();
    }
}

} // namespace morph
