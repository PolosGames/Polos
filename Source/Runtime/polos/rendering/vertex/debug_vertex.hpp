///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VERTEX_DEBUG_VERTEX_HPP
#define POLOS_RENDERING_VERTEX_DEBUG_VERTEX_HPP

#include "polos/rendering/vertex/vertex_input_description.hpp"

#include <glm/glm.hpp>

namespace polos::rendering
{
struct debug_vertex
{
    glm::vec3 position{1.0F};
    glm::vec3 color{1.0F};

    static auto create_vertex_input_description() -> vertex_input_description;
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_VERTEX_DEBUG_VERTEX_HPP
