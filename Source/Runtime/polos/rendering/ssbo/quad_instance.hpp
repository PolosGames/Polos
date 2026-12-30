///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_SSBO_QUAD_INSTANCE_HPP
#define POLOS_RENDERING_SSBO_QUAD_INSTANCE_HPP

#include "polos/rendering/resources/buffer.hpp"

#include <glm/glm.hpp>

#include <cstddef>
#include <memory>

namespace polos::rendering
{

struct quad_instance
{
    glm::mat4     model{1.0F};
    glm::vec4     color{1.0F, 1.0F, 1.0F, 1.0F};
    glm::vec2     tex_coord_scissor{0.0F, 0.0F};
    std::uint32_t texture_index{0};
    float         tiling_factor{1.0F};
};

auto create_quad_instance_storage_buffer(std::size_t t_instance_count) -> std::unique_ptr<buffer>;

}// namespace polos::rendering

#endif// POLOS_RENDERING_SSBO_QUAD_INSTANCE_HPP
