///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RESOURCES_MESH_HPP
#define POLOS_RENDERING_RESOURCES_MESH_HPP

#include "polos/rendering/common.hpp"
#include "polos/rendering/vertex/mesh_vertex.hpp"

#include <optional>
#include <string>
#include <vector>

namespace polos::rendering
{

struct aabb
{
    glm::vec3 max;
    glm::vec3 min;
};

struct mesh_primitive_data
{
    std::string                name;
    std::vector<mesh_vertex>   primitive_vertices{};
    std::vector<std::uint32_t> primitive_indices{};
    resource_id                material{kDefaultMaterial};
    std::optional<aabb>        bounds{};
};

struct mesh_primitive
{
    resource_id name;
    mesh_index  index;
    resource_id material;
    aabb        bounds;
};

struct mesh
{
    std::string              name;
    std::vector<resource_id> primitives;
    aabb                     bounds;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_RESOURCES_MESH_HPP
