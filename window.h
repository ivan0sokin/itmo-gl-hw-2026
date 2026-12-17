#pragma once

#include "camera.h"
#include "gltfloader/gltfloader.h"
#include "openglwidget.h"
#include "ssao.h"

#include <glad/glad.h>
#include <glm/mat4x4.hpp>

#include <cstddef>
#include <memory>

class Window : public OpenGLWidget {
public:
    Window() : OpenGLWidget(1280, 720, "Morphing / SSAO") {}
    ~Window() override;

    void onInit() override;
    void onRender() override;
    void onResize(std::size_t width, std::size_t height) override;
    void onGui() override;

private:
    void processInput();

    Camera camera_;
    bool showSsao_ = false;
    Ssao ssao_;

    float morph_ = 0.75f;
    float ambient_ = 0.1f;
    float specular_ = 0.5f;
    float shininess_ = 64.0f;

    glm::vec3 lightDirection_{-1.0f, -0.25f, 0.5f};
    glm::vec3 lightColor_{1.0f, 0.75f, 0.5f};
    float lightIntensity_ = 1.0f;

    glm::vec3 spotPosition_{-0.5f, 0.0f, -0.5f};
    glm::vec3 spotTarget_{0.0f};
    glm::vec3 spotColor_{0.25f, 0.5f, 1.0f};
    float spotIntensity_ = 1.0f;
    float innerAngle_ = 12.5f;
    float outerAngle_ = 15.0f;

    GLint viewUniform_ = -1;
    GLint projectionUniform_ = -1;
    GLint viewPosUniform_ = -1;
    GLint morphUniform_ = -1;
    GLint ambientUniform_ = -1;
    GLint specularUniform_ = -1;
    GLint shininessUniform_ = -1;
    GLint lightDirectionUniform_ = -1;
    GLint lightColorUniform_ = -1;
    GLint spotPositionUniform_ = -1;
    GLint spotDirectionUniform_ = -1;
    GLint spotColorUniform_ = -1;
    GLint spotCutoffUniform_ = -1;

    glm::mat4 projection_{1.0f};

    std::unique_ptr<GltfModel> gltfmodel_;
    GLuint program_ = 0;
};
