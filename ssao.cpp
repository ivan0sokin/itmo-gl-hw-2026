#include "ssao.h"

#include "gltfloader/gltfloader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <random>
#include <stdexcept>

Ssao::~Ssao() {
    glDeleteTextures(static_cast<GLsizei>(materialTextures.size()), materialTextures.data());
    glDeleteTextures(1, &sceneColorTexture);
    glDeleteTextures(1, &sceneDepthTexture);
    glDeleteTextures(1, &ambientOcclusionTexture);
    glDeleteFramebuffers(1, &sceneFramebufferObject);
    glDeleteFramebuffers(1, &ambientOcclusionFramebufferObject);
    glDeleteVertexArrays(1, &fullscreenVertexArrayObject);
    glDeleteProgram(shaderProgram);
}

void Ssao::init(GLuint program, const std::filesystem::path& path) {
    shaderProgram = program;
    GltfLoader loader;
    if (loader.loadModel(scene_, path.u8string().c_str()) != 0) {
        throw std::runtime_error("cannot load model: " + path.string());
    }
    scene_.onInit(shaderProgram);

    const auto& model = loader.model();
    materialTextures.resize(model.materials.size());
    glGenTextures(static_cast<GLsizei>(materialTextures.size()), materialTextures.data());
    for (size_t i = 0; i < materialTextures.size(); ++i) {
        const auto index = model.materials[i].pbrMetallicRoughness.baseColorTexture.index;
        const auto& image = model.images.at(model.textures.at(index).source);
        glBindTexture(GL_TEXTURE_2D, materialTextures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, image.width, image.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.image.data());
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    std::mt19937 rng;
    std::uniform_real_distribution<float> random(-1.0f, 1.0f);
    glm::vec3 kernel[MAX_SAMPLES];
    for (int i = 0; i < MAX_SAMPLES; ++i) {
        const float t = float(i) / MAX_SAMPLES;
        kernel[i] = glm::vec3{random(rng), random(rng), random(rng)} * glm::mix(0.1f, 1.0f, t * t);
    }
    glUseProgram(shaderProgram);
    glUniform3fv(glGetUniformLocation(shaderProgram, "kernel"), MAX_SAMPLES, glm::value_ptr(kernel[0]));
    glUseProgram(0);

    glGenVertexArrays(1, &fullscreenVertexArrayObject);
    glGenFramebuffers(1, &sceneFramebufferObject);
    glGenFramebuffers(1, &ambientOcclusionFramebufferObject);
    glGenTextures(1, &sceneColorTexture);
    glGenTextures(1, &sceneDepthTexture);
    glGenTextures(1, &ambientOcclusionTexture);
    resize(width_, height_);
}

void Ssao::resize(int width, int height) {
    width_ = width;
    height_ = height;
    if (!ready()) {
        return;
    }

    auto attach = [&](GLuint texture, GLenum format, GLenum channels) {
        const auto target = channels == GL_DEPTH_COMPONENT ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0;
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, channels, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, target, GL_TEXTURE_2D, texture, 0);
    };
    auto checkFramebuffer = [] {
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            throw std::runtime_error("incomplete SSAO framebuffer");
        }
    };
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebufferObject);
    attach(sceneColorTexture, GL_RGBA8, GL_RGBA);
    attach(sceneDepthTexture, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT);
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER, ambientOcclusionFramebufferObject);
    attach(ambientOcclusionTexture, GL_R32F, GL_RED);
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const auto projection = glm::perspective(glm::radians(60.0f), float(width) / height, 0.1f, 100.0f);
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUseProgram(0);
}

void Ssao::render() {
    const GLint pass = glGetUniformLocation(shaderProgram, "pass");
    const GLint depthMap = glGetUniformLocation(shaderProgram, "depth_map");
    const GLint ambientOcclusionMap = glGetUniformLocation(shaderProgram, "ao_map");
    glUseProgram(shaderProgram);
    glUniform1i(depthMap, 0);
    glUniform1i(ambientOcclusionMap, 0);
    glUniform1i(pass, 0);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(camera.viewMatrix()));
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebufferObject);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    scene_.onRender(shaderProgram, materialTextures);
    glEnable(GL_CULL_FACE);

    glUseProgram(shaderProgram);
    glBindVertexArray(fullscreenVertexArrayObject);
    glDisable(GL_DEPTH_TEST);
    glBindTexture(GL_TEXTURE_2D, sceneColorTexture);
    glUniform1i(depthMap, 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sceneDepthTexture);
    if (enabled_ || debug_) {
        glBindFramebuffer(GL_FRAMEBUFFER, ambientOcclusionFramebufferObject);
        glUniform1i(pass, 1);
        glUniform1i(glGetUniformLocation(shaderProgram, "sample_count"), samples_);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glUniform1i(ambientOcclusionMap, 2);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, ambientOcclusionTexture);
    glUniform1i(pass, 2);
    glUniform1i(glGetUniformLocation(shaderProgram, "enabled"), enabled_);
    glUniform1i(glGetUniformLocation(shaderProgram, "debug_ao"), debug_);
    glUniform1i(glGetUniformLocation(shaderProgram, "filter_radius"), filterRadius_);
    glUniform1f(glGetUniformLocation(shaderProgram, "depth_threshold"), depthThreshold_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glUseProgram(0);

    glFinish();
}

void Ssao::controls() {
    constexpr auto SLIDER_FLAGS = ImGuiSliderFlags_AlwaysClamp;
    ImGui::Checkbox("enabled", &enabled_);
    ImGui::SameLine();
    ImGui::Checkbox("AO buffer", &debug_);
    ImGui::SliderInt("samples", &samples_, 1, MAX_SAMPLES, "%d", SLIDER_FLAGS);
    ImGui::SliderInt("filter radius", &filterRadius_, 0, 4, "%d", SLIDER_FLAGS);
    ImGui::SliderFloat("depth threshold", &depthThreshold_, 0.01f, 1.0f, "%.2f", SLIDER_FLAGS);
}
