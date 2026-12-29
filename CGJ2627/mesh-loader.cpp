#include "mesh-loader.hpp"

std::unique_ptr<mgl::Mesh> MeshLoader::load(const std::string& filename) {
    auto mesh = std::make_unique<mgl::Mesh>();

    mesh->joinIdenticalVertices();
    mesh->calculateTangentSpace();
    mesh->create(filename);

    return mesh;
}