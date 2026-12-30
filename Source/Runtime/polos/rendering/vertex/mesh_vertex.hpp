///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VERTEX_MESH_VERTEX_HPP
#define POLOS_RENDERING_VERTEX_MESH_VERTEX_HPP

#include "polos/rendering/vertex/vertex_input_description.hpp"

#include <glm/glm.hpp>

namespace polos::rendering
{

struct mesh_vertex
{
    glm::vec3 position{0.0F, 0.0F, 0.0F};
    glm::vec3 normal{0.0F, 0.0F, 0.0F};
    glm::vec4 tangent{0.0F, 0.0F, 0.0F, 1.0F};
    glm::vec2 tex_coord{0.0F, 0.0F};
    glm::vec4 color{1.0F, 1.0F, 1.0F, 1.0F};

    static auto create_vertex_input_description() -> vertex_input_description;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VERTEX_MESH_VERTEX_HPP
