#pragma once

#include "camera.h"
#include "gltfloader/gltfmodel.h"

#include <filesystem>
#include <vector>

class Ssao {
public:
    ~Ssao();
    bool ready() const { return shaderProgram != 0; }
    void init(GLuint program, const std::filesystem::path& path);
    void resize(int width, int height);
    void render();
    void controls();

    const Camera START_CAMERA{{8.0f, 1.5f, -0.3f}, {-5.0f, 2.5f, -0.3f}, 2.5f};
    Camera camera = START_CAMERA;

private:
    static constexpr int MAX_SAMPLES = 64;
    bool enabled_ = true;
    bool debug_ = false;
    int samples_ = MAX_SAMPLES;
    int filterRadius_ = 2;
    float depthThreshold_ = 0.1f;
    int width_ = 0, height_ = 0;
    GLuint shaderProgram = 0;
    GLuint fullscreenVertexArrayObject = 0;
    GLuint sceneFramebufferObject = 0;
    GLuint ambientOcclusionFramebufferObject = 0;
    GLuint sceneColorTexture = 0;
    GLuint sceneDepthTexture = 0;
    GLuint ambientOcclusionTexture = 0;
    GltfModel scene_;
    std::vector<GLuint> materialTextures;
};
