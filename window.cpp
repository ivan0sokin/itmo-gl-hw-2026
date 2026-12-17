#include "window.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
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
    constexpr const char* MODEL_PATH = "models/cube.glb";

    program_ = createProgram(assetPath(VERTEX_SHADER_PATH), assetPath(FRAGMENT_SHADER_PATH));
    glUseProgram(program_);

    viewUniform_ = glGetUniformLocation(program_, "view");
    projectionUniform_ = glGetUniformLocation(program_, "projection");
    viewPosUniform_ = glGetUniformLocation(program_, "view_pos");
    morphUniform_ = glGetUniformLocation(program_, "morph");
    ambientUniform_ = glGetUniformLocation(program_, "ambient");
    specularUniform_ = glGetUniformLocation(program_, "specular");
    shininessUniform_ = glGetUniformLocation(program_, "shininess");
    lightDirectionUniform_ = glGetUniformLocation(program_, "light_direction");
    lightColorUniform_ = glGetUniformLocation(program_, "light_color");
    spotPositionUniform_ = glGetUniformLocation(program_, "spot_position");
    spotDirectionUniform_ = glGetUniformLocation(program_, "spot_direction");
    spotColorUniform_ = glGetUniformLocation(program_, "spot_color");
    spotCutoffUniform_ = glGetUniformLocation(program_, "spot_cutoff");

    auto model = glm::scale(glm::mat4(1.0f), glm::vec3(0.2f));
    model = glm::rotate(model, glm::radians(-20.0f), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0, 1, 0));
    glUniformMatrix4fv(glGetUniformLocation(program_, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUseProgram(0);

    gltfmodel_ = std::make_unique<GltfModel>();
    GltfLoader loader;
    int result = loader.loadModel(*gltfmodel_, assetPath(MODEL_PATH).u8string().c_str());
    if (result != 0) {
        throw std::runtime_error("cannot load model: " + assetPath(MODEL_PATH).string());
    }

    gltfmodel_->onInit(program_);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
}

void Window::onRender() {
    if (showSsao_) {
        if (!ssao_.ready()) {
            ssao_.init(
                createProgram(assetPath("shaders/ssao.vs"),
                assetPath("shaders/ssao.fs")),
                assetPath("models/sponza.glb")
            );
        }
        ssao_.render();
        return;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(program_);
    glUniformMatrix4fv(viewUniform_, 1, GL_FALSE, glm::value_ptr(camera_.viewMatrix()));
    glUniformMatrix4fv(projectionUniform_, 1, GL_FALSE, glm::value_ptr(projection_));
    glUniform3fv(viewPosUniform_, 1, glm::value_ptr(camera_.position()));
    glUniform1f(morphUniform_, morph_);
    glUniform1f(ambientUniform_, ambient_);
    glUniform1f(specularUniform_, specular_);
    glUniform1f(shininessUniform_, shininess_);

    glUniform3fv(lightDirectionUniform_, 1, glm::value_ptr(lightDirection_));
    glUniform3fv(lightColorUniform_, 1, glm::value_ptr(lightColor_ * lightIntensity_));
    glUniform3fv(spotPositionUniform_, 1, glm::value_ptr(spotPosition_));
    glUniform3fv(spotDirectionUniform_, 1, glm::value_ptr(spotTarget_ - spotPosition_));
    glUniform3fv(spotColorUniform_, 1, glm::value_ptr(spotColor_ * spotIntensity_));
    glUniform2f(spotCutoffUniform_, std::cos(glm::radians(innerAngle_)), std::cos(glm::radians(outerAngle_)));

    gltfmodel_->onRender(program_);
}

void Window::onResize(std::size_t width, std::size_t height) {
    width = std::max(width, std::size_t{1});
    height = std::max(height, std::size_t{1});
    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    ssao_.resize(static_cast<int>(width), static_cast<int>(height));

    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    projection_ = glm::perspective(glm::radians(45.0f), aspect, 0.01f, 100.0f);
}

void Window::processInput() {
    auto& camera = showSsao_ ? ssao_.camera : camera_;
    const auto& io = ImGui::GetIO();
    auto* window = glfwGetCurrentContext();
    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Right) && glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
            camera.rotate(io.MouseDelta.x, io.MouseDelta.y);
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
    } else if (!io.WantCaptureMouse && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }

    if (!io.WantCaptureKeyboard) {
        auto adjustMove = [](ImGuiKey positive, ImGuiKey negative) -> float {
            return ImGui::IsKeyDown(positive) - ImGui::IsKeyDown(negative);
        };
        camera.move(
            {
                adjustMove(ImGuiKey_D, ImGuiKey_A),
                adjustMove(ImGuiKey_Space, ImGuiKey_LeftShift),
                adjustMove(ImGuiKey_W, ImGuiKey_S)
            },
            io.DeltaTime
        );
        if (ImGui::IsKeyPressed(ImGuiKey_R)) {
            camera = showSsao_ ? ssao_.START_CAMERA : Camera{};
        }
    }
}

