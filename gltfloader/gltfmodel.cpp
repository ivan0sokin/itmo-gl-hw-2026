#include "gltfmodel.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cstring>
#include <iostream>

GltfModel::~GltfModel()
{
    if (vao_) {
        glDeleteVertexArrays(1, &vao_);
        glDeleteBuffers(1, &vbo_);
        glDeleteBuffers(1, &ibo_);
    }
}

void GltfModel::onInit(GLuint program)
{
    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glGenBuffers(1, &ibo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);

    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexData_.size(), indexData_.data(), GL_STATIC_DRAW);
    glBufferData(GL_ARRAY_BUFFER, vertexData_.size(), vertexData_.data(), GL_STATIC_DRAW);

    int attributeIndex = 0;
    for (const auto &[key, value] : attributeSettings_) {
        std::cout << "Attribute " << key << std::endl;
        std::cout << "  offset: " << value.offset << std::endl;
        std::cout << "  stride: " << value.stride << std::endl;
        std::cout << "  componentCount: " << value.componentCount << std::endl;
        std::cout << "  componentType: " << value.componentType << std::endl;

        glEnableVertexAttribArray(attributeIndex);
        glVertexAttribPointer(attributeIndex, value.componentCount, value.componentType,
                              GL_FALSE, value.stride, reinterpret_cast<const void*>(value.offset));

        ++attributeIndex;
    }

    trs_ = glm::mat4(1.0f);
    u_trs_ = glGetUniformLocation(program, "trs");

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GltfModel::onRender(GLuint program, const std::vector<GLuint>& textures)
{
    glUseProgram(program);
    glBindVertexArray(vao_);

    for (const auto& node : nodes_)
    {
        if (!textures.empty()) {
            glBindTexture(GL_TEXTURE_2D, node.material < 0 ? 0 : textures.at(node.material));
        }
        glUniformMatrix4fv(u_trs_, 1, GL_FALSE, glm::value_ptr(node.trs));
        glFrontFace(glm::determinant(glm::mat3(node.trs)) < 0 ? GL_CW : GL_CCW);
        void *offset = reinterpret_cast<void *>(node.indexOffset);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(node.indexCount), GL_UNSIGNED_INT, offset);
    }

    glFrontFace(GL_CCW);
    glBindVertexArray(0);
    glUseProgram(0);
}

void GltfModel::calculateBoundingBox()
{
    AttributeLayout layout = attributeSettings_["POSITION"];
    unsigned char *buffer = vertexData_.data();
    boundingBox_.setDefault();

    unsigned char *ind = buffer + layout.offset;
    for (const Node &node : nodes_) {
        for (size_t i = 0; i < node.vertexCount; ++i) {
            glm::vec4 pos(0.0f, 0.0f, 0.0f, 1.0f);
            std::memcpy(glm::value_ptr(pos), ind, 3 * sizeof(float));
            ind += layout.stride;

            pos = node.trs * pos;

            boundingBox_.xMin = std::min(pos.x, boundingBox_.xMin);
            boundingBox_.xMax = std::max(pos.x, boundingBox_.xMax);
            boundingBox_.yMin = std::min(pos.y, boundingBox_.yMin);
            boundingBox_.yMax = std::max(pos.y, boundingBox_.yMax);
            boundingBox_.zMin = std::min(pos.z, boundingBox_.zMin);
            boundingBox_.zMax = std::max(pos.z, boundingBox_.zMax);
        }
    }
}

void GltfModel::fitToBoundingBox(GLfloat maxWidth, GLfloat maxHeigth, GLfloat maxDepth)
{
    GltfModel::calculateBoundingBox();

    float width = boundingBox_.xMax - boundingBox_.xMin;
    float height = boundingBox_.yMax - boundingBox_.yMin;
    float depth = boundingBox_.zMax - boundingBox_.zMin;

    float scaleX = maxWidth / width;
    float scaleY = maxHeigth / height;
    float scaleZ = maxDepth / depth;

    float scale = std::min(scaleX, std::min(scaleY, scaleZ));

    glm::mat4 s = glm::scale(glm::mat4(1.0f), glm::vec3(scale));

    for (Node &node : nodes_) {
        node.trs = s * node.trs;
    }
}

void GltfModel::translateToCoordinates(GLfloat x, GLfloat y, GLfloat z)
{
    GltfModel::calculateBoundingBox();

    float width = boundingBox_.xMax - boundingBox_.xMin;
    float height = boundingBox_.yMax - boundingBox_.yMin;
    float depth = boundingBox_.zMax - boundingBox_.zMin;

    float translateX = width / 2 - boundingBox_.xMax + x;
    float translateY = height / 2 - boundingBox_.yMax + y;
    float translateZ = depth / 2 - boundingBox_.zMax + z;

    glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(translateX, translateY, translateZ));

    for (Node &node : nodes_) {
        node.trs = t * node.trs;
    }
}
