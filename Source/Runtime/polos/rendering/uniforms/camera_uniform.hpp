///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_CAMERA_UNIFORM_HPP
#define POLOS_RENDERING_CAMERA_UNIFORM_HPP

#include <glm/glm.hpp>

#include <array>
#include <memory>

namespace polos::rendering
{

class buffer;

struct camera_uniform
{
    glm::mat4                 view_proj;
    std::array<glm::vec4, 6U> frustum_planes;
};

auto create_camera_uniform_buffer() -> std::unique_ptr<buffer>;
}// namespace polos::rendering

#endif// POLOS_RENDERING_CAMERA_UNIFORM_HPP