void Window::onGui() {
    processInput();

    constexpr auto SLIDER_FLAGS = ImGuiSliderFlags_AlwaysClamp;
    const float fontSize = ImGui::GetFontSize();
    constexpr auto WINDOW_FLAGS = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav;
    ImGui::SetNextWindowPos({16, 16}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Scene", nullptr, WINDOW_FLAGS)) {
        if (ImGui::RadioButton("Morphing", !showSsao_)) {
            showSsao_ = false;
        }
        // ImGui::SameLine();
        if (ImGui::RadioButton("SSAO", showSsao_)) {
            showSsao_ = true;
        }
    }
    ImGui::End();

    ImGui::SetNextWindowPos({16, 16 + 7 * fontSize}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(showSsao_ ? "SSAO" : "Morphing", nullptr, WINDOW_FLAGS)) {
        ImGui::PushItemWidth(14 * fontSize);
        if (showSsao_) {
            ssao_.controls();
        } else {
            ImGui::SliderFloat("morph", &morph_, 0.0f, 1.0f, "%.2f", SLIDER_FLAGS);

            ImGui::SeparatorText("blinn-phong params");
            ImGui::SliderFloat("ambient", &ambient_, 0.0f, 1.0f, "%.3f", SLIDER_FLAGS);
            ImGui::SliderFloat("specular", &specular_, 0.0f, 1.0f, "%.2f", SLIDER_FLAGS);
            ImGui::SliderFloat("shininess", &shininess_, 1.0f, 256.0f, "%.0f", SLIDER_FLAGS);

            ImGui::SeparatorText("directional light");
            ImGui::DragFloat3("direction", glm::value_ptr(lightDirection_), 0.01f, -1.0f, 1.0f, "%.2f");
            ImGui::ColorEdit3("dolor", glm::value_ptr(lightColor_));
            ImGui::SliderFloat("intensity", &lightIntensity_, 0.0f, 3.0f, "%.2f", SLIDER_FLAGS);

            ImGui::SeparatorText("spotlight");
            ImGui::DragFloat3("position", glm::value_ptr(spotPosition_), 0.02f, -5.0f, 5.0f, "%.2f");
            ImGui::DragFloat3("target", glm::value_ptr(spotTarget_), 0.02f, -2.0f, 2.0f, "%.2f");
            ImGui::ColorEdit3("color##spot", glm::value_ptr(spotColor_));
            ImGui::SliderFloat("ontensity##spot", &spotIntensity_, 0.0f, 5.0f, "%.2f", SLIDER_FLAGS);
            ImGui::SliderFloat("inner angle", &innerAngle_, 1.0f, outerAngle_ - 1.0f, "%.1f deg", SLIDER_FLAGS);
            ImGui::SliderFloat("outer angle", &outerAngle_, innerAngle_ + 1.0f, 89.0f, "%.1f deg", SLIDER_FLAGS);
        }
        ImGui::PopItemWidth();

        ImGui::Separator();
        ImGui::TextUnformatted("WASD\tLShift/Space\tR reset");
        ImGui::Text("hold RMB to look");
        ImGui::Text("%.0f fps", fps());
    }
    ImGui::End();
}
