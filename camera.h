#pragma once

#include <glm/ext/quaternion_float.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

class Camera {
public:
    Camera() = default;
    Camera(glm::vec3 position, glm::vec3 target, float speed);

    glm::mat4 viewMatrix() const;
    const glm::vec3& position() const { return position_; }

    void move(glm::vec3 direction, float deltaTime);
    void rotate(float dx, float dy);

private:
    glm::vec3 position_{0.0f, 0.0f, -1.0f};
    glm::quat orientation_{0.0f, 0.0f, 1.0f, 0.0f};
    float speed_ = 0.5f;
};
