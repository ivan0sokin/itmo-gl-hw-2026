#include "gltfloader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <utility>

GltfLoader::GltfLoader()
{
    loader_ = tinygltf::TinyGLTF();
}

int GltfLoader::loadModel(GltfModel& gltfmodel, const char* path)
{
    std::string err, warn;
    const auto ext = std::filesystem::u8path(path).extension();
    bool success = ext == ".gltf" || ext == ".GLTF"
        ? loader_.LoadASCIIFromFile(&model_, &err, &warn, path)
        : loader_.LoadBinaryFromFile(&model_, &err, &warn, path);
    if (!success) {
        std::cout << warn << std::endl;
        std::cout << err << std::endl;
        return -1;
    }
    std::cout << "model file successfully loaded" << std::endl;

    buffers_.clear();
    attributeData_.clear();
    vertexCount_ = 0;
    loadBuffers();
    std::cout << "buffers loaded" << std::endl;

    loadScene(model_.defaultScene < 0 ? 0 : model_.defaultScene);
    std::cout << "scene loaded" << std::endl;

    gltfmodel.nodes_ = std::move(nodes_);
    gltfmodel.indexData_ = std::move(indexData_);
    gltfmodel.attributeSettings_ = std::move(attributeSettings_);
    gltfmodel.vertexData_ = {};
    for (const auto& [key, value] : attributeData_) {
        gltfmodel.attributeSettings_[key].offset = gltfmodel.vertexData_.size();
        gltfmodel.vertexData_.insert(gltfmodel.vertexData_.end(), value.begin(), value.end());
    }

    std::cout << "model all set" << std::endl;

    return 0;
}

void GltfLoader::loadScene(const int& ind)
{
    const tinygltf::Scene& scene = model_.scenes.at(ind);

    glm::mat4 trs(1.0f);

    for (int node_ind : scene.nodes) {
        loadNode(node_ind, trs);
    }
}

void GltfLoader::loadNode(const int& ind, glm::mat4 trs)
{
    const tinygltf::Node& node = model_.nodes.at(ind);

    if (node.matrix.size() == 16) {
        std::array<float, 16> floatData;
        std::transform(node.matrix.begin(), node.matrix.end(), floatData.begin(), [](double d) {
            return static_cast<float>(d);
        });
        trs *= glm::make_mat4(floatData.data());
    } else {
        if (node.translation.size() == 3) {
            trs = glm::translate(trs, glm::vec3(glm::make_vec3(node.translation.data())));
        }
        const auto& q = node.rotation;
        if (q.size() == 4) {
            trs *= glm::mat4_cast(glm::quat(q[3], q[0], q[1], q[2]));
        }
        if (node.scale.size() == 3) {
            trs = glm::scale(trs, glm::vec3(glm::make_vec3(node.scale.data())));
        }
    }

    if (node.mesh != -1) {
        loadMesh(node.mesh, trs);
    }

    for (int child_ind : node.children) {
        loadNode(child_ind, trs);
    }
}

void GltfLoader::loadMesh(const int& ind, glm::mat4 trs)
{
    const tinygltf::Mesh& mesh = model_.meshes.at(ind);
    for (const tinygltf::Primitive& primitive : mesh.primitives) {
        loadMeshPrimitive(primitive, trs);
    }
}

void GltfLoader::loadMeshPrimitive(const tinygltf::Primitive& primitive, glm::mat4 trs)
{
    tinygltf::Accessor accessor;
    std::vector<unsigned char> data;

    if (primitive.mode != TINYGLTF_MODE_TRIANGLES || primitive.indices < 0 ||
        !primitive.attributes.count("POSITION") || !primitive.attributes.count("NORMAL")) {
        throw std::runtime_error("expected indexed triangles with positions and normals");
    }
    const size_t vertexCount = model_.accessors.at(primitive.attributes.at("POSITION")).count;
    accessor = model_.accessors.at(primitive.indices);
    data = getBufferView(accessor);

    if (accessor.type != TINYGLTF_TYPE_SCALAR ||
        (accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE &&
         accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT &&
         accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)) {
        throw std::runtime_error("invalid glTF index type");
    }
    GltfModel::Node node = {trs, accessor.count, vertexCount, indexData_.size()};
    node.material = primitive.material;
    const size_t indexSize = getComponentSize(accessor.componentType);
    indexData_.resize(node.indexOffset + accessor.count * sizeof(uint32_t));
    for (size_t i = 0; i < accessor.count; ++i) {
        uint32_t index = 0;
        std::memcpy(&index, data.data() + i * indexSize, indexSize);
        if (index >= vertexCount) {
            throw std::runtime_error("glTF index exceeds vertex count");
        }
        index += vertexCount_;
        std::memcpy(indexData_.data() + node.indexOffset + i * sizeof(index), &index, sizeof(index));
    }

    for (const auto& [name, ind] : primitive.attributes) {
        accessor = model_.accessors.at(ind);
        if (accessor.count != vertexCount ||
            ((name == "POSITION" || name == "NORMAL") &&
             (accessor.type != TINYGLTF_TYPE_VEC3 || accessor.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT))) {
            throw std::runtime_error("invalid glTF vertex attribute");
        }
        data = getBufferView(accessor);
        attributeData_[name].insert(attributeData_[name].end(), data.begin(), data.end());

        if (attributeSettings_.find(name) == attributeSettings_.end()) {
            size_t componentCount = tinygltf::GetNumComponentsInType(accessor.type);
            GLenum componentType = getComponentGlType(accessor.componentType);
            size_t componentSize = getComponentSize(accessor.componentType);

            attributeSettings_[name] = GltfModel::AttributeLayout(componentCount,
                                                                  componentType,
                                                                  componentSize * componentCount);
        }
    }
    vertexCount_ += vertexCount;
    nodes_.push_back(node);
}

