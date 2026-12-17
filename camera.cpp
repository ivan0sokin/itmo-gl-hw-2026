#include "camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace {

constexpr glm::vec3 WORLD_UP{0.0f, 1.0f, 0.0f};
constexpr float SENSITIVITY = glm::radians(0.1f);
constexpr float EPSILON = 1e-6f;

}

Camera::Camera(glm::vec3 position, glm::vec3 target, float speed)
    : position_(position), orientation_(glm::quatLookAt(glm::normalize(target - position), WORLD_UP)), speed_(speed) {}

glm::mat4 Camera::viewMatrix() const {
    return glm::translate(glm::mat4_cast(glm::conjugate(orientation_)), -position_);
}

void Camera::move(glm::vec3 direction, float deltaTime) {
    const auto local = glm::vec3(direction.x, 0.0f, -direction.z);
    const auto velocity = orientation_ * local + WORLD_UP * direction.y;
    if (glm::length(velocity) > EPSILON) {
        position_ += glm::normalize(velocity) * speed_ * deltaTime;
    }
}

void Camera::rotate(float dx, float dy) {
    const auto yaw = glm::angleAxis(-dx * SENSITIVITY, WORLD_UP);
    const auto pitch = glm::angleAxis(-dy * SENSITIVITY, glm::vec3(1.0f, 0.0f, 0.0f));
    orientation_ = glm::normalize(yaw * orientation_ * pitch);
}
