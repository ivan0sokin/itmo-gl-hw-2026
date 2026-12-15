#include "openglwidget.h"

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <stdexcept>
#include <string>

namespace {

std::runtime_error glfwError(const char* operation) {
    const char* message = nullptr;
    glfwGetError(&message);
    return std::runtime_error(std::string(operation) + ": " + (message ? message : "unknown GLFW error"));
}

}

OpenGLWidget::OpenGLWidget(int width, int height, const char* title) {
    constexpr int OPENGL_MAJOR_VERSION = 3;
    constexpr int OPENGL_MINOR_VERSION = 3;
    constexpr int OPENGL_DOUBLEBUFFER = 1;
    constexpr int OPENGL_DEPTH_SIZE_BITS = 24;
    constexpr int OPENGL_DEPTH_STENCIL_SIZE_BITS = 8;

    if (!glfwInit()) {
        throw glfwError("glfwInit");
    }

    try {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, OPENGL_MAJOR_VERSION);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, OPENGL_MINOR_VERSION);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
        glfwWindowHint(GLFW_DOUBLEBUFFER, OPENGL_DOUBLEBUFFER);
        glfwWindowHint(GLFW_DEPTH_BITS, OPENGL_DEPTH_SIZE_BITS);
        glfwWindowHint(GLFW_STENCIL_BITS, OPENGL_DEPTH_STENCIL_SIZE_BITS);
        glfwWindowHint(GLFW_SAMPLES, 16);
        glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

        window_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (!window_) {
            throw glfwError("glfwCreateWindow");
        }

        glfwMakeContextCurrent(window_);
        if (!gladLoadGLLoader([](const char* name) -> void* {
                return reinterpret_cast<void*>(glfwGetProcAddress(name));
            }) || !GLAD_GL_VERSION_3_3) {
            throw std::runtime_error("cannot load OpenGL " + std::to_string(OPENGL_MAJOR_VERSION) + "." + std::to_string(OPENGL_MINOR_VERSION));
        }

        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.IniFilename = nullptr;
        ImGui::StyleColorsDark();
        if (!ImGui_ImplGlfw_InitForOpenGL(window_, true)) {
            throw std::runtime_error("cannot initialize the ImGui GLFW backend");
        }
        const float contentScale = ImGui_ImplGlfw_GetContentScaleForWindow(window_);
        ImGuiStyle& style = ImGui::GetStyle();
        style.ScaleAllSizes(contentScale);
        style.FontScaleDpi = contentScale;
        if (!ImGui_ImplOpenGL3_Init("#version 330 core")) {
            throw std::runtime_error("cannot initialize the ImGui OpenGL backend");
        }
    } catch (...) {
        cleanup();
        throw;
    }
}

OpenGLWidget::~OpenGLWidget() {
    cleanup();
}

int OpenGLWidget::run(const std::filesystem::path& executablePath) {
    assetDirectory_ = executablePath.parent_path();
    initializeGL();

    int previousWidth = -1;
    int previousHeight = -1;
    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window_, &width, &height);
        if (width != previousWidth || height != previousHeight) {
            resizeGL(width, height);
            previousWidth = width;
            previousHeight = height;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        onGui();
        ImGui::Render();
        paintGL();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window_);
    }
    return 0;
}

void OpenGLWidget::initializeGL() {
    onInit();
    fpsTimer_ = std::chrono::steady_clock::now();
}

void OpenGLWidget::resizeGL(int width, int height) {
    onResize(static_cast<std::size_t>(width), static_cast<std::size_t>(height));
}

void OpenGLWidget::paintGL() {
    onRender();
    ++frameCount_;

    const auto now = std::chrono::steady_clock::now();
    const double elapsedSeconds = std::chrono::duration<double>(now - fpsTimer_).count();
    if (elapsedSeconds >= 1.0) {
        fps_ = static_cast<double>(frameCount_) / elapsedSeconds;
        fpsTimer_ = now;
        frameCount_ = 0;
    }
}

std::filesystem::path OpenGLWidget::assetPath(const std::filesystem::path& relativePath) const {
    return assetDirectory_ / relativePath;
}

void OpenGLWidget::cleanup() noexcept {
    if (ImGui::GetCurrentContext()) {
        const ImGuiIO& io = ImGui::GetIO();
        if (io.BackendRendererUserData) {
            ImGui_ImplOpenGL3_Shutdown();
        }
        if (io.BackendPlatformUserData) {
            ImGui_ImplGlfw_Shutdown();
        }
        ImGui::DestroyContext();
    }
    if (window_) {
        glfwDestroyWindow(window_);
    }
    glfwTerminate();
}
