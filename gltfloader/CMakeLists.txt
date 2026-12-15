cmake_minimum_required(VERSION 3.24)

project(gltfloader LANGUAGES CXX)

add_library(gltfloader STATIC
  gltfloader_global.h
  gltfloader.h
  gltfloader.cpp
  gltfmodel.h
  gltfmodel.cpp
)

target_include_directories(gltfloader PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(gltfloader PUBLIC glad glm::glm tinygltf)
