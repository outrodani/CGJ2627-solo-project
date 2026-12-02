
#pragma once

#include "../mgl/mgl.hpp"

#include <memory>
#include <string>

class MeshLoader {
public:
    static std::unique_ptr<mgl::Mesh> load(
        const std::string& filename
    );
};