std::vector<unsigned char> GltfLoader::getBufferView(const tinygltf::Accessor& accessor)
{
    if (accessor.sparse.isSparse || accessor.bufferView < 0) {
        throw std::runtime_error("unsupported glTF accessor");
    }
    const tinygltf::BufferView& bufferView = model_.bufferViews.at(accessor.bufferView);
    const auto& buffer = buffers_.at(bufferView.buffer);
    size_t componentSize = getComponentSize(accessor.componentType);
    size_t numComponents = tinygltf::GetNumComponentsInType(accessor.type);
    size_t elementSize = componentSize * numComponents;
    int stride = accessor.ByteStride(bufferView);
    if (!elementSize || stride <= 0 || size_t(stride) < elementSize || !accessor.count ||
        bufferView.byteOffset > buffer.size() || bufferView.byteLength > buffer.size() - bufferView.byteOffset ||
        accessor.byteOffset > bufferView.byteLength || elementSize > bufferView.byteLength - accessor.byteOffset ||
        accessor.count - 1 > (bufferView.byteLength - accessor.byteOffset - elementSize) / stride) {
        throw std::runtime_error("invalid glTF accessor range or stride");
    }

    size_t dataSize = accessor.count * elementSize;
    size_t startOffset = bufferView.byteOffset + accessor.byteOffset;
    std::vector<unsigned char> result(dataSize);
    if (size_t(stride) == elementSize) {
        std::memcpy(result.data(), buffer.data() + startOffset, dataSize);
    } else {
        for (size_t i = 0; i < accessor.count; ++i) {
            std::memcpy(result.data() + i * elementSize, buffer.data() + startOffset + i * stride, elementSize);
        }
    }
    return result;
}

void GltfLoader::loadBuffers()
{
    for (const tinygltf::Buffer& buffer : model_.buffers) {
        buffers_.push_back(buffer.data);
    }
}

size_t GltfLoader::getComponentSize(int componentType)
{
    switch (componentType) {
    case TINYGLTF_COMPONENT_TYPE_BYTE:
        return sizeof(GLbyte);
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
        return sizeof(GLubyte);
    case TINYGLTF_COMPONENT_TYPE_SHORT:
        return sizeof(GLshort);
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
        return sizeof(GLushort);
    case TINYGLTF_COMPONENT_TYPE_INT:
        return sizeof(GLint);
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
        return sizeof(GLuint);
    case TINYGLTF_COMPONENT_TYPE_FLOAT:
        return sizeof(GLfloat);
    case TINYGLTF_COMPONENT_TYPE_DOUBLE:
        return sizeof(GLdouble);
    default:
        std::cout << "unknown type" << std::endl;
    }
    return 0;
}

GLenum GltfLoader::getComponentGlType(int componentType)
{
    switch (componentType) {
    case TINYGLTF_COMPONENT_TYPE_BYTE:
        return GL_BYTE;
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
        return GL_UNSIGNED_BYTE;
    case TINYGLTF_COMPONENT_TYPE_SHORT:
        return GL_SHORT;
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
        return GL_UNSIGNED_SHORT;
    case TINYGLTF_COMPONENT_TYPE_INT:
        return GL_INT;
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
        return GL_UNSIGNED_INT;
    case TINYGLTF_COMPONENT_TYPE_FLOAT:
        return GL_FLOAT;
    case TINYGLTF_COMPONENT_TYPE_DOUBLE:
        return GL_DOUBLE;
    default:
        std::cout << "unknown type" << std::endl;
    }
    return 0;
}
