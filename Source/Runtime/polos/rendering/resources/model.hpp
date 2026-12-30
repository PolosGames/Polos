///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RESOURCES_MODEL_HPP
#define POLOS_RENDERING_RESOURCES_MODEL_HPP

#include "polos/rendering/resources/mesh.hpp"

#include <glm/gtc/quaternion.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace polos::rendering
{

struct node
{
    std::string                name;
    glm::vec3                  position{0.0F};
    glm::quat                  rotation{1.0F, 0.0F, 0.0F, 0.0F};
    float                      scale{1.0F};
    std::optional<std::size_t> mesh_index;
    std::vector<std::size_t>   children;
};

struct model
{
    std::string              name;
    std::vector<mesh>        meshes;
    std::vector<node>        nodes;
    std::vector<std::size_t> root_nodes;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_RESOURCES_MODEL_HPP
