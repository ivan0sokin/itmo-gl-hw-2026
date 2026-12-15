#include "window.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("cannot open asset: " + path.string());
    }

    const std::string contents{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};

    if (file.bad()) {
        throw std::runtime_error("cannot read asset: " + path.string());
    }

    return contents;
}

GLuint compileShader(GLenum type, const std::filesystem::path& path) {
    const auto source = readFile(path);
    const auto* sourceData = source.c_str();
    const GLuint shader = glCreateShader(type);
    if (shader == 0) {
        throw std::runtime_error("cannot create shader: " + path.string());
    }
    glShaderSource(shader, 1, &sourceData, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("shader compilation failed (" + path.string() + "): " + log);
    }
    return shader;
}

GLuint createProgram(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath) {
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexPath);
    GLuint fragmentShader = 0;
    GLuint program = 0;
    try {
        fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentPath);
        program = glCreateProgram();
        if (program == 0) {
            throw std::runtime_error("cannot create shader program");
        }
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);

        GLint linked = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            GLint length = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<std::size_t>(length), '\0');
            glGetProgramInfoLog(program, length, nullptr, log.data());
            throw std::runtime_error("shader program linking failed: " + log);
        }
    } catch (...) {
        glDeleteProgram(program);
        glDeleteShader(fragmentShader);
        glDeleteShader(vertexShader);
        throw;
    }

    glDetachShader(program, vertexShader);
    glDetachShader(program, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

}

Window::~Window() {
    glDeleteProgram(program_);
}

void Window::onInit() {
    constexpr const char* VERTEX_SHADER_PATH = "shaders/template.vs";
    constexpr const char* FRAGMENT_SHADER_PATH = "shaders/template.fs";
    constexpr const char* MODEL_PATH = "models/portal_gun.glb";

    program_ = createProgram(assetPath(VERTEX_SHADER_PATH), assetPath(FRAGMENT_SHADER_PATH));
    glUseProgram(program_);

    modelUniform_ = glGetUniformLocation(program_, "model");
    viewUniform_ = glGetUniformLocation(program_, "view");
    projectionUniform_ = glGetUniformLocation(program_, "projection");
    lightPosUniform_ = glGetUniformLocation(program_, "light_pos");
    glUniform3f(glGetUniformLocation(program_, "view_pos"), 0.0f, 0.0f, 0.0f);
    glUniform3f(glGetUniformLocation(program_, "light_color"), 1.0f, 1.0f, 0.8f);

    glUseProgram(0);

    gltfmodel_ = std::make_unique<GltfModel>();
    GltfLoader loader;
    int result = loader.loadModel(*gltfmodel_, assetPath(MODEL_PATH).u8string().c_str());
    if (result != 0) {
        throw std::runtime_error("cannot load model: " + assetPath(MODEL_PATH).string());
    }

    gltfmodel_->translateToCoordinates(0.0, 0.0, 0.0);
    gltfmodel_->fitToBoundingBox(1.0, 1.0, 1.0);
    gltfmodel_->onInit(program_);

    timer_ = std::chrono::steady_clock::now();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

void Window::onRender() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    model_ = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -1.5f));
    model_ = glm::rotate(model_, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    view_ = glm::mat4(1.0f);

    glUseProgram(program_);
    glUniformMatrix4fv(modelUniform_, 1, GL_FALSE, glm::value_ptr(model_));
    glUniformMatrix4fv(viewUniform_, 1, GL_FALSE, glm::value_ptr(view_));
    glUniformMatrix4fv(projectionUniform_, 1, GL_FALSE, glm::value_ptr(projection_));

    const auto now = std::chrono::steady_clock::now();
    const float time = std::chrono::duration<float>(now - timer_).count();
    glUniform3f(lightPosUniform_, std::sin(2.0f * time), -0.5f, 0.0f);

    glUseProgram(0);
    gltfmodel_->onRender(program_);
}

void Window::onResize(std::size_t width, std::size_t height) {
    width = std::max(width, std::size_t{1});
    height = std::max(height, std::size_t{1});
    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));

    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    projection_ = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);
}

void Window::onGui() {
    ImGui::GetForegroundDrawList()->AddText(
        ImVec2(0, 0),
        IM_COL32_WHITE,
        ("FPS: " + std::to_string(std::round(fps()))).c_str()
    );
}
