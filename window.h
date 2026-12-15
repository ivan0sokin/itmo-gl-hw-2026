#pragma once

#include "gltfloader/gltfloader.h"
#include "openglwidget.h"

#include <glad/glad.h>
#include <glm/mat4x4.hpp>

#include <chrono>
#include <cstddef>
#include <memory>

class Window : public OpenGLWidget {
public:
    Window() = default;
    ~Window() override;

    void onInit() override;
    void onRender() override;
    void onResize(std::size_t width, std::size_t height) override;
    void onGui() override;

private:
    std::chrono::steady_clock::time_point timer_;
    GLint modelUniform_ = -1;
    GLint viewUniform_ = -1;
    GLint projectionUniform_ = -1;
    GLint lightPosUniform_ = -1;

    glm::mat4 model_{1.0f};
    glm::mat4 view_{1.0f};
    glm::mat4 projection_{1.0f};

    std::unique_ptr<GltfModel> gltfmodel_;
    GLuint program_ = 0;
};
