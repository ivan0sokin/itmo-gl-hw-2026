#pragma once

#include "gltfloader_global.h"
#include <glad/glad.h>
#include <glm/mat4x4.hpp>
#include <cstddef>
#include <limits>
#include <map>
#include <string>
#include <vector>

class GLTFLOADER_EXPORT GltfModel
{
private:
    struct Node
    {
        size_t indexCount = 0;
        size_t vertexCount = 0;
        glm::mat4 trs;
        size_t indexOffset;
        int material = -1;

        Node() = default;
        Node(glm::mat4 matrix, size_t countInd, size_t countVert, size_t offset)
            : indexCount(countInd)
            , vertexCount(countVert)
            , trs(matrix)
            , indexOffset(offset)
        {}
    };

    struct AttributeLayout
    {
        int offset;
        int stride;
        int componentCount;
        GLenum componentType;

        AttributeLayout() = default;
        AttributeLayout(int componentCountValue,
                        GLenum componentTypeValue,
                        int strideValue,
                        int offsetValue = 0)
            : offset(offsetValue)
            , stride(strideValue)
            , componentCount(componentCountValue)
            , componentType(componentTypeValue)
        {}
    };

    struct BoundingBox
    {
        float xMin, xMax;
        float yMin, yMax;
        float zMin, zMax;

        void setDefault()
        {
            xMin = std::numeric_limits<float>::max();
            xMax = -std::numeric_limits<float>::max();
            yMin = std::numeric_limits<float>::max();
            yMax = -std::numeric_limits<float>::max();
            zMin = std::numeric_limits<float>::max();
            zMax = -std::numeric_limits<float>::max();
        }
    };

    std::vector<unsigned char> indexData_;
    std::vector<unsigned char> vertexData_;
    std::vector<Node> nodes_;
    std::map<std::string, AttributeLayout> attributeSettings_;

    GLuint vbo_ = 0;
    GLuint ibo_ = 0;
    GLuint vao_ = 0;

    GLint u_trs_ = -1;

    glm::mat4 trs_;
    BoundingBox boundingBox_;

    void calculateBoundingBox();

    friend class GltfLoader;

public:
    GltfModel() = default;
    ~GltfModel();
    GltfModel(const GltfModel&) = delete;
    GltfModel& operator=(const GltfModel&) = delete;

    void onInit(GLuint program);
    void onRender(GLuint program, const std::vector<GLuint>& textures = {});
    void translateToCoordinates(GLfloat x = 0.0, GLfloat y = 0.0, GLfloat z = 0.0);
    void fitToBoundingBox(GLfloat maxWidth = 1.0, GLfloat maxHeigth = 1.0, GLfloat maxDepth = 1.0);
};
